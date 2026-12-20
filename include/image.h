#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#ifdef ARDUINO
#include <bearssl/bearssl_hash.h>
#else
#include <openssl/sha.h>
#endif

namespace image {
constexpr uint32_t limit =
    0x78000;  // preserve two settings sectors and space for another complete OTA
constexpr uint32_t stockSize = 488304;
constexpr uint32_t fsStart = 0x100000;
constexpr uint32_t bankA = 0x7c000, bankB = 0x7d000;
constexpr uint32_t rounded(uint32_t n) { return (n + 4095u) & ~4095u; }
constexpr uint32_t stage(uint32_t n) { return fsStart - rounded(n); }
static_assert(limit <= bankA && bankB + 4096 <= stage(limit) && stockSize <= limit, "overlap");
constexpr char marker[] = "SDP-COVE-8266-4M3M-PANEL240-v1";
constexpr uint8_t vendor[32] = {0x05, 0x8e, 0x2e, 0xbc, 0xb9, 0xa3, 0x5b, 0xc6, 0xa8, 0xc4, 0xe1,
                                0x8a, 0x54, 0x41, 0xa2, 0x6a, 0x88, 0xfa, 0xe7, 0x4d, 0x0e, 0x76,
                                0x84, 0x05, 0x3a, 0x3b, 0xde, 0xa4, 0x96, 0xcf, 0x52, 0x9b};
inline bool validSize(uint32_t n, bool stock) {
  return stock ? n == stockSize : n >= 8192 && n <= limit && !(n & 15);
}
inline uint32_t word(const uint8_t* p) {
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}
class Hash {
#ifdef ARDUINO
  br_sha256_context ctx;

 public:
  Hash() { br_sha256_init(&ctx); }
  void add(const void* p, size_t n) { br_sha256_update(&ctx, p, n); }
  void finish(uint8_t* out) { br_sha256_out(&ctx, out); }
#else
  SHA256_CTX ctx;

 public:
  Hash() { SHA256_Init(&ctx); }
  void add(const void* p, size_t n) { SHA256_Update(&ctx, p, n); }
  void finish(uint8_t* out) { SHA256_Final(out, &ctx); }
#endif
};
// Run against the bytes read back from staging before Update.end can arm eboot.
template <class Reader>
const char* check(uint32_t n, bool stock, Reader read) {
  if (!validSize(n, stock)) return "Image size does not fit this clock";
  alignas(4) uint8_t buf[512];
  uint32_t crc = 0xffffffff, expected = 0;
  size_t matched = 0;
  bool found = false;
  Hash sha;
  for (uint32_t pos = 0; pos < n; pos += sizeof(buf)) {
    const size_t len = n - pos < sizeof(buf) ? n - pos : sizeof(buf);
    if (!read(pos, buf, len)) return "Flash read failed";
    if (pos == 0 || pos == 4096) {
      if (buf[0] != 0xe9 || buf[2] != 2 || buf[3] != 0x40)
        return "Expected ESP8266 4 MiB DIO 40 MHz";
      if (pos == 4096 && !stock) {
        if (buf[1] != 5 || word(buf + 8) != 0x40201010 || word(buf + 12) > n - 4120 ||
            word(buf + 16) != n)
          return "Unexpected application layout";
        expected = word(buf + 20);
      }
    }
    if (stock) {
      sha.add(buf, len);
      continue;
    }
    for (size_t j = 0; j < len; j++) {
      uint8_t c = buf[j];
      if (!found) {
        matched = c == marker[matched] ? matched + 1 : (c == marker[0] ? 1 : 0);
        found = matched == sizeof(marker) - 1;
      }
      if (pos + j >= 4112 && pos + j < 4120) c = 0;
      crc ^= uint32_t(c) << 24;
      for (int i = 0; i < 8; i++) crc = (crc << 1) ^ ((crc & 0x80000000u) ? 0x04c11db7u : 0);
    }
  }
  if (stock) {
    uint8_t got[32];
    sha.finish(got);
    if (memcmp(got, vendor, 32)) return "Stock image SHA-256 mismatch";
  } else {
    if (!found) return "This is not a Cove image";
    if (crc != expected) return "Application CRC mismatch";
  }
  return nullptr;
}
}  // namespace image
