#pragma once

#include <Arduino.h>
#include <cstddef>
#include <cstdint>

namespace HubDeviceConfig {
constexpr const char* FIRMWARE_VERSION = "1.4.0";
constexpr const char* BOARD_NAME = "JC4827W543 (ESP32-S3)";
constexpr uint32_t SERIAL_BAUD_RATE = 115200;
}  // namespace HubDeviceConfig

namespace HubAuthConfig {
constexpr const char* DEFAULT_USERNAME = "admin";
constexpr const char* DEFAULT_PASSWORD = "dogmeat";
constexpr const char* SESSION_COOKIE_NAME = "hub_session";
constexpr uint32_t SESSION_TTL_SECONDS = 86400;  // 24h
constexpr size_t MAX_SESSIONS = 4;
}  // namespace HubAuthConfig

namespace DisplayPinConfig {
// Guition JC4827W543 — Display 4.3" 480x272 NV3041A (QSPI, sem touch)
constexpr int8_t QSPI_CS = 45;
constexpr int8_t QSPI_SCK = 47;
constexpr int8_t QSPI_D0 = 21;
constexpr int8_t QSPI_D1 = 48;
constexpr int8_t QSPI_D2 = 40;
constexpr int8_t QSPI_D3 = 39;
constexpr int8_t RESET_PIN = -1;  // GFX_NOT_DEFINED
constexpr int8_t BACKLIGHT_PIN = 1;

constexpr uint16_t SCREEN_WIDTH = 480;
constexpr uint16_t SCREEN_HEIGHT = 272;
constexpr uint32_t BACKLIGHT_PWM_FREQ_HZ = 5000;
constexpr uint8_t BACKLIGHT_PWM_RES_BITS = 8;
}  // namespace DisplayPinConfig

namespace SdCardPinConfig {
// Slot MicroSD (SPI no JC4827W543: CS=10, MOSI/CMD=11, SCK/CLK=12, MISO/D0=13)
constexpr int8_t CS = 10;
constexpr int8_t SCK = 12;
constexpr int8_t MOSI = 11;
constexpr int8_t MISO = 13;
constexpr uint32_t SPI_FREQ_HZ = 8000000;
constexpr uint32_t SPI_FALLBACK_FREQ_HZ = 4000000;
}  // namespace SdCardPinConfig

namespace ButtonPinConfig {
// Botao SW1 (BOOT) integrado na placa JC4827W543 (ativo em LOW com pull-up)
constexpr int8_t SW1_BOOT_PIN = 0;
constexpr uint32_t DEBOUNCE_MS = 50;
}  // namespace ButtonPinConfig

namespace HubLimits {
constexpr size_t MAX_WIDGETS = 24;
constexpr size_t MAX_TRACKED_TOPICS = 48;
constexpr size_t MAX_FIELDS_PER_TOPIC = 16;
constexpr size_t MAX_PAYLOAD_BYTES = 1024;
constexpr size_t MAX_HISTORY_RESPONSE_POINTS = 240;

constexpr uint16_t MQTT_BROKER_PORT = 1883;
constexpr uint16_t WEB_SERVER_PORT = 80;

constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 15000;
constexpr uint32_t WIFI_RECONNECT_INTERVAL_MS = 30000;
constexpr uint32_t DISPLAY_REFRESH_INTERVAL_MS = 1000;
constexpr uint32_t STATE_SAVE_DEBOUNCE_MS = 5000;
constexpr uint32_t STALE_READING_SECONDS = 900;  // 15 min sem atualizacao marca como antigo

// Horario NTP (padrao Brasilia UTC-3)
constexpr const char* NTP_SERVER_1 = "pool.ntp.org";
constexpr const char* NTP_SERVER_2 = "a.st1.ntp.br";
constexpr long GMT_OFFSET_SEC = -3 * 3600;
constexpr int DAYLIGHT_OFFSET_SEC = 0;
}  // namespace HubLimits

namespace StoragePaths {
constexpr const char* CONFIG_DIR = "/config";
constexpr const char* LAYOUT_FILE = "/config/layout.json";
constexpr const char* LAST_STATE_FILE = "/config/last_state.json";
constexpr const char* HISTORY_DIR = "/history";
}  // namespace StoragePaths
