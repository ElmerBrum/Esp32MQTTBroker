#pragma once

#include <Arduino.h>
#include <cstdint>
#include <vector>

#include "../models/HubModels.h"

class SensorRegistry {
 public:
    void recordMessage(const String& topic, const String& payload, uint32_t epochSec);
    void restoreSnapshot(const String& topic,
                         const String& payload,
                         uint32_t epochSec,
                         uint32_t messageCount = 1);

    ExtractedValue extractValue(const String& topic, const String& jsonPath) const;
    static ExtractedValue extractFromPayload(const String& payload, const String& jsonPath);

    const TopicSnapshot* findTopic(const String& topic) const;
    const std::vector<TopicSnapshot>& getAllTopics() const;
    uint32_t getTotalMessageCount() const;
    bool isStale(const String& topic, uint32_t staleSeconds, uint32_t currentEpoch = 0) const;
    static uint32_t computeAgeSeconds(const TopicSnapshot& snapshot,
                                      uint32_t currentEpoch,
                                      uint32_t nowMillis);

    String serializeSnapshotsJson() const;
    size_t loadSnapshotsFromJson(const String& jsonContent);

 private:
    TopicSnapshot& findOrCreateTopic(const String& topic, uint32_t nowMs);
    static void discoverJsonFields(const String& payload, std::vector<String>& discoveredFields);

    std::vector<TopicSnapshot> topics_;
    uint32_t totalMessageCount_ = 0;
};
