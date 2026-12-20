#pragma once
TFT_eSPI panel;
constexpr uint16_t ink = 0x0842, aqua = 0x66F9, slate = 0x9D17, snow = 0xF7BE, bar = 0x21A6;
void brightness(unsigned value) { analogWrite(5, 1023 - (min(value, 100U) * 1023 / 100)); }
void panelBegin() {
  pinMode(5, OUTPUT);
  digitalWrite(5, HIGH);
  analogWriteRange(1023);
  analogWriteFreq(1000);
  panel.init();
  panel.setRotation(0);
  panel.fillScreen(ink);
  panel.setTextDatum(MC_DATUM);
  brightness(60);
}
void label(String s, int y, uint16_t color = aqua, uint8_t font = 2) {
  while (s.length() && panel.textWidth(s, font) > 226) s.remove(s.length() - 1);
  panel.setTextColor(color, ink);
  panel.drawString(s, 120, y, font);
}
void setupScreen() {
  panel.fillScreen(ink);
  brightness(65);
  label(recovery ? "Cove recovery" : "Set up Cove", 26, snow, 4);
  label("Join Wi-Fi", 62, slate);
  label(device + (recovery ? "-Rescue" : ""), 85, snow, recovery ? 2 : 4);
  label("Wi-Fi and web key", 119, slate);
  label(prefs.key, 145, aqua, panel.textWidth(prefs.key, 4) > 222 ? 2 : 4);
  panel.drawFastHLine(18, 175, 204, bar);
  label("http://192.168.4.1", 202, snow);
}
void progressScreen(bool stock) {
  panel.fillScreen(ink);
  brightness(65);
  label(stock ? "Restore SD Pro" : "Update Cove", 69, snow, 4);
  panel.fillRoundRect(20, 116, 200, 7, 3, bar);
  label("Keep power connected", 161, slate);
}
void drawClock(bool force) {
  static int lastMinute = -1;
  static String lastLine, lastAddress;
  time_t now = time(nullptr);
  tm t{};
  localtime_r(&now, &t);
  bool valid = now > 1700000000;
  int minute = valid ? t.tm_yday * 1440 + t.tm_hour * 60 + t.tm_min : -2;
  if (force) {
    panel.fillScreen(ink);
    brightness(prefs.brightness);
  }
  if (!prefs.face && (force || minute != lastMinute)) {
    lastMinute = minute;
    char date[30], clock[16];
    strftime(date, sizeof date, "%a, %b %e", &t);
    strftime(clock, sizeof clock, prefs.hour24 ? "%H:%M" : "%I:%M", &t);
    panel.fillRect(0, 0, 240, 130, ink);
    label(valid ? date : "Waiting for time", 26, aqua, 4);
    if (valid) {
      label(clock, 85, snow, 7);
      if (!prefs.hour24) label(t.tm_hour < 12 ? "AM" : "PM", 124, slate);
    } else
      label("Syncing", 86, snow, 4);
  }
  String line =
      message.length()
          ? message
          : (prefs.broker[0] ? (mqtt.connected() ? "Home Assistant" : "MQTT offline") : "Cove");
  if (force || line != lastLine) {
    lastLine = line;
    panel.fillRect(0, 137, 240, 66, ink);
    if (prefs.face == 1) {
      panel.fillRect(0, 0, 240, 205, ink);
      label("Home Assistant", 28, aqua, 4);
      if (line.length() <= 22) {
        label(line, 106, snow,
              panel.textWidth(line, 4) <= 222   ? 4
              : panel.textWidth(line, 2) <= 222 ? 2
                                                : 1);
      } else {
        panel.setTextSize(2);
        for (int row = 0; row < 3; row++) {
          String part = line.substring(row * 16, row * 16 + 16);
          if (part.length()) label(part, 80 + row * 32, snow, 1);
        }
        panel.setTextSize(1);
      }
    } else {
      panel.drawFastHLine(30, 146, 180, bar);
      if (line.length() <= 22)
        label(line, 176, snow,
              panel.textWidth(line, 4) < 225   ? 4
              : panel.textWidth(line, 2) < 225 ? 2
                                               : 1);
      else {
        label(line.substring(0, 22), 169, snow, 1);
        label(line.substring(22), 187, snow, 1);
      }
    }
  }
  String address = WiFi.localIP().toString();
  if (force || address != lastAddress) {
    lastAddress = address;
    panel.fillRect(0, 205, 240, 35, ink);
    label(address, 220, slate);
  }
  if (!prefs.face && valid) {
    panel.fillRect(20, 145, 200, 3, bar);
    panel.fillRect(20, 145, (t.tm_sec + 1) * 200 / 60, 3, aqua);
  }
}
