#pragma once

#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <cstdint>

class DisplayDriver {
public:
    DisplayDriver();
    ~DisplayDriver();

    DisplayDriver(const DisplayDriver&) = delete;
    DisplayDriver& operator=(const DisplayDriver&) = delete;

    bool begin(uint8_t rotation, uint8_t brightnessPct, bool invertColors = false);
    void setBrightness(uint8_t brightnessPct);
    void setRotation(uint8_t rotation);
    void setInvertColors(bool invert);
    void setPower(bool on);
    bool isPowerOn() const;
    Arduino_GFX* canvas();
    void flush();

private:
    void applyBacklight();
    void releaseResources();
    static uint8_t normalizeRotation(uint8_t rotation);
    static uint8_t clampBrightness(uint8_t brightnessPct);

    Arduino_DataBus* bus_ = nullptr;
    Arduino_GFX* panel_ = nullptr;
    Arduino_Canvas* canvas_ = nullptr;

    uint8_t rotation_ = 0;
    uint8_t brightnessPct_ = 85;
    bool invertColors_ = false;
    bool powerOn_ = true;
    bool backlightAttached_ = false;
    bool initialized_ = false;
};
