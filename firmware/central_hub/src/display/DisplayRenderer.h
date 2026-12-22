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
    uint32_t lastSeenEpoch = 0;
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
    struct ThemePalette {
        uint16_t bgPrimary;
        uint16_t topbarBg;
        uint16_t topbarDivider;
        uint16_t cardBg;
        uint16_t cardBorder;
        uint16_t cardAlertBg;
        uint16_t subcardBg;
        uint16_t textPrimary;
        uint16_t textSecondary;
        uint16_t textMuted;
        uint16_t textOnWarn;
        uint16_t accentDefault;
        uint16_t statusOk;
        uint16_t statusWarn;
        uint16_t statusDanger;
        uint16_t badgeSdOkBg;
        uint16_t badgeSdOffBg;
        uint16_t badgePageBg;
    };

    void ensurePaletteReady(const String& themeName, float gammaValue);
    void rebuildGammaLut(float gammaValue);
    void rebuildPalette(const String& themeName);
    uint16_t rgbTo565Gamma(uint8_t r, uint8_t g, uint8_t b) const;
    uint16_t hexTo565Gamma(uint32_t rgb24) const;
    uint16_t parseHexColor565Gamma(const String& hexColor, uint16_t fallback) const;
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
    static String formatLastPubDateTime(uint32_t epochSec, uint32_t ageSeconds, bool includePrefix);
    static int16_t measureTextWidth(const String& text, uint8_t textSize);
    static void drawCenteredText(
        Arduino_GFX& gfx,
        const String& text,
        int16_t centerX,
        int16_t y,
        uint8_t textSize,
        uint16_t color);

    DisplayDriver& driver_;
    uint8_t gammaLut_[256]{};
    float cachedGamma_ = 0.0f;
    String cachedTheme_;
    ThemePalette palette_{};
};
