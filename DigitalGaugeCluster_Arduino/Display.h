#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>
#include <TFT_eSPI.h>
#include "GaugeData.h"

class Display {
public:
    Display();
    void begin();
    void update(const GaugeData& data);

private:
    TFT_eSPI _tft;
    
    // Previous values to minimize flickering
    int _lastRpm = -1;
    int _lastSpeed = -1;
    float _lastTemp = -999.0f;
    float _lastVolts = -1.0f;

    void drawStaticInterface();
    void updateValue(int x, int y, int diffX, const char* label, const char* format, float value, float& lastValue);
    void updateValueInt(int x, int y, int diffX, const char* label, int value, int& lastValue);
};

#endif
