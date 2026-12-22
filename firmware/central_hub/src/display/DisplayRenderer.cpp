#include "DisplayRenderer.h"

#include <cmath>
#include <cstdio>
#include <time.h>

#include "../../config.h"

namespace {

namespace Layout {
constexpr int16_t SCREEN_W = static_cast<int16_t>(DisplayPinConfig::SCREEN_WIDTH);
constexpr int16_t SCREEN_H = static_cast<int16_t>(DisplayPinConfig::SCREEN_HEIGHT);

constexpr int16_t TOPBAR_H = 34;
constexpr int16_t PADDING = 8;
constexpr int16_t CARD_GAP = 8;
constexpr int16_t CARDS_TOP = 40;
constexpr int16_t CARDS_BOTTOM = 264;
constexpr int16_t CARDS_AREA_X = PADDING;
constexpr int16_t CARDS_AREA_W = SCREEN_W - (2 * PADDING);
constexpr int16_t CARDS_AREA_H = CARDS_BOTTOM - CARDS_TOP;

constexpr int16_t CHAR_W_BASE = 6;
constexpr int16_t CHAR_H_BASE = 8;
}  // namespace Layout

int hexNibble(char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return 10 + (c - 'a');
    }
    if (c >= 'A' && c <= 'F') {
        return 10 + (c - 'A');
    }
    return -1;
}

uint8_t clampGridCols(uint8_t cols) {
    if (cols < 1) {
        return 1;
    }
    if (cols > 3) {
        return 3;
    }
    return cols;
}

uint8_t clampGridRows(uint8_t rows) {
    if (rows < 1) {
        return 1;
    }
    if (rows > 2) {
        return 2;
    }
    return rows;
}

String buildMdnsUrl(const String& mdnsHost) {
    String host = mdnsHost;
    host.trim();
    if (host.isEmpty()) {
        host = "central.local";
    } else if (!host.endsWith(".local")) {
        host += ".local";
    }
    return "http://" + host;
}

}  // namespace

DisplayRenderer::DisplayRenderer(DisplayDriver& driver) : driver_(driver) {
    ensurePaletteReady("dark_hc", 1.8f);
}

void DisplayRenderer::ensurePaletteReady(const String& themeName, float gammaValue) {
    const float clampedGamma =
        (!std::isfinite(gammaValue)) ? 1.8f
        : (gammaValue < 1.0f ? 1.0f : (gammaValue > 2.6f ? 2.6f : gammaValue));
    const String normalizedTheme =
        (themeName == "slate" || themeName == "light_hc") ? themeName : String("dark_hc");

    const bool gammaChanged = std::fabs(clampedGamma - cachedGamma_) > 0.005f;
    const bool themeChanged = (normalizedTheme != cachedTheme_);
    if (!gammaChanged && !themeChanged) {
        return;
    }

    if (gammaChanged) {
        rebuildGammaLut(clampedGamma);
        cachedGamma_ = clampedGamma;
    }
    rebuildPalette(normalizedTheme);
    cachedTheme_ = normalizedTheme;
}

void DisplayRenderer::rebuildGammaLut(float gammaValue) {
    for (uint16_t i = 0; i < 256; ++i) {
        const float normalized = static_cast<float>(i) / 255.0f;
        const float corrected = std::pow(normalized, gammaValue);
        const int scaled = static_cast<int>(std::lround(corrected * 255.0f));
        gammaLut_[i] = static_cast<uint8_t>(scaled < 0 ? 0 : (scaled > 255 ? 255 : scaled));
    }
}

uint16_t DisplayRenderer::rgbTo565Gamma(uint8_t r, uint8_t g, uint8_t b) const {
    const uint8_t gr = gammaLut_[r];
    const uint8_t gg = gammaLut_[g];
    const uint8_t gb = gammaLut_[b];
    return static_cast<uint16_t>(
        ((static_cast<uint16_t>(gr) & 0xF8U) << 8) |
        ((static_cast<uint16_t>(gg) & 0xFCU) << 3) |
        (static_cast<uint16_t>(gb) >> 3));
}

uint16_t DisplayRenderer::hexTo565Gamma(uint32_t rgb24) const {
    const uint8_t r = static_cast<uint8_t>((rgb24 >> 16) & 0xFFU);
    const uint8_t g = static_cast<uint8_t>((rgb24 >> 8) & 0xFFU);
    const uint8_t b = static_cast<uint8_t>(rgb24 & 0xFFU);
    return rgbTo565Gamma(r, g, b);
}

void DisplayRenderer::rebuildPalette(const String& themeName) {
    if (themeName == "light_hc") {
        palette_.bgPrimary = 0xFFFF;
        palette_.topbarBg = hexTo565Gamma(0xE2E8F0);
        palette_.topbarDivider = hexTo565Gamma(0x94A3B8);
        palette_.cardBg = hexTo565Gamma(0xF8FAFC);
        palette_.cardBorder = hexTo565Gamma(0x64748B);
        palette_.cardAlertBg = hexTo565Gamma(0xFEE2E2);
        palette_.subcardBg = hexTo565Gamma(0xE2E8F0);
        palette_.textPrimary = 0x0000;
        palette_.textSecondary = hexTo565Gamma(0x1E293B);
        palette_.textMuted = hexTo565Gamma(0x475569);
        palette_.textOnWarn = 0x0000;
        palette_.accentDefault = hexTo565Gamma(0x0284C7);
        palette_.statusOk = hexTo565Gamma(0x15803D);
        palette_.statusWarn = hexTo565Gamma(0xD97706);
        palette_.statusDanger = hexTo565Gamma(0xDC2626);
        palette_.badgeSdOkBg = hexTo565Gamma(0xDCFCE7);
        palette_.badgeSdOffBg = hexTo565Gamma(0xE2E8F0);
        palette_.badgePageBg = hexTo565Gamma(0xDBEAFE);
        return;
    }

    if (themeName == "slate") {
        palette_.bgPrimary = hexTo565Gamma(0x0B1120);
        palette_.topbarBg = hexTo565Gamma(0x131D31);
        palette_.topbarDivider = hexTo565Gamma(0x2B3B54);
        palette_.cardBg = hexTo565Gamma(0x1E293B);
        palette_.cardBorder = hexTo565Gamma(0x334155);
        palette_.cardAlertBg = hexTo565Gamma(0x35141A);
        palette_.subcardBg = hexTo565Gamma(0x131D31);
        palette_.textPrimary = 0xFFFF;
        palette_.textSecondary = hexTo565Gamma(0xCBD5E1);
        palette_.textMuted = hexTo565Gamma(0x94A3B8);
        palette_.textOnWarn = 0x0000;
        palette_.accentDefault = hexTo565Gamma(0x38BDF8);
        palette_.statusOk = hexTo565Gamma(0x22C55E);
        palette_.statusWarn = hexTo565Gamma(0xF59E0B);
        palette_.statusDanger = hexTo565Gamma(0xEF4444);
        palette_.badgeSdOkBg = hexTo565Gamma(0x0F3320);
        palette_.badgeSdOffBg = hexTo565Gamma(0x243044);
        palette_.badgePageBg = hexTo565Gamma(0x1B314C);
        return;
    }

    // "dark_hc": preto puro + cores saturadas (maximo contraste em TFT 4.3")
    palette_.bgPrimary = 0x0000;
    palette_.topbarBg = hexTo565Gamma(0x0C1322);
    palette_.topbarDivider = hexTo565Gamma(0x334B6B);
    palette_.cardBg = hexTo565Gamma(0x101A2B);
    palette_.cardBorder = hexTo565Gamma(0x3B5374);
    palette_.cardAlertBg = hexTo565Gamma(0x380D12);
    palette_.subcardBg = hexTo565Gamma(0x0C1322);
    palette_.textPrimary = 0xFFFF;
    palette_.textSecondary = hexTo565Gamma(0xDCE6F2);
    palette_.textMuted = hexTo565Gamma(0x94A9C4);
    palette_.textOnWarn = 0x0000;
    palette_.accentDefault = hexTo565Gamma(0x00C8FF);
    palette_.statusOk = hexTo565Gamma(0x00E664);
    palette_.statusWarn = hexTo565Gamma(0xFF9100);
    palette_.statusDanger = hexTo565Gamma(0xFF2E2E);
    palette_.badgeSdOkBg = hexTo565Gamma(0x08361B);
    palette_.badgeSdOffBg = hexTo565Gamma(0x1F2A3A);
    palette_.badgePageBg = hexTo565Gamma(0x142C4A);
}

uint16_t DisplayRenderer::parseHexColor565Gamma(const String& hexColor, uint16_t fallback) const {
    String clean = hexColor;
    clean.trim();
    if (clean.startsWith("#")) {
        clean.remove(0, 1);
    }

    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;

    if (clean.length() == 6) {
        const int rHi = hexNibble(clean[0]);
        const int rLo = hexNibble(clean[1]);
        const int gHi = hexNibble(clean[2]);
        const int gLo = hexNibble(clean[3]);
        const int bHi = hexNibble(clean[4]);
        const int bLo = hexNibble(clean[5]);
        if (rHi < 0 || rLo < 0 || gHi < 0 || gLo < 0 || bHi < 0 || bLo < 0) {
            return fallback;
        }
        r = static_cast<uint8_t>((rHi << 4) | rLo);
        g = static_cast<uint8_t>((gHi << 4) | gLo);
        b = static_cast<uint8_t>((bHi << 4) | bLo);
    } else if (clean.length() == 3) {
        const int rN = hexNibble(clean[0]);
        const int gN = hexNibble(clean[1]);
        const int bN = hexNibble(clean[2]);
        if (rN < 0 || gN < 0 || bN < 0) {
            return fallback;
        }
        r = static_cast<uint8_t>((rN << 4) | rN);
        g = static_cast<uint8_t>((gN << 4) | gN);
        b = static_cast<uint8_t>((bN << 4) | bN);
    } else {
        return fallback;
    }

    return rgbTo565Gamma(r, g, b);
}

uint16_t DisplayRenderer::parseHexColor565(const String& hexColor, uint16_t fallback) {
    String clean = hexColor;
    clean.trim();
    if (clean.startsWith("#")) {
        clean.remove(0, 1);
    }

    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;

    if (clean.length() == 6) {
        const int rHi = hexNibble(clean[0]);
        const int rLo = hexNibble(clean[1]);
        const int gHi = hexNibble(clean[2]);
        const int gLo = hexNibble(clean[3]);
        const int bHi = hexNibble(clean[4]);
        const int bLo = hexNibble(clean[5]);
        if (rHi < 0 || rLo < 0 || gHi < 0 || gLo < 0 || bHi < 0 || bLo < 0) {
            return fallback;
        }
        r = static_cast<uint8_t>((rHi << 4) | rLo);
        g = static_cast<uint8_t>((gHi << 4) | gLo);
        b = static_cast<uint8_t>((bHi << 4) | bLo);
    } else if (clean.length() == 3) {
        const int rN = hexNibble(clean[0]);
        const int gN = hexNibble(clean[1]);
        const int bN = hexNibble(clean[2]);
        if (rN < 0 || gN < 0 || bN < 0) {
            return fallback;
        }
        r = static_cast<uint8_t>((rN << 4) | rN);
        g = static_cast<uint8_t>((gN << 4) | gN);
        b = static_cast<uint8_t>((bN << 4) | bN);
    } else {
        return fallback;
    }

    return static_cast<uint16_t>(
        ((static_cast<uint16_t>(r) & 0xF8U) << 8) |
        ((static_cast<uint16_t>(g) & 0xFCU) << 3) |
        (static_cast<uint16_t>(b) >> 3));
}

void DisplayRenderer::renderBootScreen(const String& subtitle) {
    Arduino_GFX* gfx = driver_.canvas();
    if (gfx == nullptr) {
        return;
    }

    gfx->setTextWrap(false);
    gfx->fillScreen(palette_.bgPrimary);

    // Top accent bar
    gfx->fillRect(0, 0, Layout::SCREEN_W, 4, palette_.accentDefault);

    // Centered boot panel
    constexpr int16_t panelX = 36;
    constexpr int16_t panelY = 42;
    constexpr int16_t panelW = Layout::SCREEN_W - (2 * panelX);
    constexpr int16_t panelH = 186;
    constexpr int16_t centerX = Layout::SCREEN_W / 2;

    gfx->fillRoundRect(panelX, panelY, panelW, panelH, 12, palette_.cardBg);
    gfx->drawRoundRect(panelX, panelY, panelW, panelH, 12, palette_.cardBorder);

    // Hardware & firmware pill
    String badgeText = String("JC4827W543  |  v") + HubDeviceConfig::FIRMWARE_VERSION;
    const int16_t badgeW = measureTextWidth(badgeText, 1) + 18;
    const int16_t badgeX = centerX - (badgeW / 2);
    gfx->fillRoundRect(badgeX, panelY + 18, badgeW, 18, 6, palette_.badgePageBg);
    drawCenteredText(*gfx, badgeText, centerX, panelY + 23, 1, palette_.accentDefault);

    // Main title
    drawCenteredText(*gfx, "Central Broker IoT", centerX, panelY + 56, 3, palette_.textPrimary);

    // Accent divider line
    gfx->fillRoundRect(centerX - 64, panelY + 94, 128, 3, 1, palette_.accentDefault);

    // Subtitle
    String cleanSub = sanitizeAscii(subtitle);
    cleanSub.trim();
    if (cleanSub.isEmpty()) {
        cleanSub = "Inicializando sistema...";
    }

    const int16_t maxSubW = panelW - 32;
    if (measureTextWidth(cleanSub, 2) <= maxSubW) {
        drawCenteredText(*gfx, cleanSub, centerX, panelY + 122, 2, palette_.textSecondary);
    } else {
        const String fitted = truncateForWidth(cleanSub, maxSubW, 1);
        drawCenteredText(*gfx, fitted, centerX, panelY + 126, 1, palette_.textSecondary);
    }

    // Footer status hint
    String footer = String("MQTT Broker :") + String(HubLimits::MQTT_BROKER_PORT) +
                    "   |   Painel Web :" + String(HubLimits::WEB_SERVER_PORT);
    drawCenteredText(*gfx, footer, centerX, 246, 1, palette_.textMuted);

    driver_.flush();
}

void DisplayRenderer::renderDashboard(
    const DisplaySettings& settings,
    const HubRuntimeStatus& status,
    const String& formattedTime,
    const std::vector<ScreenCardData>& pageCards) {
    Arduino_GFX* gfx = driver_.canvas();
    if (gfx == nullptr) {
        return;
    }

    ensurePaletteReady(settings.theme, settings.gamma);

    gfx->setTextWrap(false);
    gfx->fillScreen(palette_.bgPrimary);

    drawTopBar(*gfx, settings, status, formattedTime);

    if (pageCards.empty()) {
        drawEmptyState(*gfx, status);
        driver_.flush();
        return;
    }

    const uint8_t cols = clampGridCols(settings.gridCols);
    const uint8_t rows = clampGridRows(settings.gridRows);
    const size_t maxSlots = static_cast<size_t>(cols) * static_cast<size_t>(rows);

    const int16_t cardW = static_cast<int16_t>(
        (Layout::CARDS_AREA_W - (static_cast<int16_t>(cols - 1) * Layout::CARD_GAP)) / cols);
    const int16_t cardH = static_cast<int16_t>(
        (Layout::CARDS_AREA_H - (static_cast<int16_t>(rows - 1) * Layout::CARD_GAP)) / rows);

    const size_t count = (pageCards.size() < maxSlots) ? pageCards.size() : maxSlots;
    for (size_t i = 0; i < count; ++i) {
        const uint8_t col = static_cast<uint8_t>(i % cols);
        const uint8_t row = static_cast<uint8_t>(i / cols);

        const int16_t cardX = static_cast<int16_t>(
            Layout::CARDS_AREA_X + (col * (cardW + Layout::CARD_GAP)));
        const int16_t cardY = static_cast<int16_t>(
            Layout::CARDS_TOP + (row * (cardH + Layout::CARD_GAP)));

        drawCard(*gfx, cardX, cardY, cardW, cardH, pageCards[i]);
    }

    driver_.flush();
}

void DisplayRenderer::drawTopBar(
    Arduino_GFX& gfx,
    const DisplaySettings& settings,
    const HubRuntimeStatus& status,
    const String& formattedTime) {
    gfx.fillRect(0, 0, Layout::SCREEN_W, Layout::TOPBAR_H - 1, palette_.topbarBg);
    gfx.drawFastHLine(0, Layout::TOPBAR_H - 1, Layout::SCREEN_W, palette_.topbarDivider);

    // Lay out right-aligned elements first so left title/IP never overlap them.
    int16_t rightCursor = Layout::SCREEN_W - Layout::PADDING;

    // 1. Current time
    String timeText = sanitizeAscii(formattedTime);
    timeText.trim();
    if (timeText.isEmpty()) {
        timeText = "--:--";
    }
    const uint8_t timeSize = (timeText.length() <= 8) ? 2 : 1;
    const int16_t timeW = measureTextWidth(timeText, timeSize);
    const int16_t timeY = (timeSize == 2) ? 9 : 13;
    rightCursor = static_cast<int16_t>(rightCursor - timeW);
    gfx.setTextSize(timeSize);
    gfx.setTextColor(palette_.textPrimary);
    gfx.setCursor(rightCursor, timeY);
    gfx.print(timeText);
    rightCursor = static_cast<int16_t>(rightCursor - 8);

    // 2. Page pill (only when totalPages > 1)
    if (status.totalPages > 1) {
        const uint8_t currentPageOneBased =
            static_cast<uint8_t>((status.activePage % status.totalPages) + 1);
        String pageText = String(currentPageOneBased) + "/" + String(status.totalPages);
        const int16_t pillW = static_cast<int16_t>(measureTextWidth(pageText, 1) + 12);
        constexpr int16_t pillH = 18;
        constexpr int16_t pillY = 8;

        rightCursor = static_cast<int16_t>(rightCursor - pillW);
        gfx.fillRoundRect(rightCursor, pillY, pillW, pillH, 5, palette_.badgePageBg);
        gfx.drawRoundRect(rightCursor, pillY, pillW, pillH, 5, palette_.cardBorder);
        gfx.setTextSize(1);
        gfx.setTextColor(palette_.textPrimary);
        gfx.setCursor(rightCursor + 6, pillY + 5);
        gfx.print(pageText);
        rightCursor = static_cast<int16_t>(rightCursor - 6);
    }

    // 3. SD card badge
    {
        const bool sdOk = status.storage.sdMounted;
        const String sdLabel = "SD";
        const int16_t pillW = static_cast<int16_t>(measureTextWidth(sdLabel, 1) + 12);
        constexpr int16_t pillH = 18;
        constexpr int16_t pillY = 8;

        rightCursor = static_cast<int16_t>(rightCursor - pillW);
        gfx.fillRoundRect(
            rightCursor,
            pillY,
            pillW,
            pillH,
            5,
            sdOk ? palette_.badgeSdOkBg : palette_.badgeSdOffBg);
        gfx.drawRoundRect(
            rightCursor,
            pillY,
            pillW,
            pillH,
            5,
            sdOk ? palette_.statusOk : palette_.cardBorder);
        gfx.setTextSize(1);
        gfx.setTextColor(sdOk ? palette_.statusOk : palette_.textMuted);
        gfx.setCursor(rightCursor + 6, pillY + 5);
        gfx.print(sdLabel);
        rightCursor = static_cast<int16_t>(rightCursor - 8);
    }

    // Left-aligned elements: title + Wi-Fi/AP dot + IP address
    uint16_t netColor = palette_.statusDanger;
    String ipText = "Offline";
    if (status.network.wifiConnected) {
        netColor = palette_.statusOk;
        ipText = sanitizeAscii(status.network.ipAddress);
        ipText.trim();
        if (ipText.isEmpty()) {
            ipText = "Wi-Fi OK";
        }
    } else if (status.network.apModeActive) {
        netColor = palette_.statusWarn;
        String apIp = sanitizeAscii(status.network.ipAddress);
        apIp.trim();
        if (apIp.isEmpty()) {
            apIp = "192.168.4.1";
        }
        ipText = "AP: " + apIp;
    }

    String titleText = sanitizeAscii(settings.title);
    titleText.trim();
    if (titleText.isEmpty()) {
        titleText = "Central IoT";
    }

    const int16_t leftStart = Layout::PADDING;
    const int16_t leftMaxX = rightCursor;
    const int16_t totalLeftBudget = static_cast<int16_t>(leftMaxX - leftStart);
    const int16_t ipW = measureTextWidth(ipText, 1);
    constexpr int16_t dotSectionW = 22;  // 8px gap + 8px dot + 6px gap

    int16_t titleBudget = static_cast<int16_t>(totalLeftBudget - dotSectionW - ipW);
    uint8_t titleSize = 2;
    if (titleBudget < 72) {
        titleSize = 1;
    }
    if (titleBudget < 36) {
        titleBudget = 36;
    }

    const String fittedTitle = truncateForWidth(titleText, titleBudget, titleSize);
    const int16_t actualTitleW = measureTextWidth(fittedTitle, titleSize);

    gfx.setTextSize(titleSize);
    gfx.setTextColor(palette_.textPrimary);
    gfx.setCursor(leftStart, (titleSize == 2) ? 9 : 13);
    gfx.print(fittedTitle);

    const int16_t dotCenterX = static_cast<int16_t>(leftStart + actualTitleW + 12);
    if (dotCenterX + 6 < leftMaxX) {
        gfx.fillCircle(dotCenterX, 17, 4, netColor);

        const int16_t ipX = static_cast<int16_t>(dotCenterX + 9);
        const int16_t ipBudget = static_cast<int16_t>(leftMaxX - ipX);
        if (ipBudget >= 18) {
            const String fittedIp = truncateForWidth(ipText, ipBudget, 1);
            gfx.setTextSize(1);
            gfx.setTextColor(palette_.textSecondary);
            gfx.setCursor(ipX, 13);
            gfx.print(fittedIp);
        }
    }
}

void DisplayRenderer::drawCard(
    Arduino_GFX& gfx,
    int16_t x,
    int16_t y,
    int16_t w,
    int16_t h,
    const ScreenCardData& card) {
    const uint16_t userAccent = parseHexColor565Gamma(card.config.colorHex, palette_.accentDefault);

    const bool hasFiniteNumeric =
        card.value.found && card.value.isNumeric && std::isfinite(card.value.numericValue);
    const bool isMinAlert =
        hasFiniteNumeric && card.config.hasMinAlert &&
        (card.value.numericValue <= card.config.minAlert);
    const bool isMaxAlert =
        hasFiniteNumeric && card.config.hasMaxAlert &&
        (card.value.numericValue >= card.config.maxAlert);
    const bool isAlert = isMinAlert || isMaxAlert;

    const uint16_t alertColor = isMaxAlert ? palette_.statusDanger : palette_.statusWarn;
    const uint16_t surfaceColor = isAlert ? palette_.cardAlertBg : palette_.cardBg;
    const uint16_t borderColor = isAlert ? alertColor : palette_.cardBorder;
    const uint16_t accentBarColor = isAlert ? alertColor : userAccent;

    // Card surface & border
    gfx.fillRoundRect(x, y, w, h, 8, surfaceColor);
    gfx.drawRoundRect(x, y, w, h, 8, borderColor);
    if (isAlert) {
        gfx.drawRoundRect(x + 1, y + 1, w - 2, h - 2, 7, alertColor);
    }

    // 4 px colored left accent bar
    gfx.fillRoundRect(x + 2, y + 8, 4, h - 16, 2, accentBarColor);

    const int16_t innerLeft = static_cast<int16_t>(x + 12);
    const int16_t innerRight = static_cast<int16_t>(x + w - 8);
    int16_t titleRightLimit = innerRight;

    // Top-right badge: ALERTA takes precedence over stale indicator
    if (isAlert) {
        const String alertLabel = "ALERTA";
        const int16_t badgeW = static_cast<int16_t>(measureTextWidth(alertLabel, 1) + 10);
        constexpr int16_t badgeH = 14;
        const int16_t badgeX = static_cast<int16_t>(innerRight - badgeW);
        const int16_t badgeY = static_cast<int16_t>(y + 8);

        gfx.fillRoundRect(badgeX, badgeY, badgeW, badgeH, 4, alertColor);
        gfx.setTextSize(1);
        gfx.setTextColor(isMaxAlert ? 0xFFFF : palette_.textOnWarn);
        gfx.setCursor(badgeX + 5, badgeY + 3);
        gfx.print(alertLabel);

        titleRightLimit = static_cast<int16_t>(badgeX - 6);
    } else if (card.isStale) {
        const String staleText = formatAgeShort(card.ageSeconds);
        const int16_t badgeW = static_cast<int16_t>(measureTextWidth(staleText, 1) + 8);
        constexpr int16_t badgeH = 14;
        const int16_t badgeX = static_cast<int16_t>(innerRight - badgeW);
        const int16_t badgeY = static_cast<int16_t>(y + 8);

        gfx.fillRoundRect(badgeX, badgeY, badgeW, badgeH, 4, palette_.badgeSdOffBg);
        gfx.setTextSize(1);
        gfx.setTextColor(palette_.statusWarn);
        gfx.setCursor(badgeX + 4, badgeY + 3);
        gfx.print(staleText);

        titleRightLimit = static_cast<int16_t>(badgeX - 6);
    }

    // Card title
    String title = sanitizeAscii(card.config.title);
    title.trim();
    if (title.isEmpty()) {
        title = sanitizeAscii(card.config.topic);
        title.trim();
    }
    if (title.isEmpty()) {
        title = "Sensor";
    }

    const int16_t titleMaxW = static_cast<int16_t>(titleRightLimit - innerLeft);
    const uint8_t titleSize = (w >= 200 && titleMaxW >= 96) ? 2 : 1;
    const String fittedTitle = truncateForWidth(title, titleMaxW, titleSize);

    gfx.setTextSize(titleSize);
    gfx.setTextColor(palette_.textSecondary);
    gfx.setCursor(innerLeft, y + 9);
    gfx.print(fittedTitle);

    // Value area bounds (sempre reserva 18px no rodape quando ha leitura para exibir data/hora da ultima pub)
    const int16_t bodyTop = static_cast<int16_t>(y + (titleSize == 2 ? 32 : 24));
    const bool showFooterMeta = card.value.found;
    const int16_t bodyBottom = static_cast<int16_t>(y + h - (showFooterMeta ? 19 : 8));
    const int16_t bodyH = static_cast<int16_t>(bodyBottom - bodyTop);
    const int16_t bodyCenterX = static_cast<int16_t>(innerLeft + ((innerRight - innerLeft) / 2));
    const int16_t bodyW = static_cast<int16_t>(innerRight - innerLeft);

    if (!card.value.found) {
        const uint8_t dashSize = (w >= 200) ? 4 : 3;
        const int16_t dashH = static_cast<int16_t>(Layout::CHAR_H_BASE * dashSize);
        const int16_t totalBlockH = static_cast<int16_t>(dashH + 14);
        const int16_t dashY = (bodyH > totalBlockH)
                                  ? static_cast<int16_t>(bodyTop + ((bodyH - totalBlockH) / 2))
                                  : bodyTop;

        drawCenteredText(gfx, "--", bodyCenterX, dashY, dashSize, palette_.textMuted);
        drawCenteredText(
            gfx,
            truncateForWidth("Aguardando MQTT", bodyW, 1),
            bodyCenterX,
            static_cast<int16_t>(dashY + dashH + 6),
            1,
            palette_.textMuted);
    } else {
        String valueStr;
        if (card.value.isNumeric) {
            valueStr = formatNumericValue(card.value.numericValue, card.config.decimals);
        } else {
            valueStr = sanitizeAscii(card.value.textValue);
            valueStr.trim();
            if (valueStr.isEmpty()) {
                valueStr = "--";
            }
        }

        String unitStr = sanitizeAscii(card.config.unit);
        unitStr.trim();

        // Automatically choose the largest text size that fits cleanly inside the card
        uint8_t chosenValSize = 1;
        uint8_t chosenUnitSize = 1;
        bool unitOnNextLine = false;
        bool fitted = false;

        uint8_t maxValSize = 3;
        if (w >= 380 && bodyH >= 96) {
            maxValSize = 5;
        } else if (w >= 190 && bodyH >= 44) {
            maxValSize = 4;
        }

        for (uint8_t valSize = maxValSize; valSize >= 2; --valSize) {
            const int16_t valW = measureTextWidth(valueStr, valSize);
            const int16_t valH = static_cast<int16_t>(Layout::CHAR_H_BASE * valSize);
            if (valH > bodyH) {
                continue;
            }

            if (unitStr.isEmpty()) {
                if (valW <= bodyW) {
                    chosenValSize = valSize;
                    fitted = true;
                    break;
                }
            } else {
                const uint8_t preferredUnitSize = (valSize >= 4) ? 2 : 1;
                const int16_t gap = (valSize >= 4) ? 6 : 4;

                for (uint8_t uSize = preferredUnitSize; uSize > 0; --uSize) {
                    const int16_t unitW = measureTextWidth(unitStr, uSize);
                    if (valW + gap + unitW <= bodyW) {
                        chosenValSize = valSize;
                        chosenUnitSize = uSize;
                        unitOnNextLine = false;
                        fitted = true;
                        break;
                    }
                }
                if (fitted) {
                    break;
                }

                // If inline doesn't fit, check stacked layout (value above, unit below)
                const int16_t stackedUnitH = Layout::CHAR_H_BASE;
                if (valW <= bodyW && (valH + 6 + stackedUnitH <= bodyH) &&
                    measureTextWidth(unitStr, 1) <= bodyW) {
                    chosenValSize = valSize;
                    chosenUnitSize = 1;
                    unitOnNextLine = true;
                    fitted = true;
                    break;
                }
            }
        }

        if (!fitted) {
            chosenValSize = (measureTextWidth(valueStr, 2) <= bodyW) ? 2 : 1;
            chosenUnitSize = 1;
            unitOnNextLine = !unitStr.isEmpty() &&
                             (measureTextWidth(valueStr, chosenValSize) + 4 +
                                  measureTextWidth(unitStr, 1) >
                              bodyW);
            valueStr = truncateForWidth(valueStr, bodyW, chosenValSize);
            if (!unitStr.isEmpty()) {
                unitStr = truncateForWidth(unitStr, bodyW, chosenUnitSize);
            }
        }

        const uint16_t valueColor =
            card.isStale && !isAlert ? palette_.textSecondary : palette_.textPrimary;
        const uint16_t unitColor = isAlert ? alertColor : palette_.textSecondary;

        const int16_t valW = measureTextWidth(valueStr, chosenValSize);
        const int16_t valH = static_cast<int16_t>(Layout::CHAR_H_BASE * chosenValSize);

        if (unitStr.isEmpty()) {
            const int16_t valY = static_cast<int16_t>(bodyTop + ((bodyH - valH) / 2));
            drawCenteredText(gfx, valueStr, bodyCenterX, valY, chosenValSize, valueColor);
        } else if (unitOnNextLine) {
            const int16_t unitH = static_cast<int16_t>(Layout::CHAR_H_BASE * chosenUnitSize);
            const int16_t blockH = static_cast<int16_t>(valH + 6 + unitH);
            const int16_t valY = static_cast<int16_t>(bodyTop + ((bodyH - blockH) / 2));

            drawCenteredText(gfx, valueStr, bodyCenterX, valY, chosenValSize, valueColor);
            drawCenteredText(
                gfx,
                unitStr,
                bodyCenterX,
                static_cast<int16_t>(valY + valH + 6),
                chosenUnitSize,
                unitColor);
        } else {
            const int16_t gap = (chosenValSize >= 4) ? 6 : 4;
            const int16_t unitW = measureTextWidth(unitStr, chosenUnitSize);
            const int16_t unitH = static_cast<int16_t>(Layout::CHAR_H_BASE * chosenUnitSize);
            const int16_t totalW = static_cast<int16_t>(valW + gap + unitW);

            const int16_t startX = static_cast<int16_t>(bodyCenterX - (totalW / 2));
            const int16_t valY = static_cast<int16_t>(bodyTop + ((bodyH - valH) / 2));
            // Align unit near the baseline of the large numeric value
            const int16_t unitY = static_cast<int16_t>(valY + valH - unitH - (chosenValSize >= 4 ? 2 : 0));

            gfx.setTextSize(chosenValSize);
            gfx.setTextColor(valueColor);
            gfx.setCursor(startX, valY);
            gfx.print(valueStr);

            gfx.setTextSize(chosenUnitSize);
            gfx.setTextColor(unitColor);
            gfx.setCursor(startX + valW + gap, unitY);
            gfx.print(unitStr);
        }
    }

    // Rodape do card: exibe data/hora da ultima publicacao recebida (ex.: "22/12 18:55")
    if (showFooterMeta) {
        const String footerText = formatLastPubDateTime(card.lastSeenEpoch, card.ageSeconds, w >= 200);
        const uint16_t footerColor = card.isStale ? palette_.statusWarn : palette_.textMuted;
        const String fittedFooter = truncateForWidth(footerText, bodyW, 1);
        gfx.setTextSize(1);
        gfx.setTextColor(footerColor);
        gfx.setCursor(innerLeft, y + h - 13);
        gfx.print(fittedFooter);
    }
}

void DisplayRenderer::drawEmptyState(Arduino_GFX& gfx, const HubRuntimeStatus& status) {
    constexpr int16_t cardX = 24;
    constexpr int16_t cardY = 48;
    constexpr int16_t cardW = Layout::SCREEN_W - (2 * cardX);
    constexpr int16_t cardH = 208;
    constexpr int16_t centerX = Layout::SCREEN_W / 2;

    gfx.fillRoundRect(cardX, cardY, cardW, cardH, 10, palette_.cardBg);
    gfx.drawRoundRect(cardX, cardY, cardW, cardH, 10, palette_.cardBorder);
    gfx.fillRoundRect(cardX + 2, cardY + 12, 4, cardH - 24, 2, palette_.accentDefault);

    drawCenteredText(gfx, "Nenhum card configurado", centerX, cardY + 14, 2, palette_.textPrimary);
    drawCenteredText(
        gfx,
        "Configure sensores e cards pelo painel web",
        centerX,
        cardY + 36,
        1,
        palette_.textSecondary);

    String displayIp = sanitizeAscii(status.network.ipAddress);
    displayIp.trim();
    if (displayIp.isEmpty()) {
        displayIp = status.network.apModeActive ? "192.168.4.1" : "0.0.0.0";
    }

    const String brokerEndpoint = displayIp + ":" + String(HubLimits::MQTT_BROKER_PORT);
    const String webIpUrl = "http://" + displayIp;
    const String webMdnsUrl = buildMdnsUrl(sanitizeAscii(status.network.mdnsHost));

    // Box 1: MQTT Broker endpoint
    constexpr int16_t boxX = cardX + 20;
    constexpr int16_t boxW = cardW - 40;
    constexpr int16_t box1Y = cardY + 54;
    constexpr int16_t box1H = 52;

    gfx.fillRoundRect(boxX, box1Y, boxW, box1H, 8, palette_.subcardBg);
    gfx.drawRoundRect(boxX, box1Y, boxW, box1H, 8, palette_.cardBorder);
    drawCenteredText(gfx, "BROKER MQTT", centerX, box1Y + 8, 1, palette_.accentDefault);
    const uint8_t brokerSize = (measureTextWidth(brokerEndpoint, 2) <= boxW - 16) ? 2 : 1;
    drawCenteredText(
        gfx,
        truncateForWidth(brokerEndpoint, boxW - 16, brokerSize),
        centerX,
        box1Y + (brokerSize == 2 ? 24 : 28),
        brokerSize,
        palette_.textPrimary);

    // Box 2: Web Setup URL
    constexpr int16_t box2Y = box1Y + box1H + 10;
    constexpr int16_t box2H = 62;

    gfx.fillRoundRect(boxX, box2Y, boxW, box2H, 8, palette_.subcardBg);
    gfx.drawRoundRect(boxX, box2Y, boxW, box2H, 8, palette_.cardBorder);
    drawCenteredText(gfx, "CONFIGURACAO WEB", centerX, box2Y + 8, 1, palette_.statusOk);
    const uint8_t webSize = (measureTextWidth(webIpUrl, 2) <= boxW - 16) ? 2 : 1;
    drawCenteredText(
        gfx,
        truncateForWidth(webIpUrl, boxW - 16, webSize),
        centerX,
        box2Y + (webSize == 2 ? 22 : 26),
        webSize,
        palette_.textPrimary);
    drawCenteredText(
        gfx,
        truncateForWidth("ou " + webMdnsUrl, boxW - 16, 1),
        centerX,
        box2Y + 46,
        1,
        palette_.textSecondary);

    // Footer telemetry summary
    String statsLine = "Topicos detectados: " + String(static_cast<unsigned long>(status.trackedTopicCount)) +
                       "   |   Msgs MQTT: " + String(static_cast<unsigned long>(status.totalMqttMessages));
    drawCenteredText(
        gfx,
        truncateForWidth(statsLine, cardW - 24, 1),
        centerX,
        cardY + cardH - 16,
        1,
        palette_.textMuted);
}

String DisplayRenderer::sanitizeAscii(const String& input) {
    String out;
    out.reserve(input.length());

    const size_t len = input.length();
    size_t i = 0;
    while (i < len) {
        const uint8_t c = static_cast<uint8_t>(input[i]);
        if (c >= 0x20 && c <= 0x7E) {
            out += static_cast<char>(c);
            ++i;
            continue;
        }

        // Handle 2-byte UTF-8 Latin-1 Supplement (0xC2 / 0xC3)
        if ((c == 0xC2 || c == 0xC3) && (i + 1 < len)) {
            const uint8_t next = static_cast<uint8_t>(input[i + 1]);
            if (c == 0xC2) {
                if (next == 0xB0) {
                    // Degree symbol: omit before C/F, keep compact otherwise
                    if (i + 2 >= len) {
                        out += "deg";
                    }
                } else if (next == 0xA0) {
                    out += ' ';
                }
            } else {
                // 0xC3 Latin accented characters
                if (next >= 0x80 && next <= 0x85) {
                    out += 'A';
                } else if (next == 0x87) {
                    out += 'C';
                } else if (next >= 0x88 && next <= 0x8B) {
                    out += 'E';
                } else if (next >= 0x8C && next <= 0x8F) {
                    out += 'I';
                } else if (next == 0x91) {
                    out += 'N';
                } else if (next >= 0x92 && next <= 0x96) {
                    out += 'O';
                } else if (next >= 0x99 && next <= 0x9C) {
                    out += 'U';
                } else if (next >= 0xA0 && next <= 0xA5) {
                    out += 'a';
                } else if (next == 0xA7) {
                    out += 'c';
                } else if (next >= 0xA8 && next <= 0xAB) {
                    out += 'e';
                } else if (next >= 0xAC && next <= 0xAF) {
                    out += 'i';
                } else if (next == 0xB1) {
                    out += 'n';
                } else if (next >= 0xB2 && next <= 0xB6) {
                    out += 'o';
                } else if (next >= 0xB9 && next <= 0xBC) {
                    out += 'u';
                }
            }
            i += 2;
            continue;
        }

        // Skip multi-byte UTF-8 continuation/other non-ASCII bytes safely
        if ((c & 0xE0) == 0xC0) {
            i += 2;
        } else if ((c & 0xF0) == 0xE0) {
            i += 3;
        } else if ((c & 0xF8) == 0xF0) {
            i += 4;
        } else {
            ++i;
        }
    }

    return out;
}

String DisplayRenderer::truncateForWidth(const String& text, int16_t maxWidthPx, uint8_t textSize) {
    if (maxWidthPx <= 0 || textSize == 0) {
        return String();
    }

    const int16_t charW = static_cast<int16_t>(Layout::CHAR_W_BASE * textSize);
    const size_t maxChars = static_cast<size_t>(maxWidthPx / charW);
    if (maxChars == 0) {
        return String();
    }

    if (text.length() <= maxChars) {
        return text;
    }

    if (maxChars <= 2) {
        return text.substring(0, maxChars);
    }

    return text.substring(0, maxChars - 2) + "..";
}

String DisplayRenderer::formatNumericValue(float value, uint8_t decimals) {
    if (!std::isfinite(value)) {
        return "--";
    }

    const uint8_t clampedDecimals = (decimals > 4) ? 4 : decimals;
    char buf[32];
    std::snprintf(
        buf,
        sizeof(buf),
        "%.*f",
        static_cast<int>(clampedDecimals),
        static_cast<double>(value));
    return String(buf);
}

String DisplayRenderer::formatAgeShort(uint32_t ageSeconds) {
    if (ageSeconds == 0) {
        return "...";
    }
    if (ageSeconds < 60) {
        return String(ageSeconds) + "s";
    }
    if (ageSeconds < 3600) {
        return String(ageSeconds / 60) + "m";
    }
    if (ageSeconds < 86400) {
        return String(ageSeconds / 3600) + "h";
    }
    return String(ageSeconds / 86400) + "d";
}

String DisplayRenderer::formatLastPubDateTime(
    uint32_t epochSec,
    uint32_t ageSeconds,
    bool includePrefix) {
    constexpr uint32_t MIN_VALID_EPOCH = 1700000000UL;
    if (epochSec >= MIN_VALID_EPOCH) {
        const time_t localEpoch =
            static_cast<time_t>(epochSec) + static_cast<time_t>(HubLimits::GMT_OFFSET_SEC);
        struct tm tmLocal {};
        if (gmtime_r(&localEpoch, &tmLocal) != nullptr) {
            char buf[24];
            std::snprintf(
                buf,
                sizeof(buf),
                includePrefix ? "Ult: %02d/%02d %02d:%02d" : "%02d/%02d %02d:%02d",
                tmLocal.tm_mday,
                tmLocal.tm_mon + 1,
                tmLocal.tm_hour,
                tmLocal.tm_min);
            return String(buf);
        }
    }

    if (ageSeconds == 0) {
        return includePrefix ? "Ult: agora" : "agora";
    }
    return (includePrefix ? "Ult: ha " : "ha ") + formatAgeShort(ageSeconds);
}

int16_t DisplayRenderer::measureTextWidth(const String& text, uint8_t textSize) {
    return static_cast<int16_t>(text.length() * Layout::CHAR_W_BASE * textSize);
}

void DisplayRenderer::drawCenteredText(
    Arduino_GFX& gfx,
    const String& text,
    int16_t centerX,
    int16_t y,
    uint8_t textSize,
    uint16_t color) {
    const int16_t textW = measureTextWidth(text, textSize);
    const int16_t x = static_cast<int16_t>(centerX - (textW / 2));

    gfx.setTextSize(textSize);
    gfx.setTextColor(color);
    gfx.setCursor(x, y);
    gfx.print(text);
}
