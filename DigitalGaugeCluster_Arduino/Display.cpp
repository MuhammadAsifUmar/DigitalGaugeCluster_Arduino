#include "Display.h"

Display::Display() : _tft(TFT_eSPI()) {}

void Display::begin() {
    _tft.init();
    _tft.setRotation(1); // Landscape
    _tft.fillScreen(TFT_BLACK);
    
    drawStaticInterface();
}

void Display::drawStaticInterface() {
    _tft.setTextColor(TFT_WHITE, TFT_BLACK);
    
    // Draw Headers
    _tft.setTextSize(2);
    
    // RPM
    _tft.setCursor(20, 20);
    _tft.print("RPM");
    
    // Speed
    _tft.setCursor(180, 20);
    _tft.print("SPEED (MPH)");

    // Temp
    _tft.setCursor(20, 140);
    _tft.print("TEMP (C)");
    
    // Volts
    _tft.setCursor(180, 140);
    _tft.print("VOLTS (V)");
    
    // Lines
    _tft.drawFastHLine(0, 120, 320, TFT_DARKGREY);
    _tft.drawFastVLine(160, 0, 240, TFT_DARKGREY);
}

void Display::update(const GaugeData& data) {
    // RPM
    updateValueInt(20, 50, 60, "RPM", data.rpm, _lastRpm);

    // Speed (Using MPH)
    updateValueInt(180, 50, 60, "MPH", data.speedMph, _lastSpeed);

    // Temp (C) - Using 1 decimal place
    // Reuse custom logic or generic
    if ((int)(data.coolantTempC * 10) != (int)(_lastTemp * 10)) {
        _tft.setTextColor(TFT_BLACK, TFT_BLACK); // Erase
        _tft.setCursor(20, 170);
        _tft.setTextSize(3);
        _tft.print(_lastTemp, 1);
        
        _tft.setTextColor(TFT_GREEN, TFT_BLACK);
        _tft.setCursor(20, 170);
        _tft.print(data.coolantTempC, 1);
        _lastTemp = data.coolantTempC;
    }

    // Voltage
    if ((int)(data.batteryVoltage * 100) != (int)(_lastVolts * 100)) {
         _tft.setTextColor(TFT_BLACK, TFT_BLACK); // Erase
        _tft.setCursor(180, 170);
        _tft.setTextSize(3);
        _tft.print(_lastVolts, 2);
        
        _tft.setTextColor(TFT_YELLOW, TFT_BLACK);
        _tft.setCursor(180, 170);
        _tft.print(data.batteryVoltage, 2);
        _lastVolts = data.batteryVoltage;
    }
}

void Display::updateValueInt(int x, int y, int diffX, const char* label, int value, int& lastValue) {
    if (value != lastValue) {
        _tft.setTextSize(4);
        
        // Blank out old
        _tft.setTextColor(TFT_BLACK, TFT_BLACK);
        _tft.setCursor(x, y);
        _tft.print(lastValue);
        
        // Write new
        _tft.setTextColor(TFT_CYAN, TFT_BLACK);
        _tft.setCursor(x, y);
        _tft.print(value);
        
        lastValue = value;
    }
}
