#include "ConfigStore.h"

#include <ArduinoJson.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <utility>

#include "../../config.h"

namespace {
constexpr const char* DEFAULT_SENSOR_TOPIC = "sensors/humidity/esp8266-umidade-01/telemetry";
constexpr const char* DEFAULT_COLOR_HEX = "#38bdf8";
constexpr uint8_t MIN_GRID_COLS = 1;
constexpr uint8_t MAX_GRID_COLS = 3;
constexpr uint8_t MIN_GRID_ROWS = 1;
constexpr uint8_t MAX_GRID_ROWS = 2;
constexpr uint8_t MIN_BRIGHTNESS_PCT = 5;
constexpr uint8_t MAX_BRIGHTNESS_PCT = 100;
constexpr uint16_t MAX_PAGE_ROTATE_SECONDS = 3600;
constexpr uint8_t MAX_DECIMALS = 4;
constexpr uint8_t MAX_SCREEN_PAGE_INDEX = 15;
}  // namespace

ConfigStore::ConfigStore(StorageManager& storage) : storage_(storage) {}

bool ConfigStore::load() {
    String content;
    if (storage_.readConfigFile(StoragePaths::LAYOUT_FILE, content)) {
        HubLayoutConfig parsed;
        String parseError;
        if (parseFromJson(content, parsed, parseError)) {
            layout_ = std::move(parsed);
            return true;
        }
    }

    populateDefaultLayout();
    return save();
}

bool ConfigStore::save() {
    const String json = toJson();
    return storage_.writeConfigFile(StoragePaths::LAYOUT_FILE, json);
}

const HubLayoutConfig& ConfigStore::getLayout() const {
    return layout_;
}

bool ConfigStore::updateFromJson(const String& jsonBody, String& outError) {
    HubLayoutConfig parsed;
    if (!parseFromJson(jsonBody, parsed, outError)) {
        return false;
    }

    layout_ = std::move(parsed);
    if (!save()) {
        outError = "Falha ao salvar configuracao no armazenamento";
        return false;
    }

    outError = "";
    return true;
}

String ConfigStore::toJson() const {
    JsonDocument doc;

    JsonObject displayObj = doc["display"].to<JsonObject>();
    displayObj["gridCols"] = layout_.display.gridCols;
    displayObj["gridRows"] = layout_.display.gridRows;
    displayObj["pageRotateSeconds"] = layout_.display.pageRotateSeconds;
    displayObj["brightnessPct"] = layout_.display.brightnessPct;
    displayObj["rotation"] = layout_.display.rotation;
    displayObj["title"] = layout_.display.title;
    displayObj["theme"] = layout_.display.theme;
    displayObj["gamma"] = layout_.display.gamma;
    displayObj["invertColors"] = layout_.display.invertColors;

    JsonArray widgetsArr = doc["widgets"].to<JsonArray>();
    for (const WidgetConfig& widget : layout_.widgets) {
        JsonObject item = widgetsArr.add<JsonObject>();
        item["id"] = widget.id;
        item["title"] = widget.title;
        item["topic"] = widget.topic;
        item["jsonPath"] = widget.jsonPath;
        item["unit"] = widget.unit;
        item["colorHex"] = widget.colorHex;
        item["decimals"] = widget.decimals;
        item["page"] = widget.page;
        item["order"] = widget.order;
        item["showOnScreen"] = widget.showOnScreen;
        item["showOnWeb"] = widget.showOnWeb;
        item["hasMinAlert"] = widget.hasMinAlert;
        item["minAlert"] = widget.minAlert;
        item["hasMaxAlert"] = widget.hasMaxAlert;
        item["maxAlert"] = widget.maxAlert;
    }

    String output;
    serializeJson(doc, output);
    return output;
}

bool ConfigStore::setBrightness(uint8_t brightnessPct) {
    const uint8_t clamped = std::clamp<uint8_t>(brightnessPct, MIN_BRIGHTNESS_PCT, MAX_BRIGHTNESS_PCT);
    layout_.display.brightnessPct = clamped;
    return save();
}

uint8_t ConfigStore::getTotalScreenPages() const {
    const size_t slotsPerPage = std::max<size_t>(
        1U,
        static_cast<size_t>(layout_.display.gridCols) *
            static_cast<size_t>(layout_.display.gridRows));

    // Agrupa widgets visiveis na tela por pagina explicita (0..15) e fatia automaticamente
    // caso um grupo tenha mais widgets do que slotsPerPage (ex.: 4 widgets em grade 1x2 = 2 paginas).
    std::vector<uint8_t> explicitPages;
    for (const WidgetConfig& widget : layout_.widgets) {
        if (!widget.showOnScreen) {
            continue;
        }
        if (std::find(explicitPages.begin(), explicitPages.end(), widget.page) == explicitPages.end()) {
            explicitPages.push_back(widget.page);
        }
    }

    if (explicitPages.empty()) {
        return 1;
    }

    std::sort(explicitPages.begin(), explicitPages.end());

    size_t totalPages = 0;
    for (uint8_t explicitPage : explicitPages) {
        size_t countInPage = 0;
        for (const WidgetConfig& widget : layout_.widgets) {
            if (widget.showOnScreen && widget.page == explicitPage) {
                ++countInPage;
            }
        }
        totalPages += (countInPage + slotsPerPage - 1U) / slotsPerPage;
    }

    if (totalPages == 0) {
        return 1;
    }
    return (totalPages > 255U) ? 255 : static_cast<uint8_t>(totalPages);
}

std::vector<WidgetConfig> ConfigStore::getWidgetsForScreenPage(uint8_t screenPage) const {
    std::vector<WidgetConfig> result;
    const size_t slotsPerPage = std::max<size_t>(
        1U,
        static_cast<size_t>(layout_.display.gridCols) *
            static_cast<size_t>(layout_.display.gridRows));

    std::vector<uint8_t> explicitPages;
    for (const WidgetConfig& widget : layout_.widgets) {
        if (!widget.showOnScreen) {
            continue;
        }
        if (std::find(explicitPages.begin(), explicitPages.end(), widget.page) == explicitPages.end()) {
            explicitPages.push_back(widget.page);
        }
    }

    if (explicitPages.empty()) {
        return result;
    }

    std::sort(explicitPages.begin(), explicitPages.end());

    size_t pageCursor = 0;
    for (uint8_t explicitPage : explicitPages) {
        std::vector<const WidgetConfig*> group;
        for (const WidgetConfig& widget : layout_.widgets) {
            if (widget.showOnScreen && widget.page == explicitPage) {
                group.push_back(&widget);
            }
        }

        const size_t chunks = (group.size() + slotsPerPage - 1U) / slotsPerPage;
        if (screenPage < pageCursor + chunks) {
            const size_t chunkIdx = screenPage - pageCursor;
            const size_t start = chunkIdx * slotsPerPage;
            const size_t end = std::min<size_t>(start + slotsPerPage, group.size());
            result.reserve(end - start);
            for (size_t i = start; i < end; ++i) {
                result.push_back(*group[i]);
            }
            return result;
        }
        pageCursor += chunks;
    }

    return result;
}

bool ConfigStore::parseFromJson(
    const String& jsonBody,
    HubLayoutConfig& outLayout,
    String& outError) const {
    JsonDocument doc;
    const DeserializationError err = deserializeJson(doc, jsonBody);
    if (err != DeserializationError::Ok) {
        outError = String("JSON invalido: ") + err.c_str();
        return false;
    }

    if (!doc.is<JsonObjectConst>()) {
        outError = "Raiz do JSON deve ser um objeto";
        return false;
    }

    const bool hasDisplay = !doc["display"].isNull();
    const bool hasWidgets = !doc["widgets"].isNull();
    if (!hasDisplay && !hasWidgets) {
        outError = "JSON deve conter 'display' ou 'widgets'";
        return false;
    }

    HubLayoutConfig candidate = layout_;

    if (hasDisplay) {
        if (!doc["display"].is<JsonObjectConst>()) {
            outError = "Campo 'display' deve ser um objeto";
            return false;
        }
        JsonObjectConst displayObj = doc["display"].as<JsonObjectConst>();

        if (displayObj["gridCols"].is<int>()) {
            const int cols = displayObj["gridCols"].as<int>();
            candidate.display.gridCols =
                static_cast<uint8_t>(std::clamp<int>(cols, MIN_GRID_COLS, MAX_GRID_COLS));
        }

        if (displayObj["gridRows"].is<int>()) {
            const int rows = displayObj["gridRows"].as<int>();
            candidate.display.gridRows =
                static_cast<uint8_t>(std::clamp<int>(rows, MIN_GRID_ROWS, MAX_GRID_ROWS));
        }

        if (displayObj["pageRotateSeconds"].is<int>()) {
            const int rotateSec = displayObj["pageRotateSeconds"].as<int>();
            candidate.display.pageRotateSeconds =
                static_cast<uint16_t>(std::clamp<int>(rotateSec, 0, MAX_PAGE_ROTATE_SECONDS));
        }

        if (displayObj["brightnessPct"].is<int>()) {
            const int brightness = displayObj["brightnessPct"].as<int>();
            candidate.display.brightnessPct =
                static_cast<uint8_t>(std::clamp<int>(brightness, MIN_BRIGHTNESS_PCT, MAX_BRIGHTNESS_PCT));
        }

        if (displayObj["rotation"].is<int>()) {
            const int rotation = displayObj["rotation"].as<int>();
            candidate.display.rotation = (rotation == 2) ? 2 : 0;
        }

        if (displayObj["title"].is<const char*>()) {
            String title(displayObj["title"].as<const char*>());
            title.trim();
            if (!title.isEmpty()) {
                if (title.length() > 48U) {
                    title = title.substring(0, 48);
                }
                candidate.display.title = title;
            }
        }

        if (displayObj["theme"].is<const char*>()) {
            String theme(displayObj["theme"].as<const char*>());
            theme.trim();
            if (theme == "dark_hc" || theme == "slate" || theme == "light_hc") {
                candidate.display.theme = theme;
            }
        }

        if (displayObj["gamma"].is<float>() || displayObj["gamma"].is<double>() ||
            displayObj["gamma"].is<int>()) {
            const float gammaVal = displayObj["gamma"].as<float>();
            if (std::isfinite(gammaVal)) {
                candidate.display.gamma = std::clamp<float>(gammaVal, 1.0f, 2.6f);
            }
        }

        if (displayObj["invertColors"].is<bool>()) {
            candidate.display.invertColors = displayObj["invertColors"].as<bool>();
        }
    }

    if (hasWidgets) {
        if (!doc["widgets"].is<JsonArrayConst>()) {
            outError = "Campo 'widgets' deve ser um array";
            return false;
        }
        JsonArrayConst widgetsArr = doc["widgets"].as<JsonArrayConst>();

        candidate.widgets.clear();
        const size_t expectedCount = std::min<size_t>(widgetsArr.size(), HubLimits::MAX_WIDGETS);
        candidate.widgets.reserve(expectedCount);

        size_t index = 0;
        for (JsonVariantConst itemVar : widgetsArr) {
            if (candidate.widgets.size() >= HubLimits::MAX_WIDGETS) {
                break;
            }
            if (!itemVar.is<JsonObjectConst>()) {
                ++index;
                continue;
            }

            JsonObjectConst wObj = itemVar.as<JsonObjectConst>();
            WidgetConfig widget;

            widget.id = String(wObj["id"] | "");
            widget.id.trim();
            if (widget.id.isEmpty()) {
                widget.id = "widget_" + String(index + 1);
            }

            widget.title = String(wObj["title"] | "");
            widget.title.trim();
            if (widget.title.isEmpty()) {
                widget.title = widget.id;
            }

            widget.topic = String(wObj["topic"] | "");
            widget.topic.trim();

            widget.jsonPath = String(wObj["jsonPath"] | "");
            widget.jsonPath.trim();

            widget.unit = String(wObj["unit"] | "");
            widget.unit.trim();

            widget.colorHex = sanitizeColorHex(String(wObj["colorHex"] | DEFAULT_COLOR_HEX));

            if (wObj["decimals"].is<int>()) {
                widget.decimals =
                    static_cast<uint8_t>(std::clamp<int>(wObj["decimals"].as<int>(), 0, MAX_DECIMALS));
            }

            if (wObj["page"].is<int>()) {
                widget.page =
                    static_cast<uint8_t>(std::clamp<int>(wObj["page"].as<int>(), 0, MAX_SCREEN_PAGE_INDEX));
            }

            if (wObj["order"].is<int>()) {
                widget.order = static_cast<uint8_t>(std::clamp<int>(wObj["order"].as<int>(), 0, 255));
            } else {
                widget.order = static_cast<uint8_t>(std::min<size_t>(index, 255));
            }

            widget.showOnScreen = wObj["showOnScreen"] | true;
            widget.showOnWeb = wObj["showOnWeb"] | true;

            widget.hasMinAlert = wObj["hasMinAlert"] | false;
            if (wObj["minAlert"].is<float>() || wObj["minAlert"].is<double>() || wObj["minAlert"].is<int>()) {
                const float val = wObj["minAlert"].as<float>();
                widget.minAlert = std::isfinite(val) ? val : 0.0f;
            }

            widget.hasMaxAlert = wObj["hasMaxAlert"] | false;
            if (wObj["maxAlert"].is<float>() || wObj["maxAlert"].is<double>() || wObj["maxAlert"].is<int>()) {
                const float val = wObj["maxAlert"].as<float>();
                widget.maxAlert = std::isfinite(val) ? val : 0.0f;
            }

            candidate.widgets.push_back(std::move(widget));
            ++index;
        }

        std::stable_sort(
            candidate.widgets.begin(),
            candidate.widgets.end(),
            [](const WidgetConfig& a, const WidgetConfig& b) { return a.order < b.order; });
    }

    outLayout = std::move(candidate);
    outError = "";
    return true;
}

void ConfigStore::populateDefaultLayout() {
    layout_ = HubLayoutConfig{};
    layout_.widgets.reserve(4);

    WidgetConfig temp;
    temp.id = "temp";
    temp.title = "Temperatura";
    temp.topic = DEFAULT_SENSOR_TOPIC;
    temp.jsonPath = "temperature_c";
    temp.unit = "C";
    temp.colorHex = "#fb923c";
    temp.decimals = 1;
    temp.page = 0;
    temp.order = 0;
    temp.showOnScreen = true;
    temp.showOnWeb = true;
    layout_.widgets.push_back(std::move(temp));

    WidgetConfig hum;
    hum.id = "hum";
    hum.title = "Umidade";
    hum.topic = DEFAULT_SENSOR_TOPIC;
    hum.jsonPath = "humidity_pct";
    hum.unit = "%";
    hum.colorHex = "#38bdf8";
    hum.decimals = 1;
    hum.page = 0;
    hum.order = 1;
    hum.showOnScreen = true;
    hum.showOnWeb = true;
    layout_.widgets.push_back(std::move(hum));

    WidgetConfig batV;
    batV.id = "bat_v";
    batV.title = "Bateria";
    batV.topic = DEFAULT_SENSOR_TOPIC;
    batV.jsonPath = "battery.voltage_v";
    batV.unit = "V";
    batV.colorHex = "#22c55e";
    batV.decimals = 2;
    batV.page = 0;
    batV.order = 2;
    batV.showOnScreen = true;
    batV.showOnWeb = true;
    batV.hasMinAlert = true;
    batV.minAlert = 3.45f;
    layout_.widgets.push_back(std::move(batV));

    WidgetConfig batPct;
    batPct.id = "bat_pct";
    batPct.title = "Carga";
    batPct.topic = DEFAULT_SENSOR_TOPIC;
    batPct.jsonPath = "battery.percentage";
    batPct.unit = "%";
    batPct.colorHex = "#a78bfa";
    batPct.decimals = 0;
    batPct.page = 0;
    batPct.order = 3;
    batPct.showOnScreen = true;
    batPct.showOnWeb = true;
    batPct.hasMinAlert = true;
    batPct.minAlert = 20.0f;
    layout_.widgets.push_back(std::move(batPct));
}

String ConfigStore::sanitizeColorHex(const String& rawColor) {
    String color = rawColor;
    color.trim();
    if (color.length() != 7U || color[0] != '#') {
        return String(DEFAULT_COLOR_HEX);
    }
    for (size_t i = 1; i < 7U; ++i) {
        if (!std::isxdigit(static_cast<unsigned char>(color[i]))) {
            return String(DEFAULT_COLOR_HEX);
        }
    }
    return color;
}
