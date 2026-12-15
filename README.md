Y68 Chronos ESP32 Mini Watch

A lightweight, single-button smartwatch firmware built for ESP32 boards with a 240×240 TFT display, powered by the ChronosESP32 and TFT_eSPI libraries.

Features

• Real-Time Sync: Automatically syncs time, date, weather forecasts, notifications, and phone battery status over Bluetooth Low Energy (BLE) using the Chronos companion app.
• 9 Interactive Screens: Navigate through Time, Weather, Messages, Turn-by-Turn Navigation, Music Control, Remote Camera Shutter, Find Phone, Alarms, and Device/SOS Info.
• Instant Alerts: Full-screen popups for incoming phone calls, active alarms, and "Find Watch" triggers.
• Customizable Themes: Cycle between 4 built-in accent color palettes directly from the watch face.
• Single-Button UI: Full navigation and contextual actions controlled via a single push button (GPIO 0).

Hardware & Wiring

• Microcontroller: ESP32 (configured with BLE device name Y68 Chronos)
• Display: 240×240 ST7789 TFT LCD (configured via TFT_eSPI)
• Input: Momentary push button connected to GPIO 0 (uses internal pull-up; active LOW)

Dependencies

Install the following libraries via the Arduino Library Manager or PlatformIO:
1. TFT_eSPI by Bodmer (configure your display driver and pins in User_Setup.h)
2. ChronosESP32 by fbiego

Button Controls

All interactions rely on three gestures using the button on GPIO 0:

Gesture	Global / Default Action	Screen-Specific Actions
Single Click
	Cycle to the next screen (or dismiss incoming call/alarm alerts)	—
Double Click
	Cycle through sub-items (Weather days, Messages, Alarms, QR codes)	Music: Next Track
Long Press (≥ 600ms)
	—	Time: Switch color theme (4 presets)
Messages: Clear all notifications
Music: Play / Pause
Camera: Capture photo
Find Phone: Toggle phone ring


Screens Overview

1. Time (P_TIME): Digital clock with AM/PM, date pill, local temperature, and dual-arc accent rings.
2. Weather (P_WTHR): Current temperature, city name, daily High/Low, UV index, and multi-day forecast cycling.
3. Messages (P_MSG): Displays app name, sender title, and message body preview with notification cycling.
4. Navigation (P_NAV): Auto-switches when navigation starts on the phone; displays turn icon, distance, ETA, and street instructions.
5. Music (P_MUS): Shows current track title, artist, playback status (PLAYING / PAUSED), and media controls.
6. Camera (P_CAM): Remote shutter trigger when the Chronos app camera is open.
7. Find Phone (P_FIND): Triggers an audible ring on the connected smartphone.
8. Alarms (P_ALRM): View all 8 synced alarm slots and their ON/OFF status.
9. Info & SOS (P_INFO): Displays the watch MAC address, configured SOS contact, saved QR labels, and companion app version.

Getting Started

1. Configure your 240×240 display pinout in the TFT_eSPI library setup file.
2. Flash the sketch to your ESP32 board.
3. Open the Chronos app on your smartphone, scan for Y68 Chronos, and pair to sync time and data.
