#include <Arduino.h>
#include <cstring>
#include <vector>

#include "config.h"

#if !__has_include("secrets.h")
#error "Arquivo 'secrets.h' nao encontrado! Copie 'secrets.h.example' para 'secrets.h' e preencha suas credenciais Wi-Fi."
#endif
#include "secrets.h"

#include "src/broker/MqttBrokerService.h"
#include "src/broker/HubNetworkManager.h"
#include "src/broker/SensorRegistry.h"
#include "src/display/DisplayDriver.h"
#include "src/display/DisplayRenderer.h"
#include "src/models/HubModels.h"
#include "src/storage/ConfigStore.h"
#include "src/storage/StorageManager.h"
#include "src/web/WebServerService.h"

namespace {
NetworkCredentials buildNetworkCredentials() {
    NetworkCredentials creds{};
    creds.ssid = HubSecrets::WIFI_SSID;
    creds.password = HubSecrets::WIFI_PASSWORD;
    creds.mdnsHostname = HubSecrets::MDNS_HOSTNAME;
    creds.useStaticIp = HubSecrets::USE_STATIC_IP;
    std::memcpy(creds.staticIp, HubSecrets::STATIC_IP, sizeof(creds.staticIp));
    std::memcpy(creds.gatewayIp, HubSecrets::GATEWAY_IP, sizeof(creds.gatewayIp));
    std::memcpy(creds.subnetMask, HubSecrets::SUBNET_MASK, sizeof(creds.subnetMask));
    std::memcpy(creds.dnsIp, HubSecrets::DNS_IP, sizeof(creds.dnsIp));
    creds.fallbackApSsid = HubSecrets::FALLBACK_AP_SSID;
    creds.fallbackApPassword = HubSecrets::FALLBACK_AP_PASSWORD;
    return creds;
}

BrokerCredentials buildBrokerCredentials() {
    BrokerCredentials creds{};
    creds.username = HubSecrets::MQTT_USERNAME;
    creds.password = HubSecrets::MQTT_PASSWORD;
    return creds;
}

StorageManager storageManager;
ConfigStore configStore(storageManager);
HubNetworkManager networkManager(buildNetworkCredentials());
SensorRegistry sensorRegistry;
MqttBrokerService mqttBroker(sensorRegistry, networkManager, buildBrokerCredentials());
DisplayDriver displayDriver;
DisplayRenderer displayRenderer(displayDriver);
WebServerService* webServer = nullptr;

uint8_t activePage = 0;
uint32_t lastDisplayRenderMs = 0;
uint32_t lastPageRotateMs = 0;
bool displayDirty = true;
bool lastStateDirty = false;
uint32_t lastStateDirtySinceMs = 0;

// Estado de debounce do botao fisico SW1 (GPIO 0 / BOOT)
bool sw1LastRawState = HIGH;
bool sw1StableState = HIGH;
uint32_t sw1LastChangeMs = 0;

uint8_t clampActivePage(uint8_t requestedPage) {
    const uint8_t totalPages = configStore.getTotalScreenPages();
    if (totalPages == 0) {
        return 0;
    }
    return requestedPage >= totalPages ? static_cast<uint8_t>(totalPages - 1) : requestedPage;
}

HubRuntimeStatus buildRuntimeStatus() {
    HubRuntimeStatus status{};
    status.network = networkManager.getInfo();
    status.storage = storageManager.getInfo();
    status.uptimeSeconds = millis() / 1000UL;
    status.freeHeapBytes = ESP.getFreeHeap();
    status.freePsramBytes = ESP.getFreePsram();
    status.totalMqttMessages = sensorRegistry.getTotalMessageCount();
    status.trackedTopicCount = sensorRegistry.getAllTopics().size();
    status.totalPages = configStore.getTotalScreenPages();
    activePage = clampActivePage(activePage);
    status.activePage = activePage;
    status.screenOn = displayDriver.isPowerOn();
    return status;
}

std::vector<ScreenCardData> buildCurrentPageCards() {
    std::vector<ScreenCardData> cards;
    const uint32_t nowMs = millis();
    const uint32_t currentEpoch = networkManager.getCurrentEpoch();
    const std::vector<WidgetConfig> pageWidgets = configStore.getWidgetsForScreenPage(activePage);
    cards.reserve(pageWidgets.size());

    for (const WidgetConfig& widget : pageWidgets) {
        ScreenCardData card{};
        card.config = widget;
        card.value = sensorRegistry.extractValue(widget.topic, widget.jsonPath);

        const TopicSnapshot* snapshot = sensorRegistry.findTopic(widget.topic);
        if (snapshot != nullptr) {
            card.lastSeenEpoch = snapshot->lastSeenEpoch;
            card.ageSeconds = SensorRegistry::computeAgeSeconds(*snapshot, currentEpoch, nowMs);
            card.isStale =
                sensorRegistry.isStale(widget.topic, HubLimits::STALE_READING_SECONDS, currentEpoch);
        }

        cards.push_back(card);
    }

    return cards;
}

void restoreLastReadingsOnBoot() {
    String savedStateJson;
    if (storageManager.loadLastState(savedStateJson)) {
        const size_t restored = sensorRegistry.loadSnapshotsFromJson(savedStateJson);
        if (restored > 0) {
            Serial.printf("[Storage] Restauradas %u leituras de %s.\n",
                          static_cast<unsigned int>(restored),
                          StoragePaths::LAST_STATE_FILE);
            return;
        }
    }

    // Fallback: se ainda nao existe last_state.json, carrega do historico diario mais recente no SD
    const size_t scannedLines = storageManager.restoreLatestFromHistory(
        [](const String& topic, const String& payload, uint32_t epochSec) {
            sensorRegistry.restoreSnapshot(topic, payload, epochSec);
        });
    if (scannedLines > 0) {
        storageManager.saveLastState(sensorRegistry.serializeSnapshotsJson());
        Serial.printf("[Storage] Restauradas %u leituras a partir do historico SD.\n",
                      static_cast<unsigned int>(sensorRegistry.getAllTopics().size()));
    }
}

void updateDisplayIfNeeded();

void setScreenPower(bool on, const char* source) {
    if (on == displayDriver.isPowerOn()) {
        return;
    }

    if (on) {
        displayDriver.setPower(true);
        lastPageRotateMs = millis();
        displayDirty = true;
        updateDisplayIfNeeded();
        Serial.printf("[Display] Tela ligada (%s).\n", source);
    } else {
        displayDriver.setPower(false);
        Serial.printf("[Display] Tela desligada (%s) — broker e gravacao seguem ativos.\n", source);
    }
}

void pollScreenToggleButton() {
    const bool rawReading = digitalRead(ButtonPinConfig::SW1_BOOT_PIN);
    const uint32_t nowMs = millis();

    if (rawReading != sw1LastRawState) {
        sw1LastRawState = rawReading;
        sw1LastChangeMs = nowMs;
    }

    if (static_cast<uint32_t>(nowMs - sw1LastChangeMs) < ButtonPinConfig::DEBOUNCE_MS) {
        return;
    }

    if (rawReading != sw1StableState) {
        sw1StableState = rawReading;
        if (sw1StableState == LOW) {
            setScreenPower(!displayDriver.isPowerOn(), "SW1");
        }
    }
}

void flushLastStateIfNeeded() {
    if (!lastStateDirty) {
        return;
    }
    if (static_cast<uint32_t>(millis() - lastStateDirtySinceMs) < HubLimits::STATE_SAVE_DEBOUNCE_MS) {
        return;
    }
    storageManager.saveLastState(sensorRegistry.serializeSnapshotsJson());
    lastStateDirty = false;
}

void updateDisplayIfNeeded() {
    // Quando a tela esta desligada (SW1/Web), evita completamente renderizacao e trafego QSPI
    if (!displayDriver.isPowerOn()) {
        return;
    }

    const uint32_t nowMs = millis();
    const DisplaySettings& displaySettings = configStore.getLayout().display;
    const uint8_t totalPages = configStore.getTotalScreenPages();

    if (totalPages > 1 && displaySettings.pageRotateSeconds > 0) {
        const uint32_t rotateIntervalMs =
            static_cast<uint32_t>(displaySettings.pageRotateSeconds) * 1000UL;
        if (static_cast<uint32_t>(nowMs - lastPageRotateMs) >= rotateIntervalMs) {
            activePage = static_cast<uint8_t>((activePage + 1) % totalPages);
            lastPageRotateMs = nowMs;
            displayDirty = true;
        }
    }

    const bool periodicDue =
        static_cast<uint32_t>(nowMs - lastDisplayRenderMs) >= HubLimits::DISPLAY_REFRESH_INTERVAL_MS;

    if (!displayDirty && !periodicDue) {
        return;
    }

    const HubRuntimeStatus status = buildRuntimeStatus();
    const std::vector<ScreenCardData> pageCards = buildCurrentPageCards();
    displayRenderer.renderDashboard(
        displaySettings,
        status,
        networkManager.getFormattedTime(),
        pageCards);

    lastDisplayRenderMs = nowMs;
    displayDirty = false;
}

WebServiceCallbacks buildWebCallbacks() {
    WebServiceCallbacks callbacks{};

    callbacks.getStatus = []() -> HubRuntimeStatus {
        return buildRuntimeStatus();
    };

    callbacks.getLayoutJson = []() -> String {
        return configStore.toJson();
    };

    callbacks.saveLayoutJson = [](const String& body, String& outError) -> bool {
        const uint8_t previousRotation = configStore.getLayout().display.rotation;
        const uint8_t previousBrightness = configStore.getLayout().display.brightnessPct;
        const bool previousInvert = configStore.getLayout().display.invertColors;

        if (!configStore.updateFromJson(body, outError)) {
            return false;
        }

        const DisplaySettings& updated = configStore.getLayout().display;
        if (updated.rotation != previousRotation) {
            displayDriver.setRotation(updated.rotation);
        }
        if (updated.brightnessPct != previousBrightness) {
            displayDriver.setBrightness(updated.brightnessPct);
        }
        if (updated.invertColors != previousInvert) {
            displayDriver.setInvertColors(updated.invertColors);
        }

        activePage = clampActivePage(activePage);
        lastPageRotateMs = millis();
        displayDirty = true;
        return true;
    };

    callbacks.getTopics = []() -> const std::vector<TopicSnapshot>& {
        return sensorRegistry.getAllTopics();
    };

    callbacks.extractValue = [](const String& topic, const String& jsonPath) -> ExtractedValue {
        return sensorRegistry.extractValue(topic, jsonPath);
    };

    callbacks.queryHistory = [](const String& topic,
                                const String& jsonPath,
                                uint32_t hours,
                                size_t maxPoints) -> std::vector<HistoryPoint> {
        return storageManager.queryHistory(topic, jsonPath, hours, maxPoints);
    };

    callbacks.exportCsv = [](const String& topic,
                             const String& jsonPath,
                             uint32_t hours) -> String {
        return storageManager.exportHistoryCsv(topic, jsonPath, hours);
    };

    callbacks.setBrightness = [](uint8_t brightnessPct) -> bool {
        if (!configStore.setBrightness(brightnessPct)) {
            return false;
        }
        displayDriver.setBrightness(configStore.getLayout().display.brightnessPct);
        return true;
    };

    callbacks.setActivePage = [](uint8_t page) {
        activePage = clampActivePage(page);
        lastPageRotateMs = millis();
        displayDirty = true;
    };

    callbacks.setScreenPower = [](bool on) {
        setScreenPower(on, "Web");
    };

    return callbacks;
}
}  // namespace

void setup() {
    Serial.begin(HubDeviceConfig::SERIAL_BAUD_RATE);
    delay(200);
    Serial.println();
    Serial.printf("=== %s Hub Broker v%s ===\n",
                  HubDeviceConfig::BOARD_NAME,
                  HubDeviceConfig::FIRMWARE_VERSION);

    // 1. Botao fisico SW1 (GPIO 0 / BOOT) e Storage (LittleFS + MicroSD)
    pinMode(ButtonPinConfig::SW1_BOOT_PIN, INPUT_PULLUP);
    sw1LastRawState = digitalRead(ButtonPinConfig::SW1_BOOT_PIN);
    sw1StableState = sw1LastRawState;
    sw1LastChangeMs = millis();

    storageManager.begin();
    configStore.load();
    restoreLastReadingsOnBoot();

    // 2. Display QSPI 480x272 (NV3041A)
    const DisplaySettings& initialDisplay = configStore.getLayout().display;
    if (displayDriver.begin(
            initialDisplay.rotation,
            initialDisplay.brightnessPct,
            initialDisplay.invertColors)) {
        displayRenderer.renderBootScreen("Conectando ao Wi-Fi...");
    } else {
        Serial.println("[Display] Falha ao inicializar NV3041A.");
    }

    // 3. Rede Wi-Fi (STA + NTP + mDNS ou AP fallback)
    networkManager.begin();
    const NetworkInfo netInfo = networkManager.getInfo();
    displayRenderer.renderBootScreen(
        netInfo.wifiConnected
            ? String("Wi-Fi OK: ") + netInfo.ipAddress
            : String("Modo AP: ") + netInfo.ipAddress);

    // 4. Broker MQTT embarcado (porta 1883) + gravacao no MicroSD
    mqttBroker.setOnMessageCallback(
        [](const String& topic, const String& payload, uint32_t epochSec) {
            storageManager.appendHistoryRecord(topic, payload, epochSec);
            lastStateDirty = true;
            lastStateDirtySinceMs = millis();
            displayDirty = true;
        });
    mqttBroker.begin();

    // 5. Servidor Web + API REST (porta 80)
    webServer = new WebServerService(
        HubLimits::WEB_SERVER_PORT,
        buildWebCallbacks(),
        HubAuthConfig::DEFAULT_USERNAME,
        HubAuthConfig::DEFAULT_PASSWORD);
    webServer->begin();

    lastPageRotateMs = millis();
    displayDirty = true;
    updateDisplayIfNeeded();

    Serial.printf("[Hub] Pronto! Web: http://%s | Broker MQTT: %s:%u\n",
                  netInfo.ipAddress.c_str(),
                  netInfo.ipAddress.c_str(),
                  HubLimits::MQTT_BROKER_PORT);
}

void loop() {
    pollScreenToggleButton();
    networkManager.loop();
    mqttBroker.loop();
    if (webServer != nullptr) {
        webServer->loop();
    }
    flushLastStateIfNeeded();
    updateDisplayIfNeeded();
}
