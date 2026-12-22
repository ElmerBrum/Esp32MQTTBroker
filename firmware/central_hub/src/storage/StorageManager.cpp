#include "StorageManager.h"

#include <ArduinoJson.h>
#include <LittleFS.h>
#include <SD.h>
#include <time.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "../../config.h"

namespace {
constexpr uint32_t MIN_VALID_EPOCH_SEC = 1700000000UL;
constexpr size_t MAX_HISTORY_FILES_UNBOUNDED = 30;
constexpr size_t MAX_RAW_HISTORY_POINTS = 4096;
constexpr size_t MAX_CSV_EXPORT_POINTS = 2000;
constexpr const char* UNSYNCED_HISTORY_FILENAME = "unsynced.jsonl";

bool parseStrictFloat(const char* text, float& outValue) {
    if (text == nullptr) {
        return false;
    }
    while (*text != '\0' && std::isspace(static_cast<unsigned char>(*text))) {
        ++text;
    }
    if (*text == '\0') {
        return false;
    }
    char* endPtr = nullptr;
    const float parsed = std::strtof(text, &endPtr);
    if (endPtr == text) {
        return false;
    }
    while (*endPtr != '\0' && std::isspace(static_cast<unsigned char>(*endPtr))) {
        ++endPtr;
    }
    if (*endPtr != '\0' || !std::isfinite(parsed)) {
        return false;
    }
    outValue = parsed;
    return true;
}

bool extractNumericLeaf(JsonVariantConst variant, float& outValue) {
    if (variant.isNull() || variant.is<bool>()) {
        return false;
    }
    if (variant.is<float>() || variant.is<double>() || variant.is<long>() || variant.is<unsigned long>()) {
        const float val = variant.as<float>();
        if (std::isfinite(val)) {
            outValue = val;
            return true;
        }
        return false;
    }
    if (variant.is<const char*>()) {
        return parseStrictFloat(variant.as<const char*>(), outValue);
    }
    return false;
}

bool extractNumericByPath(JsonVariantConst root, const String& jsonPath, float& outValue) {
    if (jsonPath.isEmpty()) {
        return extractNumericLeaf(root, outValue);
    }

    JsonVariantConst current = root;
    int start = 0;
    const int pathLen = static_cast<int>(jsonPath.length());

    while (start <= pathLen) {
        const int dotPos = jsonPath.indexOf('.', start);
        const String segment = (dotPos < 0) ? jsonPath.substring(start) : jsonPath.substring(start, dotPos);
        if (segment.isEmpty()) {
            return false;
        }

        if (current.is<JsonObjectConst>()) {
            current = current[segment];
        } else if (current.is<JsonArrayConst>()) {
            char* endPtr = nullptr;
            const long idx = std::strtol(segment.c_str(), &endPtr, 10);
            if (endPtr == segment.c_str() || *endPtr != '\0' || idx < 0) {
                return false;
            }
            current = current[static_cast<size_t>(idx)];
        } else {
            return false;
        }

        if (current.isNull()) {
            return false;
        }

        if (dotPos < 0) {
            break;
        }
        start = dotPos + 1;
    }

    return extractNumericLeaf(current, outValue);
}

bool topicNeedsJsonEscape(const String& topic) {
    for (size_t i = 0; i < topic.length(); ++i) {
        const unsigned char ch = static_cast<unsigned char>(topic[i]);
        if (ch == '"' || ch == '\\' || ch < 0x20) {
            return true;
        }
    }
    return false;
}
}  // namespace

bool StorageManager::begin() {
    littleFsMounted_ = LittleFS.begin(true);
    if (littleFsMounted_) {
        ensureDir(LittleFS, StoragePaths::CONFIG_DIR);
        ensureDir(LittleFS, StoragePaths::HISTORY_DIR);
    }

    struct SdProbeProfile {
        const char* label;
        int8_t sck;
        int8_t miso;
        int8_t mosi;
        int8_t cs;
        uint32_t freqHz;
    };

    // Variantes da placa JC4827W543 podem mapear MOSI/MISO em (13/11) ou (11/13).
    // Testamos ambas com clock conservador (4 MHz e 1 MHz) para maxima compatibilidade.
    const SdProbeProfile profiles[] = {
        {"MOSI=13/MISO=11 @4MHz", SdCardPinConfig::SCK, 11, 13, SdCardPinConfig::CS, 4000000},
        {"MOSI=11/MISO=13 @4MHz", SdCardPinConfig::SCK, 13, 11, SdCardPinConfig::CS, 4000000},
        {"MOSI=13/MISO=11 @1MHz", SdCardPinConfig::SCK, 11, 13, SdCardPinConfig::CS, 1000000},
        {"MOSI=11/MISO=13 @1MHz", SdCardPinConfig::SCK, 13, 11, SdCardPinConfig::CS, 1000000},
    };

    sdMounted_ = false;
    for (const SdProbeProfile& profile : profiles) {
        pinMode(profile.cs, OUTPUT);
        digitalWrite(profile.cs, HIGH);
        delay(10);

        sdSpi_.begin(profile.sck, profile.miso, profile.mosi, profile.cs);
        if (SD.begin(profile.cs, sdSpi_, profile.freqHz) && SD.cardType() != CARD_NONE) {
            sdMounted_ = true;
            ensureDir(SD, StoragePaths::CONFIG_DIR);
            ensureDir(SD, StoragePaths::HISTORY_DIR);
            Serial.printf("[Storage] MicroSD montado (%s): %llu MB\n",
                          profile.label,
                          static_cast<unsigned long long>(SD.cardSize() / (1024ULL * 1024ULL)));
            break;
        }

        SD.end();
        sdSpi_.end();
        delay(20);
    }

    if (!sdMounted_) {
        Serial.println("[Storage] MicroSD nao detectado em nenhum perfil SPI (usando LittleFS para config).");
    }

    return littleFsMounted_ || sdMounted_;
}

StorageInfo StorageManager::getInfo() const {
    StorageInfo info;
    info.sdMounted = sdMounted_;
    info.littleFsMounted = littleFsMounted_;
    info.recordsWritten = recordsWritten_;

    if (sdMounted_) {
        info.sdTotalBytes = SD.totalBytes();
        info.sdUsedBytes = SD.usedBytes();
    }

    return info;
}

bool StorageManager::readConfigFile(const char* path, String& outContent) const {
    if (path == nullptr || path[0] == '\0') {
        return false;
    }

    if (sdMounted_ && SD.exists(path)) {
        if (readTextFile(SD, path, outContent)) {
            return true;
        }
    }

    if (littleFsMounted_ && LittleFS.exists(path)) {
        if (readTextFile(LittleFS, path, outContent)) {
            return true;
        }
    }

    return false;
}

bool StorageManager::writeConfigFile(const char* path, const String& content) {
    if (path == nullptr || path[0] == '\0') {
        return false;
    }

    bool wroteLittleFs = false;
    if (littleFsMounted_) {
        wroteLittleFs = writeTextFile(LittleFS, path, content);
    }

    bool wroteSd = false;
    if (sdMounted_) {
        wroteSd = writeTextFile(SD, path, content);
    }

    return wroteLittleFs || wroteSd;
}

bool StorageManager::saveLastState(const String& jsonContent) {
    // Prefere gravar apenas no MicroSD quando montado para poupar a flash interna do ESP32-S3
    if (sdMounted_) {
        return writeTextFile(SD, StoragePaths::LAST_STATE_FILE, jsonContent);
    }
    if (littleFsMounted_) {
        return writeTextFile(LittleFS, StoragePaths::LAST_STATE_FILE, jsonContent);
    }
    return false;
}

bool StorageManager::loadLastState(String& outJson) const {
    return readConfigFile(StoragePaths::LAST_STATE_FILE, outJson);
}

size_t StorageManager::restoreLatestFromHistory(
    const std::function<void(const String& topic, const String& payload, uint32_t epochSec)>& onRecord) const {
    if (!sdMounted_ || !onRecord) {
        return 0;
    }

    const std::vector<String> files = listHistoryFiles();
    if (files.empty()) {
        return 0;
    }

    // Percorre os 2 arquivos diarios mais recentes (mais recente por ultimo)
    const size_t startIdx = (files.size() > 2U) ? (files.size() - 2U) : 0U;
    size_t restoredLines = 0;

    for (size_t idx = startIdx; idx < files.size(); ++idx) {
        const String fullPath = String(StoragePaths::HISTORY_DIR) + "/" + files[idx];
        File file = SD.open(fullPath, FILE_READ);
        if (!file) {
            continue;
        }

        while (file.available()) {
            String line = file.readStringUntil('\n');
            line.trim();
            if (line.isEmpty()) {
                continue;
            }

            JsonDocument lineDoc;
            if (deserializeJson(lineDoc, line) != DeserializationError::Ok) {
                continue;
            }

            const char* topicCstr = lineDoc["t"] | "";
            if (topicCstr[0] == '\0') {
                continue;
            }

            const uint32_t ts = lineDoc["ts"] | 0U;
            String payloadStr;
            JsonVariantConst payloadField = lineDoc["p"];
            if (payloadField.is<const char*>()) {
                payloadStr = payloadField.as<const char*>();
            } else if (!payloadField.isNull()) {
                serializeJson(payloadField, payloadStr);
            }

            onRecord(String(topicCstr), payloadStr, ts);
            ++restoredLines;
        }

        file.close();
    }

    return restoredLines;
}

bool StorageManager::appendHistoryRecord(const String& topic, const String& payload, uint32_t epochSec) {
    if (!sdMounted_ || topic.isEmpty()) {
        return false;
    }

    ensureDir(SD, StoragePaths::HISTORY_DIR);

    String filePath = String(StoragePaths::HISTORY_DIR) + "/";
    if (epochSec >= MIN_VALID_EPOCH_SEC) {
        filePath += formatDailyFilename(epochSec);
    } else {
        filePath += UNSYNCED_HISTORY_FILENAME;
    }

    JsonDocument doc;
    doc["ts"] = epochSec;
    doc["t"] = topic;
    doc["p"] = payload;

    String line;
    serializeJson(doc, line);
    line += '\n';

    File file = SD.open(filePath, FILE_APPEND);
    if (!file) {
        return false;
    }

    const size_t expectedBytes = line.length();
    const size_t writtenBytes = file.write(reinterpret_cast<const uint8_t*>(line.c_str()), expectedBytes);
    file.flush();
    file.close();

    if (writtenBytes != expectedBytes) {
        return false;
    }

    ++recordsWritten_;
    return true;
}

std::vector<String> StorageManager::listHistoryFiles() const {
    std::vector<String> files;
    if (!sdMounted_) {
        return files;
    }

    File dir = SD.open(StoragePaths::HISTORY_DIR);
    if (!dir || !dir.isDirectory()) {
        if (dir) {
            dir.close();
        }
        return files;
    }

    File entry = dir.openNextFile();
    while (entry) {
        if (!entry.isDirectory()) {
            const String baseName = extractBasename(entry.name());
            if (baseName.endsWith(".jsonl")) {
                files.push_back(baseName);
            }
        }
        entry.close();
        entry = dir.openNextFile();
    }
    dir.close();

    std::sort(files.begin(), files.end());
    return files;
}

std::vector<HistoryPoint> StorageManager::queryHistory(
    const String& topic,
    const String& jsonPath,
    uint32_t hours,
    size_t maxPoints) const {
    std::vector<HistoryPoint> points;
    if (!sdMounted_ || topic.isEmpty()) {
        return points;
    }

    const std::vector<String> allFiles = listHistoryFiles();
    if (allFiles.empty()) {
        return points;
    }

    std::vector<String> datedFiles;
    bool hasUnsyncedFile = false;
    datedFiles.reserve(allFiles.size());
    for (const String& name : allFiles) {
        if (name.equals(UNSYNCED_HISTORY_FILENAME)) {
            hasUnsyncedFile = true;
        } else if (isDailyHistoryFilename(name)) {
            datedFiles.push_back(name);
        }
    }

    const time_t nowRaw = time(nullptr);
    const uint32_t nowEpoch =
        (nowRaw >= static_cast<time_t>(MIN_VALID_EPOCH_SEC)) ? static_cast<uint32_t>(nowRaw) : 0U;

    uint32_t minEpoch = 0;
    std::vector<String> selectedFiles;

    if (hours == 0) {
        selectedFiles = datedFiles;
        if (hasUnsyncedFile) {
            selectedFiles.push_back(UNSYNCED_HISTORY_FILENAME);
        }
        if (selectedFiles.size() > MAX_HISTORY_FILES_UNBOUNDED) {
            selectedFiles.erase(
                selectedFiles.begin(),
                selectedFiles.end() - static_cast<std::ptrdiff_t>(MAX_HISTORY_FILES_UNBOUNDED));
        }
    } else if (nowEpoch >= MIN_VALID_EPOCH_SEC) {
        const uint64_t windowSec = static_cast<uint64_t>(hours) * 3600ULL;
        minEpoch = (nowEpoch > windowSec) ? static_cast<uint32_t>(nowEpoch - windowSec) : MIN_VALID_EPOCH_SEC;

        const String startFilename = formatDailyFilename(minEpoch);
        const String endFilename = formatDailyFilename(nowEpoch + 86400UL);

        for (const String& name : datedFiles) {
            if (name >= startFilename && name <= endFilename) {
                selectedFiles.push_back(name);
            }
        }
        if (selectedFiles.empty() && hasUnsyncedFile) {
            selectedFiles.push_back(UNSYNCED_HISTORY_FILENAME);
        }
    } else {
        const size_t daysToRead = std::min<size_t>(
            MAX_HISTORY_FILES_UNBOUNDED,
            static_cast<size_t>((hours + 23U) / 24U) + 1U);
        if (datedFiles.size() > daysToRead) {
            selectedFiles.assign(
                datedFiles.end() - static_cast<std::ptrdiff_t>(daysToRead),
                datedFiles.end());
        } else {
            selectedFiles = datedFiles;
        }
        if (hasUnsyncedFile) {
            selectedFiles.push_back(UNSYNCED_HISTORY_FILENAME);
        }
    }

    const bool canPrefilterTopic = !topicNeedsJsonEscape(topic);
    const size_t initialReserve = (maxPoints > 0 && maxPoints < 512) ? maxPoints : 256;
    points.reserve(initialReserve);

    for (const String& filename : selectedFiles) {
        const String fullPath = String(StoragePaths::HISTORY_DIR) + "/" + filename;
        File file = SD.open(fullPath, FILE_READ);
        if (!file || file.isDirectory()) {
            if (file) {
                file.close();
            }
            continue;
        }

        while (file.available()) {
            String line = file.readStringUntil('\n');
            line.trim();
            if (line.isEmpty()) {
                continue;
            }
            if (canPrefilterTopic && line.indexOf(topic) < 0) {
                continue;
            }

            JsonDocument lineDoc;
            if (deserializeJson(lineDoc, line) != DeserializationError::Ok) {
                continue;
            }

            const char* recordTopic = lineDoc["t"] | "";
            if (!topic.equals(recordTopic)) {
                continue;
            }

            const uint32_t ts = lineDoc["ts"] | 0U;
            if (minEpoch > 0 && ts >= MIN_VALID_EPOCH_SEC && ts < minEpoch) {
                continue;
            }

            float value = 0.0f;
            bool extracted = false;
            JsonVariantConst payloadField = lineDoc["p"];
            if (payloadField.is<const char*>()) {
                const String payloadStr(payloadField.as<const char*>());
                extracted = extractNumericFromPayload(payloadStr, jsonPath, value);
            } else if (!payloadField.isNull()) {
                extracted = extractNumericByPath(payloadField, jsonPath, value);
            }

            if (!extracted) {
                continue;
            }

            HistoryPoint pt;
            pt.timestamp = ts;
            pt.value = value;
            points.push_back(pt);

            if (points.size() >= MAX_RAW_HISTORY_POINTS) {
                downsamplePoints(points, MAX_RAW_HISTORY_POINTS / 2);
            }
        }

        file.close();
    }

    if (hours > 0 && nowEpoch < MIN_VALID_EPOCH_SEC && !points.empty()) {
        uint32_t maxSyncedTs = 0;
        for (const HistoryPoint& pt : points) {
            if (pt.timestamp >= MIN_VALID_EPOCH_SEC && pt.timestamp > maxSyncedTs) {
                maxSyncedTs = pt.timestamp;
            }
        }
        if (maxSyncedTs >= MIN_VALID_EPOCH_SEC) {
            const uint64_t windowSec = static_cast<uint64_t>(hours) * 3600ULL;
            const uint32_t cutoff =
                (maxSyncedTs > windowSec) ? static_cast<uint32_t>(maxSyncedTs - windowSec) : MIN_VALID_EPOCH_SEC;
            points.erase(
                std::remove_if(
                    points.begin(),
                    points.end(),
                    [cutoff](const HistoryPoint& pt) {
                        return pt.timestamp >= MIN_VALID_EPOCH_SEC && pt.timestamp < cutoff;
                    }),
                points.end());
        }
    }

    if (maxPoints > 0 && points.size() > maxPoints) {
        downsamplePoints(points, maxPoints);
    }

    return points;
}

String StorageManager::exportHistoryCsv(const String& topic, const String& jsonPath, uint32_t hours) const {
    const std::vector<HistoryPoint> points = queryHistory(topic, jsonPath, hours, MAX_CSV_EXPORT_POINTS);

    String csv;
    csv.reserve(64 + points.size() * 64);
    csv += "timestamp,iso_utc,topic,field,value\n";

    const String escapedTopic = escapeCsvField(topic);
    const String escapedField = escapeCsvField(jsonPath);

    for (const HistoryPoint& pt : points) {
        csv += String(pt.timestamp);
        csv += ',';
        if (pt.timestamp >= MIN_VALID_EPOCH_SEC) {
            csv += formatIsoUtc(pt.timestamp);
        }
        csv += ',';
        csv += escapedTopic;
        csv += ',';
        csv += escapedField;
        csv += ',';
        csv += formatCsvFloat(pt.value);
        csv += '\n';
    }

    return csv;
}

bool StorageManager::ensureDir(fs::FS& fs, const char* dirPath) {
    if (dirPath == nullptr || dirPath[0] == '\0') {
        return false;
    }
    if (fs.exists(dirPath)) {
        return true;
    }

    String path(dirPath);
    while (path.length() > 1 && path.endsWith("/")) {
        path.remove(path.length() - 1);
    }
    if (path.isEmpty() || path == "/") {
        return true;
    }

    int slashIndex = 1;
    while (slashIndex < static_cast<int>(path.length())) {
        const int nextSlash = path.indexOf('/', slashIndex);
        const String partial = (nextSlash < 0) ? path : path.substring(0, nextSlash);
        if (!partial.isEmpty() && !fs.exists(partial)) {
            if (!fs.mkdir(partial)) {
                return false;
            }
        }
        if (nextSlash < 0) {
            break;
        }
        slashIndex = nextSlash + 1;
    }

    return true;
}

bool StorageManager::ensureParentDir(fs::FS& fs, const char* filePath) {
    if (filePath == nullptr) {
        return false;
    }
    String path(filePath);
    const int lastSlash = path.lastIndexOf('/');
    if (lastSlash <= 0) {
        return true;
    }
    const String parentDir = path.substring(0, lastSlash);
    return ensureDir(fs, parentDir.c_str());
}

bool StorageManager::readTextFile(fs::FS& fs, const char* path, String& outContent) {
    File file = fs.open(path, FILE_READ);
    if (!file || file.isDirectory()) {
        if (file) {
            file.close();
        }
        return false;
    }

    outContent = "";
    const size_t fileSize = file.size();
    if (fileSize > 0) {
        outContent.reserve(fileSize + 1);
    }

    char buffer[257];
    while (file.available()) {
        const size_t bytesRead = file.readBytes(buffer, sizeof(buffer) - 1);
        if (bytesRead == 0) {
            break;
        }
        buffer[bytesRead] = '\0';
        outContent += buffer;
    }

    file.close();
    return true;
}

bool StorageManager::writeTextFile(fs::FS& fs, const char* path, const String& content) {
    if (!ensureParentDir(fs, path)) {
        return false;
    }

    File file = fs.open(path, FILE_WRITE);
    if (!file) {
        return false;
    }

    const size_t expectedBytes = content.length();
    const size_t writtenBytes =
        (expectedBytes > 0) ? file.write(reinterpret_cast<const uint8_t*>(content.c_str()), expectedBytes) : 0;
    file.flush();
    file.close();

    return writtenBytes == expectedBytes;
}

String StorageManager::formatDailyFilename(uint32_t epochSec) {
    const time_t rawTime = static_cast<time_t>(epochSec);
    struct tm utcTm {};
    gmtime_r(&rawTime, &utcTm);

    char buf[24];
    std::snprintf(
        buf,
        sizeof(buf),
        "%04d-%02d-%02d.jsonl",
        utcTm.tm_year + 1900,
        utcTm.tm_mon + 1,
        utcTm.tm_mday);
    return String(buf);
}

String StorageManager::formatIsoUtc(uint32_t epochSec) {
    const time_t rawTime = static_cast<time_t>(epochSec);
    struct tm utcTm {};
    gmtime_r(&rawTime, &utcTm);

    char buf[24];
    std::snprintf(
        buf,
        sizeof(buf),
        "%04d-%02d-%02dT%02d:%02d:%02dZ",
        utcTm.tm_year + 1900,
        utcTm.tm_mon + 1,
        utcTm.tm_mday,
        utcTm.tm_hour,
        utcTm.tm_min,
        utcTm.tm_sec);
    return String(buf);
}

bool StorageManager::isDailyHistoryFilename(const String& filename) {
    if (filename.length() != 16U || !filename.endsWith(".jsonl")) {
        return false;
    }
    if (filename[4] != '-' || filename[7] != '-') {
        return false;
    }
    constexpr int digitIndices[] = {0, 1, 2, 3, 5, 6, 8, 9};
    for (int idx : digitIndices) {
        if (!std::isdigit(static_cast<unsigned char>(filename[idx]))) {
            return false;
        }
    }
    return true;
}

String StorageManager::extractBasename(const char* rawPath) {
    if (rawPath == nullptr) {
        return String();
    }
    String path(rawPath);
    const int lastSlash = path.lastIndexOf('/');
    if (lastSlash >= 0) {
        return path.substring(lastSlash + 1);
    }
    return path;
}

bool StorageManager::extractNumericFromPayload(
    const String& payload,
    const String& jsonPath,
    float& outValue) {
    if (jsonPath.isEmpty()) {
        if (parseStrictFloat(payload.c_str(), outValue)) {
            return true;
        }
        JsonDocument payloadDoc;
        if (deserializeJson(payloadDoc, payload) == DeserializationError::Ok) {
            return extractNumericLeaf(payloadDoc.as<JsonVariantConst>(), outValue);
        }
        return false;
    }

    JsonDocument payloadDoc;
    if (deserializeJson(payloadDoc, payload) != DeserializationError::Ok) {
        return false;
    }
    return extractNumericByPath(payloadDoc.as<JsonVariantConst>(), jsonPath, outValue);
}

void StorageManager::downsamplePoints(std::vector<HistoryPoint>& points, size_t maxPoints) {
    if (maxPoints == 0 || points.size() <= maxPoints) {
        return;
    }
    if (maxPoints == 1) {
        const HistoryPoint latest = points.back();
        points.clear();
        points.push_back(latest);
        return;
    }

    std::vector<HistoryPoint> sampled;
    sampled.reserve(maxPoints);
    const size_t lastIdx = points.size() - 1;

    for (size_t i = 0; i < maxPoints; ++i) {
        const size_t srcIdx =
            static_cast<size_t>((static_cast<uint64_t>(i) * static_cast<uint64_t>(lastIdx)) /
                                static_cast<uint64_t>(maxPoints - 1));
        sampled.push_back(points[srcIdx]);
    }

    points = std::move(sampled);
}

String StorageManager::escapeCsvField(const String& value) {
    bool needsQuotes = false;
    for (size_t i = 0; i < value.length(); ++i) {
        const char ch = value[i];
        if (ch == ',' || ch == '"' || ch == '\n' || ch == '\r') {
            needsQuotes = true;
            break;
        }
    }
    if (!needsQuotes) {
        return value;
    }

    String escaped;
    escaped.reserve(value.length() + 4);
    escaped += '"';
    for (size_t i = 0; i < value.length(); ++i) {
        const char ch = value[i];
        if (ch == '"') {
            escaped += "\"\"";
        } else {
            escaped += ch;
        }
    }
    escaped += '"';
    return escaped;
}

String StorageManager::formatCsvFloat(float value) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.4f", static_cast<double>(value));
    String formatted(buf);
    if (formatted.indexOf('.') >= 0) {
        while (formatted.endsWith("0")) {
            formatted.remove(formatted.length() - 1);
        }
        if (formatted.endsWith(".")) {
            formatted.remove(formatted.length() - 1);
        }
    }
    if (formatted == "-0") {
        return String("0");
    }
    return formatted;
}
