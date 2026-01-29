#include <Arduino.h>
#include "GaugeData.h"
#include "OBD2.h"
#include "Display.h"

// Hardware Definitions
// UART2 (Serial2) is used for OBD2 logic in OBD2.cpp

GaugeData gaugeData;
OBD2 obd(Serial2, gaugeData);
Display display;

// UI Update Logic
void updateUI() {
    static unsigned long lastUIUpdate = 0;
    if (millis() - lastUIUpdate > 33) { // ~30 FPS
        lastUIUpdate = millis();
        display.update(gaugeData);
    }
}

void setup() {
    // Initialize USB Serial for Debugging
    Serial.begin(115200);
    // while (!Serial); // Remove blocking wait for production

    Serial.println("Starting Digital Gauge Cluster Firmware...");

    // Initialize Display
    display.begin();

    // Initialize OBD2 System
    obd.begin();
}

void loop() {
    // Run the OBD2 State Machine
    obd.update();

    // Update Display
    updateUI();
}
