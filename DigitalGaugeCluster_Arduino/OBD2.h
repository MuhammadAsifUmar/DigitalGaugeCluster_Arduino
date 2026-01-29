#ifndef OBD2_H
#define OBD2_H

#include <Arduino.h>
#include "GaugeData.h"

class OBD2 {
public:
    OBD2(HardwareSerial& serial, GaugeData& data);
    void begin();
    void update(); // Main polling/parsing loop
    bool isConnected() const;

private:
    HardwareSerial& _serial;
    GaugeData& _data;
    
    enum State {
        INIT_OBD,
        WAIT_CONNECT,
        POLLING,
        ERROR_RECOVERY
    };
    State _state = INIT_OBD;

    unsigned long _lastRpmTime = 0;
    unsigned long _lastSlowPollTime = 0;
    unsigned long _initStepTime = 0;
    
    int _initStep = 0;
    bool _connected = false;
    String _buffer;

    void processInit();
    void processPolling();
    void sendCommand(const char* cmd);
    bool readResponse();
    void parseResponse(String& response);
    
    // Parsing helpers
    void parseRPM(const String& hexData);
    void parseSpeed(const String& hexData);
    void parseCoolant(const String& hexData);
    void parseVoltage(const String& hexData);
    float parseHexValues(const String& hexData, int numBytes);
};

#endif
