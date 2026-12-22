#pragma once

#include <Arduino.h>
#include <IPAddress.h>
#include <cstdint>
#include <time.h>

#include "../models/HubModels.h"

struct NetworkCredentials {
    const char* ssid;
    const char* password;
    const char* mdnsHostname;
    bool useStaticIp;
    uint8_t staticIp[4];
    uint8_t gatewayIp[4];
    uint8_t subnetMask[4];
    uint8_t dnsIp[4];
    const char* fallbackApSsid;
    const char* fallbackApPassword;
};

class HubNetworkManager {
 public:
    explicit HubNetworkManager(const NetworkCredentials& creds);

    void begin();
    void loop();

    NetworkInfo getInfo() const;
    uint32_t getCurrentEpoch() const;
    String getFormattedTime() const;

 private:
    static constexpr time_t MIN_VALID_EPOCH = 1700000000;

    void configureStaticIpIfEnabled();
    void startNetworkServices();
    void startFallbackAp();
    void stopFallbackAp();

    String ssid_;
    String password_;
    String mdnsHostname_;
    bool useStaticIp_ = false;
    IPAddress staticIp_;
    IPAddress gatewayIp_;
    IPAddress subnetMask_;
    IPAddress dnsIp_;
    String fallbackApSsid_;
    String fallbackApPassword_;

    bool apModeActive_ = false;
    bool mdnsStarted_ = false;
    bool ntpSynced_ = false;
    bool wasWifiConnected_ = false;
    uint32_t lastReconnectAttemptMs_ = 0;
};
