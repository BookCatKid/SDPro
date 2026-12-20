#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <TFT_eSPI.h>
#include <PubSubClient.h>
#include <time.h>
#include <TZ.h>
#include "preferences.h"
#include "portal.h"

ESP8266WebServer web(80);
WiFiClient tcp;
PubSubClient mqtt(tcp);
String device, topic, message;
uint32_t rebootAt = 0, attemptAt = 0, lastConnect = 0;
bool recovery = false, ap = false, online = false, dirty = true, stable = false;
const char* adminKey() { return prefs.key; }
bool authorized() { return web.header("X-Cove-Key") == adminKey(); }
bool permit() {
  if (authorized() && !rebootAt) return true;
  web.send(403, "text/plain", "Check the key on the device.");
  return false;
}
void mqttOffline() {
  mqtt.publish((topic + "/available").c_str(), "offline", true);
  mqtt.disconnect();
}
#include "panel.h"
#include "upgrades.h"

void setClock() {
  const char* const zones[] = {TZ_America_Los_Angeles, TZ_America_Denver, TZ_America_Chicago,
                               TZ_America_New_York, TZ_Etc_UTC};
  configTime(zones[prefs.zone], "time.cloudflare.com", "pool.ntp.org", "time.google.com");
}
String quoted(const char* s) {
  String v = "\"";
  for (; *s; s++) {
    if (*s == '"' || *s == '\\') v += '\\';
    if (uint8_t(*s) >= 32) v += *s;
  }
  return v + "\"";
}
template <size_t N>
bool copyField(char (&dest)[N], const char* name) {
  String s = web.arg(name);
  if (s.length() >= N) return false;
  memset(dest, 0, N);
  s.toCharArray(dest, N);
  return true;
}
void status() {
  if (!permit()) return;
  const String m = recovery           ? "Recovery"
                   : ap               ? "Setup"
                   : mqtt.connected() ? "MQTT online"
                                      : "Wi-Fi";
  String s = "{\"device\":" + quoted(device.c_str()) + ",\"mode\":" + quoted(m.c_str()) +
             ",\"ip\":\"" + (ap ? WiFi.softAPIP() : WiFi.localIP()).toString() +
             "\",\"face\":" + String(prefs.face) + ",\"brightness\":" + String(prefs.brightness) +
             ",\"zone\":" + String(prefs.zone) + ",\"hours\":" + String(prefs.hour24) +
             ",\"broker\":" + quoted(prefs.broker) + ",\"port\":" + String(prefs.port) +
             ",\"user\":" + quoted(prefs.user) + ",\"ssid\":" + quoted(prefs.ssid) + "}";
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json", s);
}
void changeSettings() {
  if (!permit()) return;
  Preferences p = prefs;
  bool ok = false;
  if (web.uri() == "/wifi") {
    ok = copyField(p.ssid, "ssid") && copyField(p.pass, "password") && p.ssid[0] &&
         strlen(p.pass) >= 8 && strlen(p.pass) <= 63;
  } else if (web.uri() == "/mqtt") {
    IPAddress address;
    long port = web.arg("port").toInt();
    ok = copyField(p.broker, "broker") && copyField(p.user, "user") &&
         copyField(p.secret, "secret") && (!p.broker[0] || address.fromString(p.broker)) &&
         port > 0 && port <= 65535;
    p.port = port;
    if (!p.broker[0]) {
      memset(p.user, 0, sizeof p.user);
      memset(p.secret, 0, sizeof p.secret);
    }
  } else if (web.uri() == "/face") {
    long zone = web.arg("zone").toInt(), b = web.arg("brightness").toInt();
    ok = zone >= 0 && zone < 5 && b >= 1 && b <= 100;
    p.zone = zone;
    p.brightness = b;
    p.hour24 = web.arg("hours") == "1";
    p.face = web.arg("face") == "1";
  } else
    ok = web.uri() == "/restart";
  if (!ok) {
    web.send(400, "text/plain", "Check the form values.");
    return;
  }
  p.boots = 0;
  if (!savePrefs(p)) {
    web.send(500, "text/plain", "Settings write failed.");
    return;
  }
  if (web.uri() == "/face") {
    if (online) setClock();
    dirty = true;
    web.send(200, "text/plain", "Display saved.");
    return;
  }
  if (mqtt.connected()) mqttOffline();
  web.send(200, "text/plain", "Restarting. Check the clock for its address.");
  rebootAt = millis() + 900;
}
// Hash only the active ESP image. No configuration or filesystem bytes.
void firmwareDigest() {
  static char hex[65]{};
  if (!hex[0]) {
    uint32_t buf[128];
    uint8_t digest[32];
    image::Hash hash;
    const auto n = ESP.getSketchSize();
    for (uint32_t pos = 0; pos < n; pos += sizeof buf) {
      const auto count = std::min<size_t>(sizeof buf, n - pos);
      if (!ESP.flashRead(pos, buf, count)) {
        web.send(500, "text/plain", "Flash read failed");
        return;
      }
      hash.add(buf, count);
      yield();
    }
    hash.finish(digest);
    for (unsigned i = 0; i < 32; i++) snprintf(hex + 2 * i, 3, "%02x", digest[i]);
  }
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "text/plain", hex);
}

void startWeb() {
  web.on("/firmware.sha256", HTTP_GET, firmwareDigest);
  web.collectHeaders("X-Cove-Key", "X-Image-Bytes");
  web.on("/", HTTP_GET, [] {
    web.sendHeader("Cache-Control", "no-store");
    web.sendHeader("X-Frame-Options", "DENY");
    web.send_P(200, PSTR("text/html; charset=utf-8"), PAGE);
  });
  web.on("/status", HTTP_GET, status);
  web.on("/version", HTTP_GET,
         [] { web.send(200, "text/plain", String("Cove 1.1.0 / ") + image::marker); });
  for (auto path : {"/face", "/wifi", "/mqtt", "/restart"}) web.on(path, HTTP_POST, changeSettings);
  web.on("/restore", HTTP_POST, [] { finishImage(true); }, [] { receiveImage(true); });
  web.on("/update", HTTP_POST, [] { finishImage(false); }, [] { receiveImage(false); });
  web.begin();
}

void mqttTick() {
  if (!prefs.broker[0]) return;
  if (mqtt.connected()) {
    mqtt.loop();
    return;
  }
  if (int32_t(millis() - attemptAt) < 0) return;
  attemptAt = millis() + 30000;
  String avail = topic + "/available", cmd = topic + "/message/set", state = topic + "/message";
  if (!mqtt.connect(device.c_str(), prefs.user[0] ? prefs.user : nullptr,
                    prefs.user[0] ? prefs.secret : nullptr, avail.c_str(), 0, true, "offline"))
    return;
  String json = "{\"name\":\"Display message\",\"unique_id\":\"" + device +
                "_message\",\"command_topic\":\"" + cmd + "\",\"state_topic\":\"" + state +
                "\",\"availability_topic\":\"" + avail +
                "\",\"max\":44,\"min\":0,\"device\":{\"identifiers\":[\"" + device +
                "\"],\"name\":\"" + device + "\",\"model\":\"SD Pro\",\"manufacturer\":\"Cove\"}}";
  bool ok = mqtt.publish(("homeassistant/text/" + device + "/message/config").c_str(), json.c_str(),
                         true) &&
            mqtt.subscribe(cmd.c_str()) && mqtt.publish(state.c_str(), message.c_str(), true) &&
            mqtt.publish(avail.c_str(), "online", true);
  if (!ok) mqtt.disconnect();
}
void startAP() {
  WiFi.mode(WIFI_AP);
  String name = device + (recovery ? "-Rescue" : "");
  ap = WiFi.softAP(name.c_str(), adminKey());
  if (ap) {
    if (!recovery || prefs.boots == 4 || !activeBank) setupScreen();
    Serial.println("Setup AP at 192.168.4.1");
  } else {
    if (!recovery) label("Wi-Fi error", 110);
    rebootAt = millis() + 6000;
  }
}
void setup() {
  Serial.begin(115200);
  Serial.println("\nCove 1.1.0");
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  device = "Cove-" + String(ESP.getChipId(), HEX);
  topic = "cove/" + device;
  if (!layoutOK()) {
    Serial.println("Unexpected flash layout. No writes.");
    panelBegin();
    label("Check flash layout", 115);
    return;
  }
  bool saved = loadPrefs();
  recovery = !saved || prefs.boots >= 3;
  // Third consecutive short boot stays headless. A fourth lets the owner
  // recover a lost key from the screen when the display works.
  if (!recovery || prefs.boots == 4 || !activeBank) panelBegin();
  if (recovery || !prefs.ssid[0])
    startAP();
  else {
    label("Connecting", 102, snow, 4);
    label(device, 144);
    WiFi.begin(prefs.ssid, prefs.pass);
    lastConnect = millis();
  }
  startWeb();
  if (!recovery && prefs.broker[0]) {
    IPAddress addr;
    addr.fromString(prefs.broker);
    mqtt.setServer(addr, prefs.port);
    mqtt.setBufferSize(640);
    mqtt.setSocketTimeout(2);
    mqtt.setCallback([](char*, uint8_t* bytes, unsigned len) {
      message = "";
      for (unsigned i = 0; i < len && i < 44; i++)
        message += bytes[i] >= 32 && bytes[i] < 127 ? char(bytes[i]) : ' ';
      mqtt.publish((topic + "/message").c_str(), message.c_str(), true);
    });
  }
}
void loop() {
  if (rebootAt) {
    if (int32_t(millis() - rebootAt) >= 0) ESP.restart();
    delay(5);
    return;
  }
  if (!activeBank && !ap) {
    delay(20);
    return;
  }
  web.handleClient();
  if (rebootAt) return;
  if (transfer.active) {
    rebootAt = millis() + 1500;
    return;
  }
  if (!stable && millis() > 25000) {
    stable = true;
    if (activeBank && prefs.boots) {
      Preferences p = prefs;
      p.boots = 0;
      savePrefs(p);
    }
  }
  if (Serial.available()) {
    char c = Serial.read();
    if (c == '?')
      Serial.printf("Cove %s %s free=%u\n", device.c_str(),
                    (ap ? WiFi.softAPIP() : WiFi.localIP()).toString().c_str(), ESP.getFreeHeap());
    if (c == 'r') {
      if (mqtt.connected()) mqttOffline();
      recovery = true;
      online = false;
      startAP();
      web.begin();
    }
  }
  if (!ap) {
    if (WiFi.status() == WL_CONNECTED) {
      if (!online) {
        online = true;
        dirty = true;
        web.begin();
        setClock();
        Serial.println(WiFi.localIP());
      }
      lastConnect = millis();
      mqttTick();
      static uint32_t lastPaint = 0;
      if (dirty || millis() - lastPaint >= 1000) {
        lastPaint = millis();
        drawClock(dirty);
        dirty = false;
      }
    } else {
      if (online) {
        online = false;
        WiFi.reconnect();
        panel.fillRect(0, 205, 240, 35, ink);
        label("Reconnecting", 220, slate);
      }
      if (millis() - lastConnect > 35000) {
        startAP();
        web.begin();
      }
    }
  }
  delay(2);
}
