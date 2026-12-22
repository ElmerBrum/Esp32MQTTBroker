#include "DisplayRenderer.h"

#include <cmath>
#include <cstdio>

#include "../../config.h"

namespace {

namespace Theme {
constexpr uint16_t BG_PRIMARY = 0x0841;       // #0b1120 deep slate
constexpr uint16_t TOPBAR_BG = 0x10A2;        // elevated header bar
constexpr uint16_t TOPBAR_DIVIDER = 0x2965;   // subtle divider
constexpr uint16_t CARD_BG = 0x18E3;          // #1e293b card surface
constexpr uint16_t CARD_BORDER = 0x31E7;      // #334155 card border
constexpr uint16_t CARD_ALERT_BG = 0x2862;    // dark alert surface tint
constexpr uint16_t SUBCARD_BG = 0x10A2;       // inset panel inside welcome card

constexpr uint16_t TEXT_PRIMARY = 0xFFFF;     // crisp white
constexpr uint16_t TEXT_SECONDARY = 0xB5D6;   // light slate
constexpr uint16_t TEXT_MUTED = 0x7BEF;       // muted slate
constexpr uint16_t TEXT_ON_WARN = 0x0841;     // dark text on bright amber badge

constexpr uint16_t ACCENT_DEFAULT = 0x3DF9;   // #38bdf8 sky blue
constexpr uint16_t STATUS_OK = 0x266A;        // #22c55e emerald green
constexpr uint16_t STATUS_WARN = 0xFD20;      // #f59e0b amber
constexpr uint16_t STATUS_DANGER = 0xF9E7;    // #ef4444 red

constexpr uint16_t BADGE_SD_OK_BG = 0x0A84;
constexpr uint16_t BADGE_SD_OFF_BG = 0x2124;
constexpr uint16_t BADGE_PAGE_BG = 0x1986;
}  // namespace Theme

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

DisplayRenderer::DisplayRenderer(DisplayDriver& driver) : driver_(driver) {}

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
    gfx->fillScreen(Theme::BG_PRIMARY);

    // Top accent bar
    gfx->fillRect(0, 0, Layout::SCREEN_W, 4, Theme::ACCENT_DEFAULT);

    // Centered boot panel
    constexpr int16_t panelX = 36;
    constexpr int16_t panelY = 42;
    constexpr int16_t panelW = Layout::SCREEN_W - (2 * panelX);
    constexpr int16_t panelH = 186;
    constexpr int16_t centerX = Layout::SCREEN_W / 2;

    gfx->fillRoundRect(panelX, panelY, panelW, panelH, 12, Theme::CARD_BG);
    gfx->drawRoundRect(panelX, panelY, panelW, panelH, 12, Theme::CARD_BORDER);

    // Hardware & firmware pill
    String badgeText = String("JC4827W543  |  v") + HubDeviceConfig::FIRMWARE_VERSION;
    const int16_t badgeW = measureTextWidth(badgeText, 1) + 18;
    const int16_t badgeX = centerX - (badgeW / 2);
    gfx->fillRoundRect(badgeX, panelY + 18, badgeW, 18, 6, Theme::BADGE_PAGE_BG);
    drawCenteredText(*gfx, badgeText, centerX, panelY + 23, 1, Theme::ACCENT_DEFAULT);

    // Main title
    drawCenteredText(*gfx, "Central Broker IoT", centerX, panelY + 56, 3, Theme::TEXT_PRIMARY);

    // Accent divider line
    gfx->fillRoundRect(centerX - 64, panelY + 94, 128, 3, 1, Theme::ACCENT_DEFAULT);

    // Subtitle
    String cleanSub = sanitizeAscii(subtitle);
    cleanSub.trim();
    if (cleanSub.isEmpty()) {
        cleanSub = "Inicializando sistema...";
    }

    const int16_t maxSubW = panelW - 32;
    if (measureTextWidth(cleanSub, 2) <= maxSubW) {
        drawCenteredText(*gfx, cleanSub, centerX, panelY + 122, 2, Theme::TEXT_SECONDARY);
    } else {
        const String fitted = truncateForWidth(cleanSub, maxSubW, 1);
        drawCenteredText(*gfx, fitted, centerX, panelY + 126, 1, Theme::TEXT_SECONDARY);
    }

    // Footer status hint
    String footer = String("MQTT Broker :") + String(HubLimits::MQTT_BROKER_PORT) +
                    "   |   Painel Web :" + String(HubLimits::WEB_SERVER_PORT);
    drawCenteredText(*gfx, footer, centerX, 246, 1, Theme::TEXT_MUTED);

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

    gfx->setTextWrap(false);
    gfx->fillScreen(Theme::BG_PRIMARY);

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
    gfx.fillRect(0, 0, Layout::SCREEN_W, Layout::TOPBAR_H - 1, Theme::TOPBAR_BG);
    gfx.drawFastHLine(0, Layout::TOPBAR_H - 1, Layout::SCREEN_W, Theme::TOPBAR_DIVIDER);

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
    gfx.setTextColor(Theme::TEXT_PRIMARY);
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
        gfx.fillRoundRect(rightCursor, pillY, pillW, pillH, 5, Theme::BADGE_PAGE_BG);
        gfx.drawRoundRect(rightCursor, pillY, pillW, pillH, 5, Theme::CARD_BORDER);
        gfx.setTextSize(1);
        gfx.setTextColor(Theme::TEXT_PRIMARY);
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
            sdOk ? Theme::BADGE_SD_OK_BG : Theme::BADGE_SD_OFF_BG);
        gfx.drawRoundRect(
            rightCursor,
            pillY,
            pillW,
            pillH,
            5,
            sdOk ? Theme::STATUS_OK : Theme::CARD_BORDER);
        gfx.setTextSize(1);
        gfx.setTextColor(sdOk ? Theme::STATUS_OK : Theme::TEXT_MUTED);
        gfx.setCursor(rightCursor + 6, pillY + 5);
        gfx.print(sdLabel);
        rightCursor = static_cast<int16_t>(rightCursor - 8);
    }

    // Left-aligned elements: title + Wi-Fi/AP dot + IP address
    uint16_t netColor = Theme::STATUS_DANGER;
    String ipText = "Offline";
    if (status.network.wifiConnected) {
        netColor = Theme::STATUS_OK;
        ipText = sanitizeAscii(status.network.ipAddress);
        ipText.trim();
        if (ipText.isEmpty()) {
            ipText = "Wi-Fi OK";
        }
    } else if (status.network.apModeActive) {
        netColor = Theme::STATUS_WARN;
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
    gfx.setTextColor(Theme::TEXT_PRIMARY);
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
            gfx.setTextColor(Theme::TEXT_SECONDARY);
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
    const uint16_t userAccent = parseHexColor565(card.config.colorHex, Theme::ACCENT_DEFAULT);

    const bool hasFiniteNumeric =
        card.value.found && card.value.isNumeric && std::isfinite(card.value.numericValue);
    const bool isMinAlert =
        hasFiniteNumeric && card.config.hasMinAlert &&
        (card.value.numericValue <= card.config.minAlert);
    const bool isMaxAlert =
        hasFiniteNumeric && card.config.hasMaxAlert &&
        (card.value.numericValue >= card.config.maxAlert);
    const bool isAlert = isMinAlert || isMaxAlert;

    const uint16_t alertColor = isMaxAlert ? Theme::STATUS_DANGER : Theme::STATUS_WARN;
    const uint16_t surfaceColor = isAlert ? Theme::CARD_ALERT_BG : Theme::CARD_BG;
    const uint16_t borderColor = isAlert ? alertColor : Theme::CARD_BORDER;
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
        gfx.setTextColor(isMaxAlert ? Theme::TEXT_PRIMARY : Theme::TEXT_ON_WARN);
        gfx.setCursor(badgeX + 5, badgeY + 3);
        gfx.print(alertLabel);

        titleRightLimit = static_cast<int16_t>(badgeX - 6);
    } else if (card.isStale) {
        const String staleText = formatAgeShort(card.ageSeconds);
        const int16_t badgeW = static_cast<int16_t>(measureTextWidth(staleText, 1) + 8);
        constexpr int16_t badgeH = 14;
        const int16_t badgeX = static_cast<int16_t>(innerRight - badgeW);
        const int16_t badgeY = static_cast<int16_t>(y + 8);

        gfx.fillRoundRect(badgeX, badgeY, badgeW, badgeH, 4, Theme::BADGE_SD_OFF_BG);
        gfx.setTextSize(1);
        gfx.setTextColor(Theme::STATUS_WARN);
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
    gfx.setTextColor(Theme::TEXT_SECONDARY);
    gfx.setCursor(innerLeft, y + 9);
    gfx.print(fittedTitle);

    // Value area bounds
    const int16_t bodyTop = static_cast<int16_t>(y + (titleSize == 2 ? 32 : 24));
    const bool showFooterMeta = (h >= 170) || (isAlert && card.isStale);
    const int16_t bodyBottom = static_cast<int16_t>(y + h - (showFooterMeta ? 22 : 8));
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

        drawCenteredText(gfx, "--", bodyCenterX, dashY, dashSize, Theme::TEXT_MUTED);
        drawCenteredText(
            gfx,
            truncateForWidth("Aguardando MQTT", bodyW, 1),
            bodyCenterX,
            static_cast<int16_t>(dashY + dashH + 6),
            1,
            Theme::TEXT_MUTED);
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
            card.isStale && !isAlert ? Theme::TEXT_SECONDARY : Theme::TEXT_PRIMARY;
        const uint16_t unitColor = isAlert ? alertColor : Theme::TEXT_SECONDARY;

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

    // Optional subtle footer metadata on tall cards or alert+stale cards
    if (showFooterMeta) {
        String footerText;
        uint16_t footerColor = Theme::TEXT_MUTED;
        if (isAlert && card.isStale) {
            footerText = "Leitura antiga (" + formatAgeShort(card.ageSeconds) + ")";
            footerColor = Theme::STATUS_WARN;
        } else {
            footerText = sanitizeAscii(card.config.topic);
            if (!card.config.jsonPath.isEmpty()) {
                footerText += " -> " + sanitizeAscii(card.config.jsonPath);
            }
        }
        const String fittedFooter = truncateForWidth(footerText, bodyW, 1);
        gfx.setTextSize(1);
        gfx.setTextColor(footerColor);
        gfx.setCursor(innerLeft, y + h - 14);
        gfx.print(fittedFooter);
    }
}

void DisplayRenderer::drawEmptyState(Arduino_GFX& gfx, const HubRuntimeStatus& status) {
    constexpr int16_t cardX = 24;
    constexpr int16_t cardY = 48;
    constexpr int16_t cardW = Layout::SCREEN_W - (2 * cardX);
    constexpr int16_t cardH = 208;
    constexpr int16_t centerX = Layout::SCREEN_W / 2;

    gfx.fillRoundRect(cardX, cardY, cardW, cardH, 10, Theme::CARD_BG);
    gfx.drawRoundRect(cardX, cardY, cardW, cardH, 10, Theme::CARD_BORDER);
    gfx.fillRoundRect(cardX + 2, cardY + 12, 4, cardH - 24, 2, Theme::ACCENT_DEFAULT);

    drawCenteredText(gfx, "Nenhum card configurado", centerX, cardY + 14, 2, Theme::TEXT_PRIMARY);
    drawCenteredText(
        gfx,
        "Configure sensores e cards pelo painel web",
        centerX,
        cardY + 36,
        1,
        Theme::TEXT_SECONDARY);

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

    gfx.fillRoundRect(boxX, box1Y, boxW, box1H, 8, Theme::SUBCARD_BG);
    gfx.drawRoundRect(boxX, box1Y, boxW, box1H, 8, Theme::CARD_BORDER);
    drawCenteredText(gfx, "BROKER MQTT", centerX, box1Y + 8, 1, Theme::ACCENT_DEFAULT);
    const uint8_t brokerSize = (measureTextWidth(brokerEndpoint, 2) <= boxW - 16) ? 2 : 1;
    drawCenteredText(
        gfx,
        truncateForWidth(brokerEndpoint, boxW - 16, brokerSize),
        centerX,
        box1Y + (brokerSize == 2 ? 24 : 28),
        brokerSize,
        Theme::TEXT_PRIMARY);

    // Box 2: Web Setup URL
    constexpr int16_t box2Y = box1Y + box1H + 10;
    constexpr int16_t box2H = 62;

    gfx.fillRoundRect(boxX, box2Y, boxW, box2H, 8, Theme::SUBCARD_BG);
    gfx.drawRoundRect(boxX, box2Y, boxW, box2H, 8, Theme::CARD_BORDER);
    drawCenteredText(gfx, "CONFIGURACAO WEB", centerX, box2Y + 8, 1, Theme::STATUS_OK);
    const uint8_t webSize = (measureTextWidth(webIpUrl, 2) <= boxW - 16) ? 2 : 1;
    drawCenteredText(
        gfx,
        truncateForWidth(webIpUrl, boxW - 16, webSize),
        centerX,
        box2Y + (webSize == 2 ? 22 : 26),
        webSize,
        Theme::TEXT_PRIMARY);
    drawCenteredText(
        gfx,
        truncateForWidth("ou " + webMdnsUrl, boxW - 16, 1),
        centerX,
        box2Y + 46,
        1,
        Theme::TEXT_SECONDARY);

    // Footer telemetry summary
    String statsLine = "Topicos detectados: " + String(static_cast<unsigned long>(status.trackedTopicCount)) +
                       "   |   Msgs MQTT: " + String(static_cast<unsigned long>(status.totalMqttMessages));
    drawCenteredText(
        gfx,
        truncateForWidth(statsLine, cardW - 24, 1),
        centerX,
        cardY + cardH - 16,
        1,
        Theme::TEXT_MUTED);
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
