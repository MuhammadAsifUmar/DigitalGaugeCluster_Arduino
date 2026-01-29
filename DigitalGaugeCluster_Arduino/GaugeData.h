#ifndef GAUGE_DATA_H
#define GAUGE_DATA_H

struct GaugeData {
    int rpm = 0;
    int speedKph = 0;
    int speedMph = 0;
    float coolantTempC = 0.0f;
    float coolantTempF = 0.0f;
    float batteryVoltage = 0.0f;
};

#endif
