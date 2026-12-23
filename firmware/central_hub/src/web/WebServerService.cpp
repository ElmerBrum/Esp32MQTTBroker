#include "WebServerService.h"

#include <ArduinoJson.h>
#include <cmath>
#include <cstdlib>
#include <time.h>
#include <utility>

#include "WebAssets.h"

namespace {

constexpr uint32_t DEFAULT_HISTORY_HOURS = 24;
constexpr size_t DEFAULT_HISTORY_LIMIT = 200;

double bytesToRoundedMB(uint64_t bytes) {
    const double mb = static_cast<double>(bytes) / (1024.0 * 1024.0);
    return std::round(mb * 10.0) / 10.0;
}

}  // namespace

WebServerService::WebServerService(uint16_t port,
                                   WebServiceCallbacks callbacks,
                                   const char* authUser,
                                   const char* authPass)
    : server_(port),
      callbacks_(std::move(callbacks)),
      authManager_(authUser, authPass) {}

void WebServerService::begin() {
    if (started_) {
        return;
    }

    registerRoutes();
    const char* headerKeys[] = {"Cookie"};
    server_.collectHeaders(headerKeys, 1);
    server_.begin();
    started_ = true;
}

void WebServerService::loop() {
    if (!started_) {
        return;
    }

    server_.handleClient();
}

void WebServerService::registerRoutes() {
    server_.on("/login", HTTP_GET, [this]() { handleLoginPage(); });
    server_.on("/api/login", HTTP_POST, [this]() { handleLogin(); });
    server_.on("/api/logout", HTTP_POST, [this]() { handleLogout(); });

    server_.on("/", HTTP_GET, [this]() { handleRoot(); });
    server_.on("/api/status", HTTP_GET, [this]() { handleGetStatus(); });
    server_.on("/api/topics", HTTP_GET, [this]() { handleGetTopics(); });
    server_.on("/api/layout", HTTP_GET, [this]() { handleGetLayout(); });
    server_.on("/api/layout", HTTP_POST, [this]() { handlePostLayout(); });
    server_.on("/api/widgets/live", HTTP_GET, [this]() { handleGetLiveWidgets(); });
    server_.on("/api/history", HTTP_GET, [this]() { handleGetHistory(); });
    server_.on("/api/export.csv", HTTP_GET, [this]() { handleExportCsv(); });
    server_.on("/api/display/brightness", HTTP_POST, [this]() { handleSetBrightness(); });
    server_.on("/api/display/page", HTTP_POST, [this]() { handleSetPage(); });
    server_.on("/api/display/power", HTTP_POST, [this]() { handleSetScreenPower(); });
    server_.onNotFound([this]() { handleNotFound(); });
}

bool WebServerService::isRequestAuthenticated() {
    if (!server_.hasHeader("Cookie")) {
        return false;
    }
    return authManager_.isAuthenticated(server_.header("Cookie"));
}

bool WebServerService::requireApiAuth() {
    if (isRequestAuthenticated()) {
        return true;
    }
    sendJsonError(401, "Nao autenticado");
    return false;
}

void WebServerService::handleLoginPage() {
    if (isRequestAuthenticated()) {
        server_.sendHeader("Location", "/");
        server_.sendHeader("Cache-Control", "no-store");
        server_.send(302, "text/plain", "");
        return;
    }

    server_.sendHeader("Cache-Control", "no-store");
    server_.send_P(200, "text/html; charset=utf-8", WebAssets::LOGIN_HTML);
}

void WebServerService::handleLogin() {
    const String body = server_.arg("plain");
    JsonDocument doc;
    const DeserializationError parseErr = deserializeJson(doc, body);
    if (parseErr) {
        sendJsonError(400, "JSON invalido.");
        return;
    }

    const String username = doc["username"] | "";
    const String password = doc["password"] | "";
    if (!authManager_.validateCredentials(username, password)) {
        sendJsonError(401, "Usuario ou senha invalidos");
        return;
    }

    const String token = authManager_.createSession();
    String cookieHeader;
    cookieHeader.reserve(128);
    cookieHeader += HubAuthConfig::SESSION_COOKIE_NAME;
    cookieHeader += '=';
    cookieHeader += token;
    cookieHeader += "; Path=/; HttpOnly; SameSite=Lax; Max-Age=";
    cookieHeader += String(HubAuthConfig::SESSION_TTL_SECONDS);

    server_.sendHeader("Set-Cookie", cookieHeader);
    sendJsonString(200, "{\"ok\":true}");
}

void WebServerService::handleLogout() {
    if (server_.hasHeader("Cookie")) {
        authManager_.revokeSession(server_.header("Cookie"));
    }

    String cookieHeader;
    cookieHeader.reserve(96);
    cookieHeader += HubAuthConfig::SESSION_COOKIE_NAME;
    cookieHeader += "=; Path=/; HttpOnly; SameSite=Lax; Max-Age=0";

    server_.sendHeader("Set-Cookie", cookieHeader);
    sendJsonString(200, "{\"ok\":true}");
}

void WebServerService::handleRoot() {
    if (!isRequestAuthenticated()) {
        server_.sendHeader("Location", "/login");
        server_.sendHeader("Cache-Control", "no-store");
        server_.send(302, "text/plain", "");
        return;
    }

    server_.sendHeader("Cache-Control", "no-cache");
    server_.send_P(200, "text/html; charset=utf-8", WebAssets::INDEX_HTML);
}

void WebServerService::handleGetStatus() {
    if (!requireApiAuth()) {
        return;
    }

    const HubRuntimeStatus status = callbacks_.getStatus ? callbacks_.getStatus() : HubRuntimeStatus{};

    JsonDocument doc;
    doc["uptimeSeconds"] = status.uptimeSeconds;
    doc["freeHeapBytes"] = status.freeHeapBytes;
    doc["freePsramBytes"] = status.freePsramBytes;
    doc["totalMqttMessages"] = status.totalMqttMessages;
    doc["trackedTopicCount"] = status.trackedTopicCount;
    doc["activePage"] = status.activePage;
    doc["totalPages"] = status.totalPages;
    doc["screenOn"] = status.screenOn;
    doc["firmware"] = HubDeviceConfig::FIRMWARE_VERSION;
    doc["board"] = HubDeviceConfig::BOARD_NAME;
    doc["mqttPort"] = HubLimits::MQTT_BROKER_PORT;

    JsonObject networkObj = doc["network"].to<JsonObject>();
    networkObj["wifiConnected"] = status.network.wifiConnected;
    networkObj["apModeActive"] = status.network.apModeActive;
    networkObj["ntpSynced"] = status.network.ntpSynced;
    networkObj["ipAddress"] = status.network.ipAddress;
    networkObj["ssid"] = status.network.ssid;
    networkObj["mdnsHost"] = status.network.mdnsHost;
    networkObj["rssiDbm"] = status.network.rssiDbm;

    JsonObject storageObj = doc["storage"].to<JsonObject>();
    storageObj["sdMounted"] = status.storage.sdMounted;
    storageObj["littleFsMounted"] = status.storage.littleFsMounted;
    storageObj["sdTotalMB"] = bytesToRoundedMB(status.storage.sdTotalBytes);
    storageObj["sdUsedMB"] = bytesToRoundedMB(status.storage.sdUsedBytes);
    storageObj["recordsWritten"] = status.storage.recordsWritten;

    String payload;
    payload.reserve(512);
    serializeJson(doc, payload);
    sendJsonString(200, payload);
}

void WebServerService::handleGetTopics() {
    if (!requireApiAuth()) {
        return;
    }

    JsonDocument doc;
    JsonArray topicsArr = doc["topics"].to<JsonArray>();

    if (callbacks_.getTopics) {
        const std::vector<TopicSnapshot>& topics = callbacks_.getTopics();
        const uint32_t nowMillis = millis();

        for (const TopicSnapshot& snapshot : topics) {
            JsonObject item = topicsArr.add<JsonObject>();
            item["topic"] = snapshot.topic;
            item["rawPayload"] = snapshot.rawPayload;

            JsonArray fieldsArr = item["discoveredFields"].to<JsonArray>();
            for (const String& field : snapshot.discoveredFields) {
                fieldsArr.add(field);
            }

            item["lastSeenEpoch"] = snapshot.lastSeenEpoch;
            const time_t nowEpochRaw = time(nullptr);
            const uint32_t nowEpoch = (nowEpochRaw >= 1700000000) ? static_cast<uint32_t>(nowEpochRaw) : 0U;
            const uint32_t ageSec =
                (nowEpoch >= 1700000000U && snapshot.lastSeenEpoch >= 1700000000U)
                    ? ((nowEpoch >= snapshot.lastSeenEpoch) ? (nowEpoch - snapshot.lastSeenEpoch) : 0U)
                    : ((snapshot.lastSeenMillis == 0 && snapshot.lastSeenEpoch >= 1700000000U)
                           ? 0U
                           : computeAgeSeconds(snapshot.lastSeenMillis, nowMillis));
            item["ageSeconds"] = ageSec;
            item["messageCount"] = snapshot.messageCount;
        }
    }

    String payload;
    payload.reserve(1024);
    serializeJson(doc, payload);
    sendJsonString(200, payload);
}

void WebServerService::handleGetLayout() {
    if (!requireApiAuth()) {
        return;
    }

    const String layoutJson =
        callbacks_.getLayoutJson ? callbacks_.getLayoutJson() : String("{\"display\":{},\"widgets\":[]}");
    sendJsonString(200, layoutJson);
}

void WebServerService::handlePostLayout() {
    if (!requireApiAuth()) {
        return;
    }

    if (!callbacks_.saveLayoutJson) {
        sendJsonError(503, "Servico de persistencia de layout indisponivel.");
        return;
    }

    const String body = server_.arg("plain");
    if (body.isEmpty()) {
        sendJsonError(400, "Corpo JSON vazio.");
        return;
    }

    String errorMessage;
    if (!callbacks_.saveLayoutJson(body, errorMessage)) {
        sendJsonError(400, errorMessage.isEmpty() ? String("Falha ao validar ou salvar layout.") : errorMessage);
        return;
    }

    const String updatedLayout = callbacks_.getLayoutJson ? callbacks_.getLayoutJson() : body;
    sendJsonString(200, updatedLayout);
}

void WebServerService::handleGetLiveWidgets() {
    if (!requireApiAuth()) {
        return;
    }

    const String layoutJson =
        callbacks_.getLayoutJson ? callbacks_.getLayoutJson() : String("{\"display\":{},\"widgets\":[]}");

    JsonDocument doc;
    const DeserializationError parseErr = deserializeJson(doc, layoutJson);
    if (parseErr) {
        sendJsonError(500, "Falha interna ao ler layout atual.");
        return;
    }

    const std::vector<TopicSnapshot>* topicsPtr = callbacks_.getTopics ? &callbacks_.getTopics() : nullptr;
    const uint32_t nowMillis = millis();

    if (doc["widgets"].is<JsonArray>()) {
        JsonArray widgetsArr = doc["widgets"].as<JsonArray>();
        for (JsonObject widgetObj : widgetsArr) {
            const String topic = widgetObj["topic"] | "";
            const String jsonPath = widgetObj["jsonPath"] | "";

            ExtractedValue extracted;
            if (callbacks_.extractValue && !topic.isEmpty()) {
                extracted = callbacks_.extractValue(topic, jsonPath);
            }

            uint32_t ageSeconds = 0;
            bool isStale = true;
            if (topicsPtr != nullptr && !topic.isEmpty()) {
                const TopicSnapshot* snapshot = findTopicSnapshot(*topicsPtr, topic);
                if (snapshot != nullptr) {
                    const time_t nowEpochRaw = time(nullptr);
                    const uint32_t nowEpoch =
                        (nowEpochRaw >= 1700000000) ? static_cast<uint32_t>(nowEpochRaw) : 0U;
                    ageSeconds =
                        (nowEpoch >= 1700000000U && snapshot->lastSeenEpoch >= 1700000000U)
                            ? ((nowEpoch >= snapshot->lastSeenEpoch) ? (nowEpoch - snapshot->lastSeenEpoch) : 0U)
                            : ((snapshot->lastSeenMillis == 0 && snapshot->lastSeenEpoch >= 1700000000U)
                                   ? 0U
                                   : computeAgeSeconds(snapshot->lastSeenMillis, nowMillis));
                    isStale = !extracted.found || (ageSeconds >= HubLimits::STALE_READING_SECONDS);
                }
            }

            const bool validNumeric = extracted.isNumeric && std::isfinite(extracted.numericValue);
            widgetObj["found"] = extracted.found;
            widgetObj["isNumeric"] = validNumeric;
            widgetObj["numericValue"] = validNumeric ? extracted.numericValue : 0.0f;
            widgetObj["textValue"] = extracted.textValue;
            widgetObj["ageSeconds"] = ageSeconds;
            widgetObj["isStale"] = isStale;
        }
    } else {
        doc["widgets"].to<JsonArray>();
    }

    if (callbacks_.getStatus) {
        const HubRuntimeStatus status = callbacks_.getStatus();
        doc["activePage"] = status.activePage;
        doc["totalPages"] = status.totalPages;
    }

    String payload;
    payload.reserve(2048);
    serializeJson(doc, payload);
    sendJsonString(200, payload);
}

void WebServerService::handleGetHistory() {
    if (!requireApiAuth()) {
        return;
    }

    const String topic = server_.arg("topic");
    if (topic.isEmpty()) {
        sendJsonError(400, "Parametro 'topic' e obrigatorio.");
        return;
    }

    const String field = server_.arg("field");

    uint32_t hours = DEFAULT_HISTORY_HOURS;
    if (server_.hasArg("hours")) {
        uint32_t parsedHours = DEFAULT_HISTORY_HOURS;
        if (!parseUint32Arg(server_.arg("hours"), parsedHours)) {
            sendJsonError(400, "Parametro 'hours' invalido.");
            return;
        }
        hours = parsedHours;
    }

    size_t limit = DEFAULT_HISTORY_LIMIT;
    if (server_.hasArg("limit")) {
        uint32_t parsedLimit = static_cast<uint32_t>(DEFAULT_HISTORY_LIMIT);
        if (!parseUint32Arg(server_.arg("limit"), parsedLimit) || parsedLimit == 0) {
            sendJsonError(400, "Parametro 'limit' invalido.");
            return;
        }
        limit = static_cast<size_t>(parsedLimit);
    }
    if (limit > HubLimits::MAX_HISTORY_RESPONSE_POINTS) {
        limit = HubLimits::MAX_HISTORY_RESPONSE_POINTS;
    }

    const std::vector<HistoryPoint> points =
        callbacks_.queryHistory ? callbacks_.queryHistory(topic, field, hours, limit) : std::vector<HistoryPoint>{};

    JsonDocument doc;
    doc["topic"] = topic;
    doc["field"] = field;
    doc["hours"] = hours;

    JsonArray pointsArr = doc["points"].to<JsonArray>();
    for (const HistoryPoint& pt : points) {
        if (!std::isfinite(pt.value)) {
            continue;
        }
        JsonObject ptObj = pointsArr.add<JsonObject>();
        ptObj["ts"] = pt.timestamp;
        ptObj["v"] = pt.value;
    }

    String payload;
    payload.reserve(1024 + points.size() * 28);
    serializeJson(doc, payload);
    sendJsonString(200, payload);
}

void WebServerService::handleExportCsv() {
    if (!requireApiAuth()) {
        return;
    }

    const String topic = server_.arg("topic");
    if (topic.isEmpty()) {
        sendJsonError(400, "Parametro 'topic' e obrigatorio.");
        return;
    }

    const String field = server_.arg("field");

    uint32_t hours = DEFAULT_HISTORY_HOURS;
    if (server_.hasArg("hours")) {
        uint32_t parsedHours = DEFAULT_HISTORY_HOURS;
        if (!parseUint32Arg(server_.arg("hours"), parsedHours)) {
            sendJsonError(400, "Parametro 'hours' invalido.");
            return;
        }
        hours = parsedHours;
    }

    const String csvContent =
        callbacks_.exportCsv ? callbacks_.exportCsv(topic, field, hours) : String("timestamp,value\n");

    sendCorsHeaders();
    server_.sendHeader("Content-Disposition", "attachment; filename=\"history.csv\"");
    server_.sendHeader("Cache-Control", "no-store");
    server_.send(200, "text/csv; charset=utf-8", csvContent);
}

void WebServerService::handleSetBrightness() {
    if (!requireApiAuth()) {
        return;
    }

    if (!callbacks_.setBrightness) {
        sendJsonError(503, "Controle de brilho indisponivel.");
        return;
    }

    const String body = server_.arg("plain");
    JsonDocument doc;
    const DeserializationError parseErr = deserializeJson(doc, body);
    if (parseErr) {
        sendJsonError(400, "JSON invalido.");
        return;
    }

    if (!doc["brightnessPct"].is<int>() && !doc["brightnessPct"].is<float>()) {
        sendJsonError(400, "Campo 'brightnessPct' obrigatorio (0..100).");
        return;
    }

    const double rawVal = doc["brightnessPct"].as<double>();
    if (!std::isfinite(rawVal) || rawVal < 0.0 || rawVal > 100.0) {
        sendJsonError(400, "Valor de 'brightnessPct' deve estar entre 0 e 100.");
        return;
    }

    const uint8_t brightnessPct = static_cast<uint8_t>(std::lround(rawVal));
    if (!callbacks_.setBrightness(brightnessPct)) {
        sendJsonError(400, "Falha ao aplicar brilho.");
        return;
    }

    JsonDocument resp;
    resp["ok"] = true;
    resp["brightnessPct"] = brightnessPct;

    String payload;
    serializeJson(resp, payload);
    sendJsonString(200, payload);
}

void WebServerService::handleSetPage() {
    if (!requireApiAuth()) {
        return;
    }

    if (!callbacks_.setActivePage) {
        sendJsonError(503, "Controle de paginas indisponivel.");
        return;
    }

    const String body = server_.arg("plain");
    JsonDocument doc;
    const DeserializationError parseErr = deserializeJson(doc, body);
    if (parseErr) {
        sendJsonError(400, "JSON invalido.");
        return;
    }

    if (!doc["page"].is<int>()) {
        sendJsonError(400, "Campo 'page' obrigatorio (inteiro >= 0).");
        return;
    }

    const int rawPage = doc["page"].as<int>();
    if (rawPage < 0 || rawPage > 255) {
        sendJsonError(400, "Valor de 'page' fora do intervalo valido.");
        return;
    }

    const uint8_t page = static_cast<uint8_t>(rawPage);
    callbacks_.setActivePage(page);

    JsonDocument resp;
    resp["ok"] = true;
    resp["page"] = page;

    String payload;
    serializeJson(resp, payload);
    sendJsonString(200, payload);
}

void WebServerService::handleSetScreenPower() {
    if (!requireApiAuth()) {
        return;
    }

    if (!callbacks_.setScreenPower) {
        sendJsonError(503, "Controle de energia da tela indisponivel.");
        return;
    }

    const String body = server_.arg("plain");
    JsonDocument doc;
    const DeserializationError parseErr = deserializeJson(doc, body);
    if (parseErr || !doc["on"].is<bool>()) {
        sendJsonError(400, "Campo booleano 'on' obrigatorio.");
        return;
    }

    const bool on = doc["on"].as<bool>();
    callbacks_.setScreenPower(on);

    JsonDocument resp;
    resp["ok"] = true;
    resp["screenOn"] = on;

    String payload;
    serializeJson(resp, payload);
    sendJsonString(200, payload);
}

void WebServerService::handleNotFound() {
    if (server_.method() == HTTP_OPTIONS) {
        sendCorsHeaders();
        server_.send(204, "text/plain", "");
        return;
    }

    sendJsonError(404, "Rota nao encontrada.");
}

void WebServerService::sendCorsHeaders() {
    server_.sendHeader("Access-Control-Allow-Origin", "*");
    server_.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    server_.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

void WebServerService::sendJsonString(int statusCode, const String& payload) {
    sendCorsHeaders();
    server_.sendHeader("Cache-Control", "no-store");
    server_.send(statusCode, "application/json; charset=utf-8", payload);
}

void WebServerService::sendJsonError(int statusCode, const String& message) {
    JsonDocument doc;
    doc["error"] = message;

    String payload;
    serializeJson(doc, payload);
    sendJsonString(statusCode, payload);
}

bool WebServerService::parseUint32Arg(const String& raw, uint32_t& outValue) {
    String trimmed = raw;
    trimmed.trim();
    if (trimmed.isEmpty() || trimmed.charAt(0) == '-') {
        return false;
    }

    char* endPtr = nullptr;
    const unsigned long parsed = std::strtoul(trimmed.c_str(), &endPtr, 10);
    if (endPtr == trimmed.c_str() || *endPtr != '\0') {
        return false;
    }

    outValue = static_cast<uint32_t>(parsed);
    return true;
}

uint32_t WebServerService::computeAgeSeconds(uint32_t lastSeenMillis, uint32_t nowMillis) {
    return (nowMillis - lastSeenMillis) / 1000U;
}

const TopicSnapshot* WebServerService::findTopicSnapshot(const std::vector<TopicSnapshot>& topics,
                                                         const String& topicName) {
    for (const TopicSnapshot& snapshot : topics) {
        if (snapshot.topic == topicName) {
            return &snapshot;
        }
    }
    return nullptr;
}
