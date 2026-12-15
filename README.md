# ESP32 Chronos Smartwatch

A dual-touch smartwatch firmware built for ESP32 boards with a 240×240 TFT display, powered by the **ChronosESP32** and **TFT_eSPI** libraries.

## Features

- **Dual-Touch Navigation:** Dedicated capacitive touch inputs for switching screens (`GPIO 33`) and triggering actions/watchfaces (`GPIO 13`).
- **3 Built-In Watchfaces:** Cycle between Classic Digital (with step/HR stats), Bold Cyber Accent, and Minimalist Stacked layouts directly from the home screen.
- **9 Interactive Screens:** Watchface, Notifications, Weather, Music Control, Remote Camera, Turn-by-Turn Navigation, Alarms, Contacts & QRs, and Find Phone.
- **Health Telemetry Simulation:** Responds to Chronos app health sync requests (Steps, Sleep, Heart Rate, SpO2, Blood Pressure, and Temperature) with realistic telemetry.
- **Real-Time Alerts:** Full-screen incoming call banner and visual flash alerts when "Find Watch" is triggered from the smartphone.

## Hardware & Wiring

- **Microcontroller:** ESP32 (configured as `ESP32 Watch` / `CF_ESP32_240x240`)
- **Display:** 240×240 TFT LCD (configured via `TFT_eSPI`)
- **Capacitive Touch Inputs:**
  - **Select / Action Pin (`TOUCH_SELECT_PIN`):** `GPIO 13`
  - **Mode / Screen Pin (`TOUCH_MODE_PIN`):** `GPIO 33`
  - **Touch Threshold:** `30` *(adjust `TOUCH_THRESHOLD` in code depending on wire length and pad size)*

## Dependencies

Install the following libraries via the Arduino Library Manager or PlatformIO:

1. **TFT_eSPI** by Bodmer *(configure your display driver and pins in `User_Setup.h`)*
2. **ChronosESP32** by fbiego

## Touch Controls

| Touch Input | Home Screen (Watchface) | Menu / Function Screens | Incoming Call Overlay |
| :--- | :--- | :--- | :--- |
| **Mode (`GPIO 33`)** | Cycle to next screen | Cycle to next screen | Dismiss call banner |
| **Select (`GPIO 13`)** | Cycle between 3 watchfaces | **Notifications:** Next message<br>**Music:** Trigger & cycle action (`Play/Pause`, `Next`, `Prev`, `Vol+`, `Vol-`)<br>**Camera:** Capture photo<br>**Contacts & QRs:** Next contact / QR slot<br>**Find Phone:** Toggle phone ring<br>**Weather / Nav / Alarms:** Return to watchface | Dismiss call banner |

## Screens Overview

1. **Watchface (`SCR_WATCHFACE`):** Displays time, date, and dynamic widgets across 3 selectable styles.
2. **Notifications (`SCR_NOTIFICATIONS`):** Auto-opens on new alerts; displays app source, timestamp, title, and message body.
3. **Weather (`SCR_WEATHER`):** Shows synced city name, current temperature, and daily High/Low.
4. **Music Control (`SCR_MUSIC`):** Displays current track title and artist with 5 media control commands.
5. **Remote Camera (`SCR_CAMERA`):** Shows camera readiness status and triggers the smartphone shutter.
6. **Navigation (`SCR_NAVIGATION`):** Renders a 48×48 turn-by-turn direction icon, distance, ETA, and street instructions.
7. **Alarms (`SCR_ALARMS`):** Lists the first 5 synced alarm slots with time and `[ON]`/`[OFF]` status.
8. **Contacts & QRs (`SCR_CONTACTS_QR`):** Browse synced phone contacts and stored QR code slots.
9. **Find Phone (`SCR_FIND_PHONE`):** Rings the paired smartphone to help locate it.

## Getting Started

1. Configure your 240×240 display pinout in the `TFT_eSPI` library setup file.
2. Connect touch pads or wires to **GPIO 13** and **GPIO 33** (calibrate `TOUCH_THRESHOLD` if needed).
3. Flash the sketch to your ESP32 board.
4. Open the **Chronos** app on your smartphone, pair with **`ESP32 Watch`**, and sync your data.
