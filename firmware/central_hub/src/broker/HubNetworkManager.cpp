#include "HubNetworkManager.h"

#include <ESPmDNS.h>
#include <WiFi.h>
#include <cstdio>
#include <time.h>

#include "../../config.h"

namespace {
constexpr const char* DEFAULT_FALLBACK_AP_SSID = "Central-Broker-Setup";
constexpr uint32_t WIFI_POLL_INTERVAL_MS = 100;
constexpr size_t MIN_WPA2_PASSWORD_LEN = 8;

String safeString(const char* value) {
    return (value != nullptr) ? String(value) : String();
}
}  // namespace

HubNetworkManager::HubNetworkManager(const NetworkCredentials& creds)
    : ssid_(safeString(creds.ssid)),
      password_(safeString(creds.password)),
      mdnsHostname_(safeString(creds.mdnsHostname)),
      useStaticIp_(creds.useStaticIp),
      staticIp_(creds.staticIp[0], creds.staticIp[1], creds.staticIp[2], creds.staticIp[3]),
      gatewayIp_(creds.gatewayIp[0], creds.gatewayIp[1], creds.gatewayIp[2], creds.gatewayIp[3]),
      subnetMask_(creds.subnetMask[0], creds.subnetMask[1], creds.subnetMask[2], creds.subnetMask[3]),
      dnsIp_(creds.dnsIp[0], creds.dnsIp[1], creds.dnsIp[2], creds.dnsIp[3]),
      fallbackApSsid_(safeString(creds.fallbackApSsid)),
      fallbackApPassword_(safeString(creds.fallbackApPassword)) {
    if (fallbackApSsid_.isEmpty()) {
        fallbackApSsid_ = DEFAULT_FALLBACK_AP_SSID;
    }
}

void HubNetworkManager::begin() {
    WiFi.persistent(false);
    WiFi.setAutoReconnect(true);

    if (!mdnsHostname_.isEmpty()) {
        WiFi.setHostname(mdnsHostname_.c_str());
    }

    if (ssid_.isEmpty()) {
        startFallbackAp();
        return;
    }

    WiFi.mode(WIFI_STA);
    configureStaticIpIfEnabled();
    WiFi.begin(ssid_.c_str(), password_.c_str());

    const uint32_t startMs = millis();
    while (WiFi.status() != WL_CONNECTED &&
           (millis() - startMs) < HubLimits::WIFI_CONNECT_TIMEOUT_MS) {
        delay(WIFI_POLL_INTERVAL_MS);
    }

    if (WiFi.status() == WL_CONNECTED) {
        wasWifiConnected_ = true;
        apModeActive_ = false;
        startNetworkServices();
    } else {
        wasWifiConnected_ = false;
        startFallbackAp();
    }

    lastReconnectAttemptMs_ = millis();
}

void HubNetworkManager::loop() {
    ntpSynced_ = (getCurrentEpoch() > 0);

    const bool currentlyConnected = (WiFi.status() == WL_CONNECTED);

    if (currentlyConnected) {
        if (!wasWifiConnected_) {
            if (apModeActive_) {
                stopFallbackAp();
            }
            startNetworkServices();
            wasWifiConnected_ = true;
        }
        return;
    }

    if (wasWifiConnected_) {
        wasWifiConnected_ = false;
        mdnsStarted_ = false;
        lastReconnectAttemptMs_ = millis();
    }

    if (ssid_.isEmpty()) {
        return;
    }

    const uint32_t nowMs = millis();
    if ((nowMs - lastReconnectAttemptMs_) >= HubLimits::WIFI_RECONNECT_INTERVAL_MS) {
        lastReconnectAttemptMs_ = nowMs;
        configureStaticIpIfEnabled();
        WiFi.begin(ssid_.c_str(), password_.c_str());
    }
}

NetworkInfo HubNetworkManager::getInfo() const {
    NetworkInfo info;
    const bool wifiConnected = (WiFi.status() == WL_CONNECTED);

    info.wifiConnected = wifiConnected;
    info.apModeActive = apModeActive_;
    info.ntpSynced = ntpSynced_ || (getCurrentEpoch() > 0);

    if (wifiConnected) {
        info.ipAddress = WiFi.localIP().toString();
        info.ssid = WiFi.SSID();
        info.rssiDbm = WiFi.RSSI();
    } else if (apModeActive_) {
        info.ipAddress = WiFi.softAPIP().toString();
        info.ssid = fallbackApSsid_;
        info.rssiDbm = 0;
    } else {
        info.ipAddress = "0.0.0.0";
        info.ssid = ssid_;
        info.rssiDbm = 0;
    }

    if (!mdnsHostname_.isEmpty()) {
        info.mdnsHost = mdnsHostname_ + ".local";
    }

    return info;
}

uint32_t HubNetworkManager::getCurrentEpoch() const {
    const time_t now = time(nullptr);
    return (now >= MIN_VALID_EPOCH) ? static_cast<uint32_t>(now) : 0U;
}

String HubNetworkManager::getFormattedTime() const {
    const time_t now = time(nullptr);
    if (now < MIN_VALID_EPOCH) {
        return "--:--";
    }

    struct tm timeInfo {};
    if (localtime_r(&now, &timeInfo) == nullptr) {
        return "--:--";
    }

    char buffer[6];
    snprintf(buffer, sizeof(buffer), "%02d:%02d", timeInfo.tm_hour, timeInfo.tm_min);
    return String(buffer);
}

void HubNetworkManager::configureStaticIpIfEnabled() {
    if (!useStaticIp_) {
        return;
    }

    WiFi.config(staticIp_, gatewayIp_, subnetMask_, dnsIp_);
}

void HubNetworkManager::startNetworkServices() {
    if (!mdnsHostname_.isEmpty()) {
        if (mdnsStarted_) {
            MDNS.end();
            mdnsStarted_ = false;
        }
        if (MDNS.begin(mdnsHostname_.c_str())) {
            MDNS.addService("http", "tcp", HubLimits::WEB_SERVER_PORT);
            MDNS.addService("mqtt", "tcp", HubLimits::MQTT_BROKER_PORT);
            mdnsStarted_ = true;
        }
    }

    configTime(HubLimits::GMT_OFFSET_SEC,
               HubLimits::DAYLIGHT_OFFSET_SEC,
               HubLimits::NTP_SERVER_1,
               HubLimits::NTP_SERVER_2);
}

void HubNetworkManager::startFallbackAp() {
    WiFi.mode(WIFI_AP_STA);

    if (fallbackApPassword_.length() >= MIN_WPA2_PASSWORD_LEN) {
        WiFi.softAP(fallbackApSsid_.c_str(), fallbackApPassword_.c_str());
    } else {
        WiFi.softAP(fallbackApSsid_.c_str());
    }

    apModeActive_ = true;
}

void HubNetworkManager::stopFallbackAp() {
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    apModeActive_ = false;
}
