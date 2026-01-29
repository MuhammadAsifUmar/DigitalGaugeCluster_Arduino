# Digital Gauge Cluster - Phase 1 Documentation

## 1. Project Overview
This firmware powers an **ESP32-based Digital Gauge Cluster**. It retrieves real-time vehicle data (RPM, Speed, Coolant Temp, Voltage) from an OBD-II port using a **SparkFun STN1110 (ELM327 compatible)** UART module and displays it on a TFT screen.

### Key Features
- **Real-time Monitoring**: Fast RPM updates (~20Hz).
- **Robust Connection**: Handles connection loss and recovery automatically.
- **Smooth Display**: Updates only changed pixels to prevent flickering.
- **GM Enhanced Support**: specifically supports GM Coolant PID (221173).

---

## 2. Hardware Setup

### Components
1.  **ESP32 Development Board** (e.g., ESP32-WROOM-32 DevKit V1).
2.  **SparkFun STN1110** or compatible ELM327 UART Adapter.
3.  **TFT Display** (Supported by `TFT_eSPI` library, e.g., ILI9341, ST7789).

### Wiring Diagram
| ESP32 Pin | STN1110 Pin | Function |
| :--- | :--- | :--- |
| **GPIO 16 (RX2)** | TX | UART Receive (Data from Car) |
| **GPIO 17 (TX2)** | RX | UART Transmit (Commands to Car) |
| **GND** | GND | Common Ground |
| **VIN / 3V3** | VCC | Power Supply |

> **⚠️ CRITICAL**: You MUST connect the secure Ground (GND) between the ESP32, the Display, and the STN1110/OBD2 adapter.

---

## 3. Software Installation (Arduino IDE)

This project has been formatted for the **Arduino IDE**.

### Step 1: Install ESP32 Board Manager
1.  Open Arduino IDE.
2.  Go to **File** -> **Preferences**.
3.  In "Additional Boards Manager URLs", add:
    `https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json`
4.  Go to **Tools** -> **Board** -> **Boards Manager**.
5.  Search for **ESP32** by Espressif and install it.

### Step 2: Install Libraries
1.  Go to **Tools** -> **Manage Libraries**.
2.  Search for and install:
    - `TFT_eSPI` by Bodmer

### Step 3: Configure the Display Driver (Crucial Step!)
The `TFT_eSPI` library requires you to edit a configuration file to match your specific display screen.
1.  Navigate to your Arduino libraries folder (usually `Documents/Arduino/libraries/TFT_eSPI`).
2.  Open `User_Setup.h` in a text editor.
3.  **Uncomment** the driver line for your display (e.g., `#define ILI9341_DRIVER`).
4.  **Define** the pins you used for the display (CS, DC, RST, MOSI, SCLK).
    - Example:
      ```c
      #define TFT_CS   5
      #define TFT_DC   2
      #define TFT_RST  4
      ```
5.  Save the file.

---

## 4. Uploading the Code

1.  Open the folder `DigitalGaugeCluster_Arduino` provided in the delivery.
2.  Double-click `DigitalGaugeCluster_Arduino.ino`.
3.  The IDE will open with tabs for `Display.cpp`, `OBD2.cpp`, etc.
4.  Connect your ESP32 via USB.
5.  Select your Board: **Tools** -> **Board** -> **DOIT ESP32 DEVKIT V1**.
6.  Select your Port: **Tools** -> **Port** -> (Select COM port).
7.  Click **Upload** (Right Arrow Icon).

---

## 5. Usage & Testing

### Bench Testing (No Car)
1.  Open **Tools** -> **Serial Monitor**.
2.  Set baud rate to **115200**.
3.  You will see logs like:
    ```
    Starting Digital Gauge Cluster Firmware...
    OBD2: Sending ATZ
    OBD2: Sending ATE0
    ...
    ```
4.  If no ODB2 adapter is connected, it will retry connection.

### In-Vehicle
1.  Plug the device into the OBD-II port.
2.  Turn the ignition key into **ON** position.
3.  The screen should initialize.
4.  Within a few seconds, the logs (if viewing serial) should show "Initialization complete" and gauges should start moving.

---

## 6. Code Structure

- **`DigitalGaugeCluster_Arduino.ino`**: Main setup and loop. Initializes objects.
- **`OBD2.cpp/h`**: The "Engine".
    - `processInit()`: Sends ATZ, ATE0, ATH1 commands.
    - `processPolling()`: Asks for RPM (fast) and Temp/Volts (slow).
    - `parseResponse()`: robustly extracts hex values.
- **`Display.cpp/h`**: The "Canvas".
    - Uses `TFT_eSPI` for hardware acceleration.
    - `update()`: Checks if values changed before drawing to save time/flickering.
