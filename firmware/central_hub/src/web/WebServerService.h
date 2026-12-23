#pragma once

#include <Arduino.h>
#include <WebServer.h>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include "../../config.h"
#include "../models/HubModels.h"
#include "AuthManager.h"

struct WebServiceCallbacks {
    std::function<HubRuntimeStatus()> getStatus;
    std::function<String()> getLayoutJson;
    std::function<bool(const String& body, String& outError)> saveLayoutJson;
    std::function<const std::vector<TopicSnapshot>&()> getTopics;
    std::function<ExtractedValue(const String& topic, const String& jsonPath)> extractValue;
    std::function<std::vector<HistoryPoint>(const String& topic, const String& jsonPath, uint32_t hours, size_t maxPoints)> queryHistory;
    std::function<String(const String& topic, const String& jsonPath, uint32_t hours)> exportCsv;
    std::function<bool(uint8_t brightnessPct)> setBrightness;
    std::function<void(uint8_t page)> setActivePage;
    std::function<void(bool on)> setScreenPower;
};

class WebServerService {
public:
    WebServerService(uint16_t port,
                     WebServiceCallbacks callbacks,
                     const char* authUser,
                     const char* authPass);

    void begin();
    void loop();

private:
    WebServer server_;
    WebServiceCallbacks callbacks_;
    AuthManager authManager_;
    bool started_ = false;

    void registerRoutes();
    bool isRequestAuthenticated();
    bool requireApiAuth();

    void handleLoginPage();
    void handleLogin();
    void handleLogout();
    void handleRoot();
    void handleGetStatus();
    void handleGetTopics();
    void handleGetLayout();
    void handlePostLayout();
    void handleGetLiveWidgets();
    void handleGetHistory();
    void handleExportCsv();
    void handleSetBrightness();
    void handleSetPage();
    void handleSetScreenPower();
    void handleNotFound();

    void sendCorsHeaders();
    void sendJsonString(int statusCode, const String& payload);
    void sendJsonError(int statusCode, const String& message);

    static bool parseUint32Arg(const String& raw, uint32_t& outValue);
    static uint32_t computeAgeSeconds(uint32_t lastSeenMillis, uint32_t nowMillis);
    static const TopicSnapshot* findTopicSnapshot(const std::vector<TopicSnapshot>& topics, const String& topicName);
};
