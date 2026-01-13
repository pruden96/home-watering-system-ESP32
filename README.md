# Smart Irrigation Firmware

Firmware designed for the ESP32 microcontroller within the Smart Irrigation System. This component handles the direct actuation of physical hardware (valves/relays) and exposes a lightweight HTTP server to receive commands from the central backend.

## Project Ecosystem

This repository acts as the hardware control layer. The complete system consists of three distinct parts:

-   **Firmware (This Repo):** C++ code running on ESP32 for physical IO control.
-   **Backend:** Node.js server that sends commands to this device (hosted on Raspberry Pi) [https://github.com/pruden96/home-watering-system-backend].
-   **Frontend:** Web interface for user interaction [https://github.com/pruden96/home-watering-system-frontend].

## Features

-   **WiFi Connectivity:** Auto-connects to the home network on boot.
-   **HTTP Server:** Listens for incoming REST requests to trigger irrigation zones.
-   **GPIO Control:** Manages digital outputs to control relay modules for solenoid valves.
-   **Status Reporting:** Provides endpoints to query the current status of the device.

## Hardware Requirements

-   **Microcontroller:** ESP32 DevKit V1 (or compatible)
-   **Actuators:** 5V Relay Module (Active Low)
-   **Power Supply:** 5V/USB for ESP32, separate power source for valves if necessary.
-   **Valves:** Solenoid valves (12V/24V/110V/220V).

## Dependencies

This project is built using the Arduino Framework. Ensure the following libraries are installed in your IDE:

-   **WiFi.h** (Native to ESP32 core)
-   **WebServer.h** (Native to ESP32 core)
-   **ArduinoJson** (Optional, if JSON parsing is required for payloads)

### Network Settings

```cpp
// Update these variables with your network credentials
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
```
