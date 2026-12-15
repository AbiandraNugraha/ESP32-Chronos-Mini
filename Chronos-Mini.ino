#include <TFT_eSPI.h>
#include <ChronosESP32.h>

TFT_eSPI tft = TFT_eSPI();
ChronosESP32 watch("Y68 Chronos");

#define BTN 0
enum Page { P_TIME, P_WTHR, P_MSG, P_NAV, P_MUS, P_CAM, P_FIND, P_ALRM, P_INFO, P_CNT };

uint8_t pg = P_TIME, prevPg = 255, thm = 0, subIdx = 0;
uint16_t acc[] = {0x07FF, 0x07E0, 0xF81F, 0xFD20};
uint16_t sec[] = {0xF81F, 0xFFE0, 0x07FF, 0x07E0};

bool lastB = HIGH, longDone = false, finding = false, ringing = false, calling = false, dirty = true;
uint8_t clicks = 0, lastMin = 255;
unsigned long pressT = 0, relT = 0, lastDraw = 0, toastT = 0;
String toast = "", callerName = "";

void msg(String s) { toast = s; toastT = millis() + 1200; dirty = true; }

void onNotif(Notification n) { pg = P_MSG; subIdx = 0; msg("New Message"); }

void onRinger(String caller, bool state) {
  calling = state;
  callerName = caller;
  dirty = true;
}

void onCfg(Config cfg, uint32_t a, uint32_t b) {
  if (cfg == CF_NAV_DATA && a) { pg = P_NAV; dirty = true; }
  if (cfg == CF_FIND) { finding = true; dirty = true; }
  if (cfg == CF_CAMERA || cfg == CF_HR24 || cfg == CF_MUSIC || cfg == CF_WEATHER) dirty = true;
}

void setup() {
  pinMode(BTN, INPUT_PULLUP);
  tft.init();
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);

  watch.setScreen(CS_240x240_130_STF);
  watch.setNotificationCallback(onNotif);
  watch.setRingerCallback(onRinger);
  watch.setConfigurationCallback(onCfg);
  watch.begin();
}

void doSingle() {
  if (finding || ringing || calling) { finding = ringing = calling = false; dirty = true; return; }
  pg = (pg + 1) % P_CNT;
  subIdx = 0;
  dirty = true;
}

void doDouble() {
  subIdx++;
  if (pg == P_MUS) { watch.musicControl(MUSIC_NEXT); msg("Next Track"); }
  dirty = true;
}

void doLong() {
  if (pg == P_TIME) { thm = (thm + 1) % 4; msg("Theme"); }
  else if (pg == P_MSG) { watch.clearNotifications(); subIdx = 0; msg("Cleared"); }
  else if (pg == P_MUS) { watch.musicControl(MUSIC_TOGGLE); msg("Play/Pause"); }
  else if (pg == P_CAM) { msg(watch.capturePhoto() ? "Shutter!" : "Open Camera"); }
  else if (pg == P_FIND) { static bool f = false; f = !f; watch.findPhone(f); msg(f ? "Ringing..." : "Stopped"); }
  dirty = true;
}

void handleBtn() {
  bool b = digitalRead(BTN);
  if (b == LOW && lastB == HIGH) { pressT = millis(); longDone = false; }
  if (b == LOW && !longDone && millis() - pressT >= 600) { doLong(); longDone = true; clicks = 0; }
  if (b == HIGH && lastB == LOW && !longDone && millis() - pressT > 35) { clicks++; relT = millis(); }
  if (clicks > 0 && b == HIGH && millis() - relT > 300) {
    if (clicks == 1) doSingle(); else doDouble();
    clicks = 0;
  }
  lastB = b;
}

void head(const char* t, uint16_t c) {
  tft.setTextDatum(MC_DATUM);
  tft.setTextColor(c, TFT_BLACK);
  tft.drawString(t, 120, 42, 4);
  tft.drawFastHLine(35, 60, 170, 0x39E7);
}

void drawUI() {
  if (pg != prevPg) { tft.fillScreen(TFT_BLACK); prevPg = pg; }
  else tft.fillRect(0, 28, 240, 196, TFT_BLACK);

  // Top Bar: BLE & Phone Battery
  tft.fillRect(0, 0, 240, 27, TFT_BLACK);
  tft.fillCircle(20, 14, 5, watch.isConnected() ? 0x07FF : 0x5AEB);
  tft.setTextDatum(TL_DATUM);
  tft.setTextColor(watch.isConnected() ? 0x07FF : 0x5AEB, TFT_BLACK);
  tft.drawString(watch.isConnected() ? "BLE" : "OFF", 30, 7, 2);

  int bat = constrain(watch.getPhoneBattery(), 0, 100);
  tft.drawRect(184, 7, 34, 14, TFT_WHITE);
  tft.fillRect(218, 10, 3, 8, TFT_WHITE);
  tft.fillRect(186, 9, map(bat, 0, 100, 0, 30), 10, watch.isPhoneCharging() ? 0x07FF : (bat > 20 ? 0x07E0 : 0xF800));

  uint16_t c1 = acc[thm], c2 = sec[thm];
  tft.setTextDatum(MC_DATUM);

  if (finding || ringing || calling) {
    uint16_t bg = calling ? 0x07E0 : (finding ? 0x07FF : 0xF800);
    tft.fillRect(20, 60, 200, 120, bg);
    tft.setTextColor(TFT_BLACK, bg);
    tft.drawString(calling ? "CALLING" : (finding ? "FIND WATCH" : "ALARM!"), 120, 95, 4);
    tft.drawString(calling ? callerName.substring(0, 18) : "Press GPIO 0", 120, 138, 2);
  } 
  else if (pg == P_TIME) {
    tft.drawSmoothArc(120, 120, 114, 108, 215, 325, c1, TFT_BLACK, true);
    tft.drawSmoothArc(120, 120, 114, 108, 35, 145, c2, TFT_BLACK, true);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(watch.getHourZ(), 120, 76, 7);
    tft.setTextColor(c1, TFT_BLACK);
    tft.drawString(watch.getTime("%M"), 120, 134, 7);
    tft.fillRoundRect(42, 174, 156, 24, 12, 0x18E3);
    tft.setTextColor(TFT_WHITE, 0x18E3);
    tft.drawString(watch.getTime("%a %d/%m ") + watch.getAmPmC(true), 120, 186, 2);
    tft.setTextColor(c2, TFT_BLACK);
    tft.drawString(String(watch.getWeatherAt(0).temp) + "C  " + watch.getWeatherCity(), 120, 212, 2);
  }
  else if (pg == P_WTHR) {
    head("WEATHER", 0x07FF);
    int cnt = max(1, watch.getWeatherCount());
    Weather w = watch.getWeatherAt(subIdx % cnt);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(String(w.temp) + " C", 120, 105, 6);
    tft.setTextColor(0xFFE0, TFT_BLACK);
    tft.drawString(watch.getWeatherCity() + " (+" + String(subIdx % cnt) + "d)", 120, 148, 2);
    tft.setTextColor(0xBDF7, TFT_BLACK);
    tft.drawString("H:" + String(w.high) + " L:" + String(w.low) + " UV:" + String(w.uv), 120, 174, 2);
    tft.drawString("2x: Next Day", 120, 204, 2);
  }
  else if (pg == P_MSG) {
    head("MESSAGES", 0xF81F);
    int cnt = watch.getNotificationCount();
    if (cnt > 0) {
      Notification n = watch.getNotificationAt(subIdx % cnt);
      tft.setTextDatum(TL_DATUM);
      tft.setTextColor(0x07FF, TFT_BLACK);
      tft.drawString(n.app + " (" + String((subIdx % cnt) + 1) + "/" + String(cnt) + ")", 18, 70, 2);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.drawString(n.title.substring(0, 22), 18, 92, 2);
      tft.setTextColor(0xBDF7, TFT_BLACK);
      tft.drawString(n.message.substring(0, 24), 18, 118, 2);
      if (n.message.length() > 24) tft.drawString(n.message.substring(24, 48), 18, 138, 2);
      if (n.message.length() > 48) tft.drawString(n.message.substring(48, 72), 18, 158, 2);
      tft.setTextDatum(MC_DATUM);
      tft.drawString("2x:Next  Hold:Clear", 120, 204, 2);
    } else {
      tft.setTextColor(0x7BEF, TFT_BLACK);
      tft.drawString("No Messages", 120, 125, 4);
    }
  }
  else if (pg == P_NAV) {
    head("NAVIGATION", 0x07E0);
    Navigation nav = watch.getNavigation();
    if (nav.active) {
      if (nav.hasIcon) tft.drawBitmap(96, 66, nav.icon, 48, 48, 0x07FF, TFT_BLACK);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.drawString(nav.distance + " | " + nav.eta, 120, 130, 2);
      tft.setTextColor(0xFFE0, TFT_BLACK);
      tft.drawString(nav.directions.substring(0, 24), 120, 155, 2);
      tft.drawString(nav.title.substring(0, 24), 120, 180, 2);
    } else {
      tft.setTextColor(0x7BEF, TFT_BLACK);
      tft.drawString("No Active Route", 120, 125, 2);
    }
  }
  else if (pg == P_MUS) {
    head("MUSIC", 0xFD20);
    MusicInfo m = watch.getMusicInfo();
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(m.title.length() ? m.title.substring(0, 22) : "Not Playing", 120, 95, 2);
    tft.setTextColor(0x07FF, TFT_BLACK);
    tft.drawString(m.artist.substring(0, 22), 120, 120, 2);
    tft.fillRoundRect(55, 145, 130, 34, 17, 0xFD20);
    tft.setTextColor(TFT_BLACK, 0xFD20);
    tft.drawString(m.state == 1 ? "PLAYING" : "PAUSED", 120, 162, 2);
    tft.setTextColor(0xBDF7, TFT_BLACK);
    tft.drawString("Hold:Play/Pause 2x:Next", 120, 204, 2);
  }
  else if (pg == P_CAM) {
    head("CAMERA", 0x07FF);
    tft.drawCircle(120, 122, 38, 0x07FF);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("SNAP", 120, 122, 4);
    tft.setTextColor(0xBDF7, TFT_BLACK);
    tft.drawString(watch.isCameraReady() ? "Hold: Capture" : "Open App Camera", 120, 185, 2);
  }
  else if (pg == P_FIND) {
    head("FIND PHONE", 0xF800);
    tft.drawCircle(120, 122, 38, 0xF800);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("RING", 120, 122, 4);
    tft.setTextColor(0xBDF7, TFT_BLACK);
    tft.drawString("Hold: Ring / Stop", 120, 185, 2);
  }
  else if (pg == P_ALRM) {
    head("ALARMS", 0xFFE0);
    Alarm a = watch.getAlarm(subIdx % 8);
    tft.setTextColor(a.enabled ? 0x07E0 : 0x7BEF, TFT_BLACK);
    char buf[16];
    sprintf(buf, "%02d:%02d %s", a.hour, a.minute, a.enabled ? "ON" : "OFF");
    tft.drawString(buf, 120, 110, 4);
    tft.setTextColor(0xBDF7, TFT_BLACK);
    tft.drawString("Slot " + String((subIdx % 8) + 1) + "/8 (2x: Next)", 120, 165, 2);
  }
  else if (pg == P_INFO) {
    head("INFO & SOS", 0x07E0);
    Contact sos = watch.getSoSContact();
    String qr = watch.getQrAt(subIdx % CS_QR_SIZE);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("MAC: " + watch.getAddress(), 120, 82, 2);
    tft.setTextColor(0xF800, TFT_BLACK);
    tft.drawString("SOS: " + (sos.name.length() ? sos.name : "None"), 120, 110, 2);
    tft.setTextColor(0x07FF, TFT_BLACK);
    tft.drawString("QR" + String((subIdx % CS_QR_SIZE) + 1) + ": " + (qr.length() ? qr.substring(0, 18) : "Empty"), 120, 138, 2);
    tft.setTextColor(0xBDF7, TFT_BLACK);
    tft.drawString("App v" + watch.getAppVersion(), 120, 168, 2);
  }

  // Toast Popup
  if (toast.length() && millis() < toastT) {
    tft.fillRoundRect(40, 102, 160, 34, 8, 0x07E0);
    tft.setTextColor(TFT_BLACK, 0x07E0);
    tft.drawString(toast, 120, 119, 2);
  }

  // Bottom Page Dots
  tft.fillRect(0, 224, 240, 16, TFT_BLACK);
  int sx = 120 - ((P_CNT * 12) / 2) + 6;
  for (int i = 0; i < P_CNT; i++) tft.fillCircle(sx + i * 12, 232, 3, i == pg ? c1 : 0x39E7);
  dirty = false;
}

void loop() {
  watch.loop();
  handleBtn();

  // Trigger alarm screen once per matching minute
  if (watch.getMinute() != lastMin) {
    lastMin = watch.getMinute();
    if (watch.isAnyAlarmActive()) ringing = true;
    dirty = true;
  }

  if (toast.length() && millis() >= toastT) { toast = ""; dirty = true; }
  if (dirty || millis() - lastDraw > 1000) { drawUI(); lastDraw = millis(); }
}
