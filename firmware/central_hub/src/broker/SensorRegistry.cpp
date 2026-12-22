#include "SensorRegistry.h"

#include <ArduinoJson.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "../../config.h"

namespace {
constexpr uint8_t MAX_JSON_RECURSION_DEPTH = 6;

bool tryParseFloat(const String& text, float& outValue) {
    if (text.isEmpty()) {
        return false;
    }

    char* endPtr = nullptr;
    const float parsed = strtof(text.c_str(), &endPtr);
    if (endPtr == text.c_str() || *endPtr != '\0' || !std::isfinite(parsed)) {
        return false;
    }

    outValue = parsed;
    return true;
}

void collectJsonLeafPaths(JsonObjectConst object,
                          const String& prefix,
                          uint8_t depth,
                          std::vector<String>& discoveredFields) {
    if (depth > MAX_JSON_RECURSION_DEPTH ||
        discoveredFields.size() >= HubLimits::MAX_FIELDS_PER_TOPIC) {
        return;
    }

    for (JsonPairConst kv : object) {
        if (discoveredFields.size() >= HubLimits::MAX_FIELDS_PER_TOPIC) {
            return;
        }

        const char* keyCstr = kv.key().c_str();
        if (keyCstr == nullptr || keyCstr[0] == '\0') {
            continue;
        }

        const String currentPath = prefix.isEmpty() ? String(keyCstr) : (prefix + "." + keyCstr);
        const JsonVariantConst value = kv.value();

        if (value.is<JsonObjectConst>()) {
            collectJsonLeafPaths(value.as<JsonObjectConst>(),
                                 currentPath,
                                 static_cast<uint8_t>(depth + 1),
                                 discoveredFields);
            continue;
        }

        if (value.is<JsonArrayConst>() || value.isNull()) {
            continue;
        }

        const auto exists = std::find(discoveredFields.begin(),
                                      discoveredFields.end(),
                                      currentPath);
        if (exists == discoveredFields.end()) {
            discoveredFields.push_back(currentPath);
        }
    }
}
}  // namespace

void SensorRegistry::recordMessage(const String& topic,
                                   const String& payload,
                                   uint32_t epochSec) {
    if (topic.isEmpty()) {
        return;
    }

    const uint32_t nowMs = millis();
    const String safePayload = (payload.length() > HubLimits::MAX_PAYLOAD_BYTES)
                                   ? payload.substring(0, HubLimits::MAX_PAYLOAD_BYTES)
                                   : payload;

    TopicSnapshot& snapshot = findOrCreateTopic(topic, nowMs);
    snapshot.rawPayload = safePayload;
    snapshot.lastSeenMillis = nowMs;
    if (epochSec > 0) {
        snapshot.lastSeenEpoch = epochSec;
    }
    snapshot.messageCount++;
    totalMessageCount_++;

    discoverJsonFields(safePayload, snapshot.discoveredFields);
}

void SensorRegistry::restoreSnapshot(const String& topic,
                                     const String& payload,
                                     uint32_t epochSec,
                                     uint32_t messageCount) {
    if (topic.isEmpty()) {
        return;
    }

    const uint32_t nowMs = millis();
    const String safePayload = (payload.length() > HubLimits::MAX_PAYLOAD_BYTES)
                                   ? payload.substring(0, HubLimits::MAX_PAYLOAD_BYTES)
                                   : payload;

    TopicSnapshot& snapshot = findOrCreateTopic(topic, nowMs);
    snapshot.rawPayload = safePayload;
    snapshot.lastSeenMillis = 0;  // Restaurado de boot anterior; idade usa lastSeenEpoch
    snapshot.lastSeenEpoch = epochSec;
    snapshot.messageCount = (messageCount > 0) ? messageCount : 1;

    snapshot.discoveredFields.clear();
    discoverJsonFields(safePayload, snapshot.discoveredFields);
}

ExtractedValue SensorRegistry::extractValue(const String& topic,
                                            const String& jsonPath) const {
    const TopicSnapshot* snapshot = findTopic(topic);
    if (snapshot == nullptr) {
        return ExtractedValue{};
    }

    return extractFromPayload(snapshot->rawPayload, jsonPath);
}

ExtractedValue SensorRegistry::extractFromPayload(const String& payload,
                                                  const String& jsonPath) {
    ExtractedValue result;

    if (jsonPath.isEmpty()) {
        String trimmed = payload;
        trimmed.trim();
        if (trimmed.isEmpty()) {
            return result;
        }

        result.found = true;
        result.textValue = trimmed;

        float parsed = 0.0f;
        if (tryParseFloat(trimmed, parsed)) {
            result.isNumeric = true;
            result.numericValue = parsed;
        }
        return result;
    }

    JsonDocument doc;
    if (deserializeJson(doc, payload) != DeserializationError::Ok) {
        return result;
    }

    JsonVariantConst current = doc.as<JsonVariantConst>();
    int startIdx = 0;
    const int pathLen = static_cast<int>(jsonPath.length());

    while (startIdx <= pathLen) {
        if (!current.is<JsonObjectConst>()) {
            return result;
        }

        const int dotIdx = jsonPath.indexOf('.', startIdx);
        const String segment = (dotIdx == -1) ? jsonPath.substring(startIdx)
                                              : jsonPath.substring(startIdx, dotIdx);
        if (segment.isEmpty()) {
            return result;
        }

        const JsonObjectConst obj = current.as<JsonObjectConst>();
        const JsonVariantConst next = obj[segment.c_str()];
        if (next.isNull()) {
            return result;
        }

        current = next;
        if (dotIdx == -1) {
            break;
        }
        startIdx = dotIdx + 1;
    }

    if (current.is<bool>()) {
        result.found = true;
        result.isNumeric = false;
        result.textValue = current.as<bool>() ? "true" : "false";
        return result;
    }

    if (current.is<float>()) {
        const float numeric = current.as<float>();
        if (std::isfinite(numeric)) {
            result.found = true;
            result.isNumeric = true;
            result.numericValue = numeric;
            result.textValue = current.as<String>();
        }
        return result;
    }

    if (current.is<const char*>()) {
        String strValue = current.as<String>();
        strValue.trim();
        result.found = true;
        result.textValue = strValue;

        float parsed = 0.0f;
        if (tryParseFloat(strValue, parsed)) {
            result.isNumeric = true;
            result.numericValue = parsed;
        }
        return result;
    }

    serializeJson(current, result.textValue);
    result.found = !result.textValue.isEmpty();
    result.isNumeric = false;
    return result;
}

const TopicSnapshot* SensorRegistry::findTopic(const String& topic) const {
    for (const TopicSnapshot& entry : topics_) {
        if (entry.topic == topic) {
            return &entry;
        }
    }
    return nullptr;
}

const std::vector<TopicSnapshot>& SensorRegistry::getAllTopics() const {
    return topics_;
}

uint32_t SensorRegistry::getTotalMessageCount() const {
    return totalMessageCount_;
}

bool SensorRegistry::isStale(const String& topic,
                             uint32_t staleSeconds,
                             uint32_t currentEpoch) const {
    const TopicSnapshot* snapshot = findTopic(topic);
    if (snapshot == nullptr) {
        return true;
    }

    if (staleSeconds == 0) {
        return false;
    }

    const uint32_t ageSec = computeAgeSeconds(*snapshot, currentEpoch, millis());
    return ageSec >= staleSeconds;
}

uint32_t SensorRegistry::computeAgeSeconds(const TopicSnapshot& snapshot,
                                           uint32_t currentEpoch,
                                           uint32_t nowMillis) {
    constexpr uint32_t MIN_VALID_EPOCH = 1700000000UL;
    if (currentEpoch >= MIN_VALID_EPOCH && snapshot.lastSeenEpoch >= MIN_VALID_EPOCH) {
        return (currentEpoch >= snapshot.lastSeenEpoch)
                   ? (currentEpoch - snapshot.lastSeenEpoch)
                   : 0U;
    }

    if (snapshot.lastSeenMillis == 0 && snapshot.lastSeenEpoch >= MIN_VALID_EPOCH) {
        return 0U;
    }

    return static_cast<uint32_t>(nowMillis - snapshot.lastSeenMillis) / 1000UL;
}

String SensorRegistry::serializeSnapshotsJson() const {
    JsonDocument doc;
    JsonArray arr = doc["topics"].to<JsonArray>();

    for (const TopicSnapshot& entry : topics_) {
        JsonObject item = arr.add<JsonObject>();
        item["t"] = entry.topic;
        item["p"] = entry.rawPayload;
        item["ts"] = entry.lastSeenEpoch;
        item["n"] = entry.messageCount;
    }

    String out;
    out.reserve(512 + topics_.size() * 128);
    serializeJson(doc, out);
    return out;
}

size_t SensorRegistry::loadSnapshotsFromJson(const String& jsonContent) {
    if (jsonContent.isEmpty()) {
        return 0;
    }

    JsonDocument doc;
    if (deserializeJson(doc, jsonContent) != DeserializationError::Ok) {
        return 0;
    }

    if (!doc["topics"].is<JsonArrayConst>()) {
        return 0;
    }

    size_t loaded = 0;
    for (JsonVariantConst itemVar : doc["topics"].as<JsonArrayConst>()) {
        if (!itemVar.is<JsonObjectConst>()) {
            continue;
        }
        JsonObjectConst item = itemVar.as<JsonObjectConst>();
        const char* topicCstr = item["t"] | "";
        const char* payloadCstr = item["p"] | "";
        const uint32_t ts = item["ts"] | 0U;
        const uint32_t count = item["n"] | 1U;

        if (topicCstr[0] == '\0') {
            continue;
        }
        restoreSnapshot(String(topicCstr), String(payloadCstr), ts, count);
        ++loaded;
    }

    return loaded;
}

TopicSnapshot& SensorRegistry::findOrCreateTopic(const String& topic, uint32_t nowMs) {
    for (TopicSnapshot& entry : topics_) {
        if (entry.topic == topic) {
            return entry;
        }
    }

    if (topics_.size() >= HubLimits::MAX_TRACKED_TOPICS) {
        auto oldestIt = topics_.begin();
        uint32_t maxAgeMs = nowMs - oldestIt->lastSeenMillis;

        for (auto it = topics_.begin() + 1; it != topics_.end(); ++it) {
            const uint32_t ageMs = nowMs - it->lastSeenMillis;
            if (ageMs > maxAgeMs) {
                maxAgeMs = ageMs;
                oldestIt = it;
            }
        }

        *oldestIt = TopicSnapshot{};
        oldestIt->topic = topic;
        return *oldestIt;
    }

    topics_.emplace_back();
    TopicSnapshot& created = topics_.back();
    created.topic = topic;
    return created;
}

void SensorRegistry::discoverJsonFields(const String& payload,
                                        std::vector<String>& discoveredFields) {
    if (discoveredFields.size() >= HubLimits::MAX_FIELDS_PER_TOPIC) {
        return;
    }

    JsonDocument doc;
    if (deserializeJson(doc, payload) != DeserializationError::Ok) {
        return;
    }

    if (!doc.is<JsonObjectConst>()) {
        return;
    }

    collectJsonLeafPaths(doc.as<JsonObjectConst>(), "", 0, discoveredFields);
}
