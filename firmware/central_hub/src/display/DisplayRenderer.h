#pragma once

#include <Arduino.h>
#include <cstdint>
#include <vector>

#include "DisplayDriver.h"
#include "../models/HubModels.h"

struct ScreenCardData {
    WidgetConfig config;
    ExtractedValue value;
    bool isStale = false;
    uint32_t ageSeconds = 0;
};

class DisplayRenderer {
public:
    explicit DisplayRenderer(DisplayDriver& driver);

    void renderBootScreen(const String& subtitle);
    void renderDashboard(
        const DisplaySettings& settings,
        const HubRuntimeStatus& status,
        const String& formattedTime,
        const std::vector<ScreenCardData>& pageCards);

    static uint16_t parseHexColor565(const String& hexColor, uint16_t fallback);

private:
    void drawTopBar(
        Arduino_GFX& gfx,
        const DisplaySettings& settings,
        const HubRuntimeStatus& status,
        const String& formattedTime);

    void drawCard(
        Arduino_GFX& gfx,
        int16_t x,
        int16_t y,
        int16_t w,
        int16_t h,
        const ScreenCardData& card);

    void drawEmptyState(
        Arduino_GFX& gfx,
        const HubRuntimeStatus& status);

    static String sanitizeAscii(const String& input);
    static String truncateForWidth(const String& text, int16_t maxWidthPx, uint8_t textSize);
    static String formatNumericValue(float value, uint8_t decimals);
    static String formatAgeShort(uint32_t ageSeconds);
    static int16_t measureTextWidth(const String& text, uint8_t textSize);
    static void drawCenteredText(
        Arduino_GFX& gfx,
        const String& text,
        int16_t centerX,
        int16_t y,
        uint8_t textSize,
        uint16_t color);

    DisplayDriver& driver_;
};
