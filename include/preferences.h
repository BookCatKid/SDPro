#pragma once
#include "image.h"

// These two sectors are between all allowed application images and all staging slots.
// The manufacturer's LittleFS, emulated EEPROM and saved station profiles stay separate.
struct alignas(4) Preferences {
  uint32_t magic = 0x43563141, seq = 0;
  char key[13] = {}, ssid[33] = {}, pass[65] = {}, broker[16] = {}, user[41] = {}, secret[65] = {};
  uint16_t port = 1883;
  uint8_t brightness = 65, zone = 0, hour24 = 0, boots = 0, face = 0;
  uint8_t digest[32] = {};
};
static_assert(sizeof(Preferences) < 4096 && sizeof(Preferences) % 4 == 0, "record size");
Preferences prefs;
uint32_t activeBank = 0;
bool sameDigest(const Preferences& p) {
  image::Hash h;
  uint8_t d[32];
  h.add(&p, offsetof(Preferences, digest));
  h.finish(d);
  return !memcmp(d, p.digest, 32);
}
bool readBank(uint32_t addr, Preferences& p) {
  return ESP.flashRead(addr, (uint32_t*)&p, sizeof p) && p.magic == 0x43563141 && sameDigest(p) &&
         !p.key[12] && p.key[0] && !p.ssid[32] && !p.pass[64] && !p.broker[15] && !p.user[40] &&
         !p.secret[64] && p.zone < 5 && p.brightness >= 1 && p.brightness <= 100 && p.face <= 1;
}
bool savePrefs(Preferences& p) {
  uint32_t addr = activeBank == image::bankA ? image::bankB : image::bankA;
  Preferences verify;
  p.seq = prefs.seq + 1;
  image::Hash h;
  h.add(&p, offsetof(Preferences, digest));
  h.finish(p.digest);
  if (!ESP.flashEraseSector(addr / 4096) || !ESP.flashWrite(addr, (uint32_t*)&p, sizeof p) ||
      !readBank(addr, verify) || memcmp(&p, &verify, sizeof p))
    return false;
  activeBank = addr;
  prefs = p;
  return true;
}
bool loadPrefs() {
  Preferences other;
  if (readBank(image::bankA, other)) {
    prefs = other;
    activeBank = image::bankA;
  }
  if (readBank(image::bankB, other) && (!activeBank || int32_t(other.seq - prefs.seq) > 0)) {
    prefs = other;
    activeBank = image::bankB;
  }
  if (!activeBank) {
    const char alphabet[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    for (unsigned i = 0; i < 12; i++) prefs.key[i] = alphabet[random(32)];
  }
  prefs.boots = prefs.boots >= 4 ? 3 : prefs.boots + 1;
  return savePrefs(prefs);
}
bool erasePrefs() {
  for (uint32_t a : {image::bankA, image::bankB}) {
    if (!ESP.flashEraseSector(a / 4096)) return false;
    uint32_t data[64];
    for (unsigned j = 0; j < 4096; j += sizeof(data)) {
      if (!ESP.flashRead(a + j, data, sizeof(data))) return false;
      for (auto x : data)
        if (x != UINT32_MAX) return false;
    }
  }
  return true;
}
