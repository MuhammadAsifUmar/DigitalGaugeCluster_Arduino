#include "OBD2.h"

// Set to 0 to disable debug prints for production
#define DEBUG 1

OBD2::OBD2(HardwareSerial& serial, GaugeData& data) : _serial(serial), _data(data) {}

void OBD2::begin() {
    _serial.begin(115200, SERIAL_8N1, 16, 17); // RX=16, TX=17
    _state = INIT_OBD;
    _initStep = 0;
    _buffer.reserve(64);
}

void OBD2::update() {
    switch (_state) {
        case INIT_OBD:
            processInit();
            break;
        case WAIT_CONNECT:
             // Simple delay alternative for non-blocking
             if (millis() - _initStepTime > 3000) {
                 // Assume connected for now or implement "0100" check
                 // For STN1110, usually we wait for "OK" after AT commands
                 // Here we just transition to POLLING after initialization commands are sent
#if DEBUG
                 Serial.println("OBD2: Initialization complete.");
#endif
                 _state = POLLING; 
                 _connected = true;
             }
            break;
        case POLLING:
            processPolling();
            break;
        case ERROR_RECOVERY:
#if DEBUG
            Serial.println("OBD2: Error recovery. Resetting state.");
#endif
            _state = INIT_OBD;
            _connected = false;
            break;
    }
}

bool OBD2::isConnected() const {
    return _connected;
}

void OBD2::sendCommand(const char* cmd) {
    while (_serial.available()) _serial.read(); // Clear input
    _serial.print(cmd);
    _serial.print('\r');
    _buffer = "";
}

bool OBD2::readResponse() {
    while (_serial.available()) {
        char c = _serial.read();
        if (c == '>') {
            return true; // Response complete
        }
        _buffer += c;
    }
    return false;
}

void OBD2::processInit() {
    if (millis() - _initStepTime < 500) return; // Small delay between init commands
    _initStepTime = millis();

    const char* initCmds[] = {"ATZ", "ATE0", "ATH1", "ATSP0", NULL};
    
    if (initCmds[_initStep] != NULL) {
#if DEBUG
        Serial.print("OBD2: Sending ");
        Serial.println(initCmds[_initStep]);
#endif
        sendCommand(initCmds[_initStep]);
        _initStep++;
        // Reset buffer to ensure we catch the response for the *next* check if we were to wait
        // But here we just send blindly in sequence as per original design, 
        // OR we could wait for "OK" for EACH command. 
        // For simplicity/robustness in this phase, let's stick to sending, 
        // but for the LAST command, we MUST wait for OK in the next state.
    } else {
        _state = WAIT_CONNECT;
        // Send a check command to verify connection
        sendCommand("0100"); 
    }
}

void OBD2::processPolling() {
    unsigned long now = millis();
    static int pollStage = 0; // 0=RPM, 1=Speed(optional), 2=Coolant, 3=Voltage
    static bool waitingForResponse = false;
    static unsigned long requestTime = 0;

    // Timeout check
    if (waitingForResponse && (now - requestTime > 300)) { // Increased timeout slightly
#if DEBUG
        Serial.println("OBD2: Timeout waiting for response");
#endif
        waitingForResponse = false;
        // If we timeout too many times, we might want to reset, but for now just skip
        return; 
    }

    if (waitingForResponse) {
        if (readResponse()) {
            waitingForResponse = false;
            parseResponse(_buffer);
        }
        return; 
    }

    // Scheduler
    if (now - _lastRpmTime >= 50) {
        sendCommand("010C"); // RPM
        _lastRpmTime = now;
        waitingForResponse = true;
        requestTime = now;
        return;
    }
    
    if (now - _lastSlowPollTime >= 1000) {
        static int slowPollIndex = 0;
        if (slowPollIndex == 0) sendCommand("010D"); // Speed
        else if (slowPollIndex == 1) sendCommand("221173"); // GM Coolant
        else if (slowPollIndex == 2) sendCommand("0142"); // Voltage
        
        waitingForResponse = true;
        requestTime = now;
        
        slowPollIndex++;
        if (slowPollIndex > 2) {
             slowPollIndex = 0;
             _lastSlowPollTime = now;
        }
    }
}

void OBD2::parseResponse(String& response) {
    response.trim();
    // Example response: "41 0C 1A F8"
    
    if (response.length() == 0 || response.indexOf("NO DATA") >= 0 || response.indexOf("STOPPED") >= 0) {
        return;
    }

    // Check for BUS INIT...
    if (response.indexOf("BUS INIT") >= 0) {
        // Just wait
        return;
    }

    // Helper to strip non-hex chars
    String cleanHex = "";
    for (int i=0; i<response.length(); i++) {
        char c = response[i];
        if (isAlphaNumeric(c)) cleanHex += c;
    }

    if (cleanHex.startsWith("410C")) {
        parseRPM(cleanHex.substring(4));
    } else if (cleanHex.startsWith("410D")) {
        parseSpeed(cleanHex.substring(4));
    } else if (cleanHex.startsWith("621173")) { 
        parseCoolant(cleanHex.substring(6));
    } else if (cleanHex.startsWith("4142")) {
        parseVoltage(cleanHex.substring(4));
    }
}

long hexToDec(String hexString) {
    return strtol(hexString.c_str(), NULL, 16);
}

void OBD2::parseRPM(const String& hexData) {
    // 2 bytes A, B
    if (hexData.length() < 4) return;
    long A = hexToDec(hexData.substring(0, 2));
    long B = hexToDec(hexData.substring(2, 4));
    float val = ((A * 256.0) + B) / 4.0;
    _data.rpm = (int)val;
#if DEBUG
    Serial.printf("RPM: %d\n", _data.rpm);
#endif
}

void OBD2::parseSpeed(const String& hexData) {
    // 1 byte A
    if (hexData.length() < 2) return;
    long A = hexToDec(hexData.substring(0, 2));
    _data.speedKph = A;
    _data.speedMph = (int)(A * 0.621);
#if DEBUG
    Serial.printf("Speed: %d km/h\n", _data.speedKph);
#endif
}

void OBD2::parseCoolant(const String& hexData) {
    // 2 bytes A, B for GM PID 221173
    if (hexData.length() < 4) return;
    long A = hexToDec(hexData.substring(0, 2));
    long B = hexToDec(hexData.substring(2, 4));
    float val = ((A * 256.0) + B) / 10.0 - 40.0;
    _data.coolantTempC = val;
    _data.coolantTempF = (val * 9.0/5.0) + 32.0;
#if DEBUG
    Serial.printf("Coolant: %.1f C\n", _data.coolantTempC);
#endif
}

void OBD2::parseVoltage(const String& hexData) {
    // 2 bytes A, B
    if (hexData.length() < 4) return;
    long A = hexToDec(hexData.substring(0, 2));
    long B = hexToDec(hexData.substring(2, 4));
    float val = ((A * 256.0) + B) / 1000.0;
    _data.batteryVoltage = val;
#if DEBUG
    Serial.printf("Volts: %.2f V\n", _data.batteryVoltage);
#endif
}
