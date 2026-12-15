#include <TFT_eSPI.h>
#include <ChronosESP32.h>

// Touch Pin Definitions
#define TOUCH_SELECT_PIN 13 // Changes watchfaces on home; acts as Select/Confirm/OK in menus
#define TOUCH_MODE_PIN   33 // Cycles through watch functions/screens

// Adjust threshold based on your wire length/pad size (lower value = touched on standard ESP32)
#define TOUCH_THRESHOLD  30 

TFT_eSPI tft = TFT_eSPI();
ChronosESP32 watch("ESP32 Watch", CF_ESP32_240x240);

// Screen / Menu States
enum ScreenMode {
  SCR_WATCHFACE = 0,
  SCR_NOTIFICATIONS,
  SCR_WEATHER,
  SCR_MUSIC,
  SCR_CAMERA,
  SCR_NAVIGATION,
  SCR_ALARMS,
  SCR_CONTACTS_QR,
  SCR_FIND_PHONE,
  SCR_COUNT
};

int currentScreen = SCR_WATCHFACE;
int currentWatchface = 0;
const int TOTAL_WATCHFACES = 3;

// Sub-menu / Action Indices
int notifIndex = 0;
int musicActionIndex = 0; // 0: Play/Pause, 1: Next, 2: Prev, 3: Vol+, 4: Vol-
int contactQrIndex = 0;
bool findPhoneActive = false;

// Incoming Call Overlay State
bool incomingCall = false;
String callerName = "";

// Fake Health & Sensor Data
uint32_t fakeSteps = 4250;
uint32_t fakeCalories = 185;
uint8_t fakeHR = 72;
uint8_t fakeSpO2 = 98;
uint8_t fakeSys = 118;
uint8_t fakeDia = 76;
float fakeTemp = 36.6;

// Timing & Debounce
unsigned long lastTouchTime = 0;
const unsigned long DEBOUNCE_DELAY = 250;
unsigned long lastDrawTime = 0;
unsigned long lastFakeSensorUpdate = 0;
bool needsRedraw = true;

// --- Chronos Callbacks ---

void connectionCallback(bool state) {
  needsRedraw = true;
}

void notificationCallback(Notification notification) {
  notifIndex = 0;
  currentScreen = SCR_NOTIFICATIONS;
  needsRedraw = true;
}

void ringerCallback(String caller, bool state) {
  incomingCall = state;
  callerName = caller;
  needsRedraw = true;
}

void configCallback(Config config, uint32_t a, uint32_t b) {
  if (config == CF_FIND) {
    // Visual flash when "Find Watch" is triggered from the phone
    tft.fillScreen(TFT_WHITE);
    delay(150);
  }
  needsRedraw = true;
}

void healthRequestCallback(HealthRequest request, bool state) {
  // Generate slight natural variations for fake telemetry
  fakeHR = random(68, 88);
  fakeSpO2 = random(97, 100);
  fakeSys = random(114, 124);
  fakeDia = random(74, 82);
  fakeTemp = 36.5 + (random(0, 6) / 10.0);

  DateTime now;
  now.second = watch.getSecond();
  now.minute = watch.getMinute();
  now.hour   = watch.getHour(true);
  now.day    = watch.getDay();
  now.month  = watch.getMonth() + 1;
  now.year   = watch.getYear();

  switch (request) {
    case HR_STEPS_RECORDS:
      watch.sendStepsRecord(fakeSteps, fakeCalories, now, fakeHR, fakeSpO2, fakeSys, fakeDia);
      break;
    case HR_SLEEP_RECORDS:
      watch.sendSleepRecord(420, SLEEP_DEEP, now); // Sends 7 hours fake sleep
      break;
    case HR_HEART_RATE_MEASURE:
      if (state) {
        watch.sendRealtimeHeartRate(fakeHR);
        watch.sendHeartRateRecord(fakeHR, now);
      }
      break;
    case HR_BLOOD_OXYGEN_MEASURE:
      if (state) {
        watch.sendRealtimeBloodOxygen(fakeSpO2);
        watch.sendBloodOxygenRecord(fakeSpO2, now);
      }
      break;
    case HR_BLOOD_PRESSURE_MEASURE:
      if (state) {
        watch.sendRealtimeBloodPressure(fakeSys, fakeDia);
        watch.sendBloodPressureRecord(fakeSys, fakeDia, now);
      }
      break;
    case HR_MEASURE_ALL:
      if (state) {
        watch.sendRealtimeHealthData(fakeHR, fakeSpO2, fakeSys, fakeDia);
        watch.sendTemperatureRecord(fakeTemp, now);
      }
      break;
  }
}

// --- Setup & Loop ---

void setup() {
  Serial.begin(115200);

  tft.init();
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);

  // Register Chronos callbacks before begin()
  watch.setConnectionCallback(connectionCallback);
  watch.setNotificationCallback(notificationCallback);
  watch.setRingerCallback(ringerCallback);
  watch.setConfigurationCallback(configCallback);
  watch.setHealthRequestCallback(healthRequestCallback);

  watch.begin();
  watch.setBattery(85, false); // Fake 85% watch battery
}

void loop() {
  watch.loop();
  handleTouchInputs();

  // Periodically increment fake steps & sync realtime step counter
  if (millis() - lastFakeSensorUpdate > 15000) {
    lastFakeSensorUpdate = millis();
    fakeSteps += random(5, 20);
    fakeCalories = fakeSteps / 22;
    if (watch.isConnected()) {
      watch.sendRealtimeSteps(fakeSteps, fakeCalories);
    }
    if (currentScreen == SCR_WATCHFACE) needsRedraw = true;
  }

  // Refresh clock display every second on Watchface
  if (currentScreen == SCR_WATCHFACE && millis() - lastDrawTime >= 1000) {
    needsRedraw = true;
  }

  if (needsRedraw) {
    drawUI();
    needsRedraw = false;
    lastDrawTime = millis();
  }
}

// --- Touch Input Logic ---

void handleTouchInputs() {
  if (millis() - lastTouchTime < DEBOUNCE_DELAY) return;

  bool selectTouched = touchRead(TOUCH_SELECT_PIN) < TOUCH_THRESHOLD;
  bool modeTouched   = touchRead(TOUCH_MODE_PIN) < TOUCH_THRESHOLD;

  if (!selectTouched && !modeTouched) return;
  lastTouchTime = millis();

  // Dismiss incoming call overlay on any touch
  if (incomingCall) {
    incomingCall = false;
    needsRedraw = true;
    return;
  }

  // MODE KEY (Pin 33): Switch between watch functions
  if (modeTouched) {
    currentScreen = (currentScreen + 1) % SCR_COUNT;
    needsRedraw = true;
    return;
  }

  // SELECT KEY (Pin 13): Context-sensitive action
  if (selectTouched) {
    if (currentScreen == SCR_WATCHFACE) {
      // On watchface: cycle saved watchfaces
      currentWatchface = (currentWatchface + 1) % TOTAL_WATCHFACES;
    } else {
      // Inside functions: act as Select / Confirm / OK
      executeFunctionSelect();
    }
    needsRedraw = true;
  }
}

void executeFunctionSelect() {
  switch (currentScreen) {
    case SCR_NOTIFICATIONS:
      if (watch.getNotificationCount() > 0) {
        notifIndex = (notifIndex + 1) % watch.getNotificationCount();
      }
      break;

    case SCR_MUSIC:
      if (musicActionIndex == 0) watch.musicControl(MUSIC_TOGGLE);
      else if (musicActionIndex == 1) watch.musicControl(MUSIC_NEXT);
      else if (musicActionIndex == 2) watch.musicControl(MUSIC_PREVIOUS);
      else if (musicActionIndex == 3) watch.musicControl(VOLUME_UP);
      else if (musicActionIndex == 4) watch.musicControl(VOLUME_DOWN);
      musicActionIndex = (musicActionIndex + 1) % 5;
      break;

    case SCR_CAMERA:
      watch.capturePhoto();
      break;

    case SCR_CONTACTS_QR:
      contactQrIndex++;
      break;

    case SCR_FIND_PHONE:
      findPhoneActive = !findPhoneActive;
      watch.findPhone(findPhoneActive);
      break;

    default:
      // Return to watchface on OK for info-only screens (Weather, Nav, Alarms)
      currentScreen = SCR_WATCHFACE;
      break;
  }
}

// --- UI Rendering ---

void drawTopStatusBar() {
  tft.fillRect(0, 0, 240, 22, TFT_NAVY);
  tft.setTextSize(1);
  tft.setTextColor(watch.isConnected() ? TFT_GREEN : TFT_RED, TFT_NAVY);
  tft.setCursor(8, 7);
  tft.print(watch.isConnected() ? "BLE: ON" : "BLE: OFF");

  tft.setTextColor(TFT_WHITE, TFT_NAVY);
  tft.setCursor(135, 7);
  tft.printf("Ph:%d%% %s", watch.getPhoneBattery(), watch.isPhoneCharging() ? "+" : "");
}

void drawUI() {
  tft.fillScreen(TFT_BLACK);

  if (incomingCall) {
    tft.fillScreen(TFT_MAROON);
    tft.setTextColor(TFT_WHITE);
    tft.setTextSize(2);
    tft.setCursor(30, 70);
    tft.println("INCOMING CALL");
    tft.setCursor(30, 110);
    tft.println(callerName);
    tft.setTextSize(1);
    tft.setCursor(45, 180);
    tft.println("Touch any key to dismiss");
    return;
  }

  drawTopStatusBar();
  tft.setTextColor(TFT_WHITE, TFT_BLACK);

  switch (currentScreen) {
    case SCR_WATCHFACE:
      drawWatchface(currentWatchface);
      break;

    case SCR_NOTIFICATIONS: {
      tft.setTextSize(2);
      tft.setCursor(10, 32);
      int count = watch.getNotificationCount();
      tft.printf("Notifs (%d)", count);
      if (count == 0) {
        tft.setCursor(10, 100);
        tft.println("No notifications");
      } else {
        Notification &n = watch.getNotificationAt(notifIndex);
        tft.setTextSize(1);
        tft.setCursor(10, 60);
        tft.setTextColor(TFT_CYAN);
        tft.printf("[%d/%d] %s (%s)\n", notifIndex + 1, count, n.app.c_str(), n.time.c_str());
        tft.setTextColor(TFT_YELLOW);
        tft.setCursor(10, 80);
        tft.println(n.title);
        tft.setTextColor(TFT_WHITE);
        tft.setCursor(10, 100);
        tft.println(n.message);
        tft.setCursor(10, 215);
        tft.setTextColor(TFT_GREEN);
        tft.print("[SELECT: Next Notif]");
      }
      break;
    }

    case SCR_WEATHER: {
      tft.setTextSize(2);
      tft.setCursor(10, 32);
      tft.println("Weather");
      if (watch.getWeatherCount() > 0) {
        Weather &w = watch.getWeatherAt(0);
        tft.setCursor(10, 70);
        tft.println(watch.getWeatherCity());
        tft.setTextSize(3);
        tft.setCursor(10, 105);
        tft.printf("%d C\n", w.temp);
        tft.setTextSize(2);
        tft.setCursor(10, 145);
        tft.printf("H:%dC  L:%dC\n", w.high, w.low);
      } else {
        tft.setCursor(10, 90);
        tft.println("Waiting for sync...");
      }
      break;
    }

    case SCR_MUSIC: {
      MusicInfo &m = watch.getMusicInfo();
      const char* actions[] = {"Play/Pause", "Next Track", "Prev Track", "Volume +", "Volume -"};
      tft.setTextSize(2);
      tft.setCursor(10, 32);
      tft.println("Music Control");
      tft.setTextSize(1);
      tft.setCursor(10, 70);
      tft.setTextColor(TFT_CYAN);
      tft.println(m.title.length() ? m.title : "No Track Info");
      tft.setCursor(10, 90);
      tft.setTextColor(TFT_LIGHTGREY);
      tft.println(m.artist);

      tft.setTextSize(2);
      tft.setTextColor(TFT_YELLOW);
      tft.setCursor(10, 140);
      tft.printf("> %s", actions[musicActionIndex]);
      tft.setTextSize(1);
      tft.setTextColor(TFT_GREEN);
      tft.setCursor(10, 215);
tft.print("[SELECT: Trigger & Cycle]");
break;
}
case SCR_CAMERA:
tft.setTextSize(2);
tft.setCursor(10, 32);
tft.println("Remote Camera");
tft.setCursor(10, 95);
tft.setTextColor(watch.isCameraReady() ? TFT_GREEN : TFT_ORANGE);
tft.println(watch.isCameraReady() ? "Camera Ready!" : "Open App Camera");
tft.setTextSize(1);
tft.setTextColor(TFT_WHITE);
tft.setCursor(10, 215);
tft.print("[SELECT: Capture Photo]");
break;
case SCR_NAVIGATION: {
Navigation &nav = watch.getNavigation();
tft.setTextSize(2);
tft.setCursor(10, 32);
tft.println("Navigation");
if (!nav.active) {
tft.setCursor(10, 95);
tft.println("No active route");
} else {
// Draw 48x48 1-bit Turn Icon
for (int y = 0; y < 48; y++) {
for (int x = 0; x < 48; x++) {
int byteIndex = (y * 48 + x) / 8;
int bitPos = 7 - (x % 8);
bool px = (nav.icon[byteIndex] >> bitPos) & 0x01;
tft.drawPixel(10 + x, 65 + y, px ? TFT_CYAN : TFT_BLACK);
}
}
tft.setCursor(70, 75);
tft.println(nav.distance);
tft.setTextSize(1);
tft.setCursor(70, 100);
tft.println(nav.eta);
tft.setCursor(10, 130);
tft.println(nav.directions);
}
break;
}
case SCR_ALARMS: {
tft.setTextSize(2);
tft.setCursor(10, 32);
tft.println("Alarms");
tft.setTextSize(1);
for (int i = 0; i < 5; i++) {
Alarm &al = watch.getAlarm(i);
tft.setCursor(10, 65 + (i * 24));
tft.printf("Alarm %d: %02d:%02d [%s]", i + 1, al.hour, al.minute, al.enabled ? "ON" : "OFF");
}
break;
}
case SCR_CONTACTS_QR: {
tft.setTextSize(2);
tft.setCursor(10, 32);
tft.println("Contacts & QRs");
int cCount = watch.getContactCount();
tft.setTextSize(1);
if (cCount > 0) {
Contact &c = watch.getContact(contactQrIndex % cCount);
tft.setCursor(10, 70);
tft.printf("Contact (%d/%d): %s\n", (contactQrIndex % cCount) + 1, cCount, c.name.c_str());
tft.setCursor(10, 90);
tft.println(c.number);
} else {
tft.setCursor(10, 70);
tft.println("No contacts synced");
}
String qr = watch.getQrAt(contactQrIndex % CS_QR_SIZE);
tft.setCursor(10, 130);
tft.setTextColor(TFT_CYAN);
tft.printf("QR Slot %d: %s", (contactQrIndex % CS_QR_SIZE) + 1, qr.length() ? qr.c_str() : "Empty");
tft.setTextColor(TFT_GREEN);
tft.setCursor(10, 215);
tft.print("[SELECT: Next Item]");
break;
}
case SCR_FIND_PHONE:
tft.setTextSize(2);
tft.setCursor(10, 32);
tft.println("Find Phone");
tft.setCursor(10, 100);
tft.setTextColor(findPhoneActive ? TFT_RED : TFT_WHITE);
tft.println(findPhoneActive ? "RINGING PHONE..." : "Status: Idle");
tft.setTextSize(1);
tft.setTextColor(TFT_GREEN);
tft.setCursor(10, 215);
tft.print("[SELECT: Toggle Ring]");
break;
}
}
void drawWatchface(int style) {
String timeStr = watch.getHourZ() + watch.getTime(":%M");
String secStr  = watch.getTime(":%S ") + watch.getAmPmC();
String dateStr = watch.getTime("%a, %d %b %Y");
if (style == 0) {
// Face 1: Classic Digital + Fake Stats
tft.setTextSize(5);
tft.setTextColor(TFT_WHITE);
tft.setCursor(25, 65);
tft.print(timeStr);
tft.setTextSize(2);
tft.setTextColor(TFT_CYAN);
tft.setCursor(175, 85);
tft.print(secStr);
tft.setTextColor(TFT_LIGHTGREY);
tft.setCursor(35, 125);
tft.print(dateStr);
tft.drawFastHLine(15, 155, 210, TFT_DARKGREY);
tft.setTextSize(1);
tft.setTextColor(TFT_GREEN);
tft.setCursor(20, 170);
tft.printf("Steps: %lu  |  Kcal: %lu", fakeSteps, fakeCalories);
tft.setTextColor(TFT_PINK);
tft.setCursor(20, 190);
tft.printf("HR: %d bpm  |  SpO2: %d%%", fakeHR, fakeSpO2);
}
else if (style == 1) {
// Face 2: Bold Cyber Accent
tft.drawRoundRect(10, 35, 220, 175, 12, TFT_MAGENTA);
tft.setTextSize(5);
tft.setTextColor(TFT_YELLOW);
tft.setCursor(30, 60);
tft.print(timeStr);
tft.setTextSize(2);
tft.setTextColor(TFT_WHITE);
tft.setCursor(30, 120);
tft.print(dateStr);
if (watch.getWeatherCount() > 0) {
tft.setTextColor(TFT_CYAN);
tft.setCursor(30, 155);
tft.printf("%s: %dC", watch.getWeatherCity().c_str(), watch.getWeatherAt(0).temp);
}
}
else {
// Face 3: Minimalist Large Stacked
tft.setTextSize(6);
tft.setTextColor(TFT_GREENYELLOW);
tft.setCursor(65, 45);
tft.print(watch.getHourZ());
tft.setTextColor(TFT_WHITE);
tft.setCursor(65, 105);
tft.print(watch.getTime("%M"));
tft.setTextSize(2);
tft.setTextColor(TFT_ORANGE);
tft.setCursor(40, 175);
tft.print(dateStr);
}
tft.setTextSize(1);
tft.setTextColor(TFT_DARKGREY);
tft.setCursor(15, 222);
tft.printf("Face %d/3 (T13:Face | T33:Menu)", style + 1);
}
