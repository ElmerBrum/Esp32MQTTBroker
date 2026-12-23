#pragma once

#include <Arduino.h>
#include <cstdint>
#include <vector>

struct WidgetConfig {
    String id;
    String title;
    String topic;
    String jsonPath;         // Ex.: "temperature_c", "battery.voltage_v" ou "" para valor bruto
    String unit;             // Ex.: "C", "%", "V", "ppm"
    String colorHex = "#38bdf8";
    uint8_t decimals = 2;
    uint8_t page = 0;        // Pagina na tela fisica (0..N)
    uint8_t order = 0;       // Ordem de exibicao
    bool showOnScreen = true;
    bool showOnWeb = true;
    bool hasMinAlert = false;
    float minAlert = 0.0f;
    bool hasMaxAlert = false;
    float maxAlert = 0.0f;
};

struct DisplaySettings {
    uint8_t gridCols = 2;             // 1, 2 ou 3 colunas na tela 480x272
    uint8_t gridRows = 2;             // 1 ou 2 linhas na tela 480x272
    uint16_t pageRotateSeconds = 10;  // 0 = fixo na pagina atual; >0 = alterna paginas automaticamente
    uint8_t brightnessPct = 85;       // 5..100% PWM backlight
    uint8_t rotation = 0;             // 0 = paisagem padrao, 2 = 180 graus
    String title = "Central IoT";
    String theme = "dark_hc";         // "dark_hc" (preto puro), "slate", "light_hc"
    float gamma = 1.8f;               // 1.0..2.6 (LUT 256 bytes, custo zero por frame)
    bool invertColors = false;        // Comando hardware INVON/INVOFF do NV3041A
};

struct HubLayoutConfig {
    DisplaySettings display;
    std::vector<WidgetConfig> widgets;
};

struct ExtractedValue {
    bool found = false;
    bool isNumeric = false;
    float numericValue = 0.0f;
    String textValue;
};

struct TopicSnapshot {
    String topic;
    String rawPayload;
    std::vector<String> discoveredFields;  // Chaves JSON extraidas (ex.: "temperature_c", "battery.voltage_v")
    uint32_t lastSeenEpoch = 0;            // Unix timestamp (0 se NTP ainda nao sincronizou)
    uint32_t lastSeenMillis = 0;           // millis() local
    uint32_t messageCount = 0;
};

struct HistoryPoint {
    uint32_t timestamp = 0;
    float value = 0.0f;
};

struct StorageInfo {
    bool sdMounted = false;
    bool littleFsMounted = false;
    uint64_t sdTotalBytes = 0;
    uint64_t sdUsedBytes = 0;
    uint32_t recordsWritten = 0;
};

struct NetworkInfo {
    bool wifiConnected = false;
    bool apModeActive = false;
    bool ntpSynced = false;
    String ipAddress;
    String ssid;
    String mdnsHost;
    int32_t rssiDbm = 0;
};

struct HubRuntimeStatus {
    NetworkInfo network;
    StorageInfo storage;
    uint32_t uptimeSeconds = 0;
    uint32_t freeHeapBytes = 0;
    uint32_t freePsramBytes = 0;
    uint32_t totalMqttMessages = 0;
    size_t trackedTopicCount = 0;
    uint8_t activePage = 0;
    uint8_t totalPages = 1;
    bool screenOn = true;
};
