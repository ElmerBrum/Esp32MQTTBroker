#pragma once

#include <Arduino.h>
#include <cstdint>
#include <vector>

#include "../models/HubModels.h"

class SensorRegistry {
 public:
    void recordMessage(const String& topic, const String& payload, uint32_t epochSec);

    ExtractedValue extractValue(const String& topic, const String& jsonPath) const;
    static ExtractedValue extractFromPayload(const String& payload, const String& jsonPath);

    const TopicSnapshot* findTopic(const String& topic) const;
    const std::vector<TopicSnapshot>& getAllTopics() const;
    uint32_t getTotalMessageCount() const;
    bool isStale(const String& topic, uint32_t staleSeconds) const;

 private:
    TopicSnapshot& findOrCreateTopic(const String& topic, uint32_t nowMs);
    static void discoverJsonFields(const String& payload, std::vector<String>& discoveredFields);

    std::vector<TopicSnapshot> topics_;
    uint32_t totalMessageCount_ = 0;
};
