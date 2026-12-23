#include "DisplayDriver.h"

#include "../../config.h"

namespace {
constexpr uint8_t MIN_BRIGHTNESS_PCT = 5;
constexpr uint8_t MAX_BRIGHTNESS_PCT = 100;
constexpr uint16_t INITIAL_CLEAR_COLOR = 0x0000;
}  // namespace

DisplayDriver::DisplayDriver() = default;

DisplayDriver::~DisplayDriver() {
    releaseResources();
}

bool DisplayDriver::begin(uint8_t rotation, uint8_t brightnessPct, bool invertColors) {
    releaseResources();

    rotation_ = normalizeRotation(rotation);
    brightnessPct_ = clampBrightness(brightnessPct);
    invertColors_ = invertColors;
    powerOn_ = true;

    if (!backlightAttached_) {
        backlightAttached_ = ledcAttach(
            static_cast<uint8_t>(DisplayPinConfig::BACKLIGHT_PIN),
            DisplayPinConfig::BACKLIGHT_PWM_FREQ_HZ,
            DisplayPinConfig::BACKLIGHT_PWM_RES_BITS);
    }

    if (backlightAttached_) {
        ledcWrite(static_cast<uint8_t>(DisplayPinConfig::BACKLIGHT_PIN), 0);
    }

    bus_ = new Arduino_ESP32QSPI(
        DisplayPinConfig::QSPI_CS,
        DisplayPinConfig::QSPI_SCK,
        DisplayPinConfig::QSPI_D0,
        DisplayPinConfig::QSPI_D1,
        DisplayPinConfig::QSPI_D2,
        DisplayPinConfig::QSPI_D3);

    panel_ = new Arduino_NV3041A(bus_, GFX_NOT_DEFINED, rotation_, true);

    canvas_ = new Arduino_Canvas(
        static_cast<int16_t>(DisplayPinConfig::SCREEN_WIDTH),
        static_cast<int16_t>(DisplayPinConfig::SCREEN_HEIGHT),
        panel_);

    if (!canvas_->begin()) {
        releaseResources();
        return false;
    }

    initialized_ = true;

    if (panel_ != nullptr) {
        panel_->invertDisplay(invertColors_);
    }

    canvas_->setTextWrap(false);
    canvas_->fillScreen(INITIAL_CLEAR_COLOR);
    canvas_->flush();

    setBrightness(brightnessPct_);
    return true;
}

void DisplayDriver::setBrightness(uint8_t brightnessPct) {
    brightnessPct_ = clampBrightness(brightnessPct);
    if (powerOn_) {
        applyBacklight();
    }
}

void DisplayDriver::applyBacklight() {
    if (!backlightAttached_) {
        backlightAttached_ = ledcAttach(
            static_cast<uint8_t>(DisplayPinConfig::BACKLIGHT_PIN),
            DisplayPinConfig::BACKLIGHT_PWM_FREQ_HZ,
            DisplayPinConfig::BACKLIGHT_PWM_RES_BITS);
    }

    if (!backlightAttached_) {
        return;
    }

    if (!powerOn_) {
        ledcWrite(static_cast<uint8_t>(DisplayPinConfig::BACKLIGHT_PIN), 0);
        return;
    }

    const uint32_t maxDuty = (1UL << DisplayPinConfig::BACKLIGHT_PWM_RES_BITS) - 1UL;
    const uint32_t duty = (static_cast<uint32_t>(brightnessPct_) * maxDuty + 50UL) / 100UL;
    ledcWrite(static_cast<uint8_t>(DisplayPinConfig::BACKLIGHT_PIN), duty);
}

void DisplayDriver::setRotation(uint8_t rotation) {
    const uint8_t normalized = normalizeRotation(rotation);
    if (normalized == rotation_) {
        return;
    }

    rotation_ = normalized;
    if (panel_ != nullptr && initialized_) {
        panel_->setRotation(rotation_);
    }
}

void DisplayDriver::setInvertColors(bool invert) {
    if (invert == invertColors_) {
        return;
    }

    invertColors_ = invert;
    if (panel_ != nullptr && initialized_) {
        panel_->invertDisplay(invertColors_);
    }
}

void DisplayDriver::setPower(bool on) {
    if (on == powerOn_) {
        return;
    }

    powerOn_ = on;
    if (!initialized_) {
        return;
    }

    if (!powerOn_) {
        applyBacklight();  // Apaga backlight imediatamente (PWM 0)
        if (panel_ != nullptr) {
            panel_->displayOff();  // NV3041A SLPIN: reduz consumo do vidro LCD
        }
    } else {
        if (panel_ != nullptr) {
            panel_->displayOn();  // NV3041A SLPOUT
        }
        applyBacklight();
    }
}

bool DisplayDriver::isPowerOn() const {
    return powerOn_;
}

Arduino_GFX* DisplayDriver::canvas() {
    return canvas_;
}

void DisplayDriver::flush() {
    if (canvas_ != nullptr && initialized_ && powerOn_) {
        canvas_->flush();
    }
}

void DisplayDriver::releaseResources() {
    initialized_ = false;

    if (canvas_ != nullptr) {
        delete canvas_;
        canvas_ = nullptr;
    }

    if (panel_ != nullptr) {
        delete panel_;
        panel_ = nullptr;
    }

    if (bus_ != nullptr) {
        delete bus_;
        bus_ = nullptr;
    }
}

uint8_t DisplayDriver::normalizeRotation(uint8_t rotation) {
    return (rotation == 2) ? 2 : 0;
}

uint8_t DisplayDriver::clampBrightness(uint8_t brightnessPct) {
    if (brightnessPct < MIN_BRIGHTNESS_PCT) {
        return MIN_BRIGHTNESS_PCT;
    }
    if (brightnessPct > MAX_BRIGHTNESS_PCT) {
        return MAX_BRIGHTNESS_PCT;
    }
    return brightnessPct;
}
