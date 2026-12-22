#pragma once

#include <Arduino.h>
#include <cstdint>

#include "../models/HubModels.h"
#include "StorageManager.h"

class ConfigStore {
public:
    explicit ConfigStore(StorageManager& storage);

    bool load();
    bool save();

    const HubLayoutConfig& getLayout() const;
    bool updateFromJson(const String& jsonBody, String& outError);
    String toJson() const;

    bool setBrightness(uint8_t brightnessPct);
    uint8_t getTotalScreenPages() const;
    std::vector<WidgetConfig> getWidgetsForScreenPage(uint8_t screenPage) const;

private:
    bool parseFromJson(const String& jsonBody, HubLayoutConfig& outLayout, String& outError) const;
    void populateDefaultLayout();
    static String sanitizeColorHex(const String& rawColor);

    StorageManager& storage_;
    HubLayoutConfig layout_;
};
