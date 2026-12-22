#pragma once

#include <Arduino.h>
#include <FS.h>
#include <SPI.h>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <vector>

#include "../models/HubModels.h"

class StorageManager {
public:
    StorageManager() = default;

    bool begin();
    StorageInfo getInfo() const;

    bool readConfigFile(const char* path, String& outContent) const;
    bool writeConfigFile(const char* path, const String& content);

    bool saveLastState(const String& jsonContent);
    bool loadLastState(String& outJson) const;
    size_t restoreLatestFromHistory(
        const std::function<void(const String& topic, const String& payload, uint32_t epochSec)>& onRecord) const;

    bool appendHistoryRecord(const String& topic, const String& payload, uint32_t epochSec);
    std::vector<HistoryPoint> queryHistory(
        const String& topic,
        const String& jsonPath,
        uint32_t hours,
        size_t maxPoints) const;
    String exportHistoryCsv(const String& topic, const String& jsonPath, uint32_t hours) const;
    std::vector<String> listHistoryFiles() const;

private:
    static bool ensureDir(fs::FS& fs, const char* dirPath);
    static bool ensureParentDir(fs::FS& fs, const char* filePath);
    static bool readTextFile(fs::FS& fs, const char* path, String& outContent);
    static bool writeTextFile(fs::FS& fs, const char* path, const String& content);

    static String formatDailyFilename(uint32_t epochSec);
    static String formatIsoUtc(uint32_t epochSec);
    static bool isDailyHistoryFilename(const String& filename);
    static String extractBasename(const char* rawPath);

    static bool extractNumericFromPayload(
        const String& payload,
        const String& jsonPath,
        float& outValue);
    static void downsamplePoints(std::vector<HistoryPoint>& points, size_t maxPoints);
    static String escapeCsvField(const String& value);
    static String formatCsvFloat(float value);

    SPIClass sdSpi_{HSPI};
    bool littleFsMounted_ = false;
    bool sdMounted_ = false;
    uint32_t recordsWritten_ = 0;
};
