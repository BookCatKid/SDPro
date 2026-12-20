// The runner inserts the installed ESP8266 framework copy_raw() without editing it.
// Only SPI access goes to RAM. All reads and writes above the staging boundary abort.
#include "image.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <vector>
#include <uzlib.h>
constexpr uint32_t FLASH_SECTOR_SIZE = 4096;
static uint8_t flash[image::fsStart];
static uint32_t writes;
static int SPIRead(uint32_t a, void* p, uint32_t n) {
  assert(a <= sizeof(flash) - n);
  memcpy(p, flash + a, n);
  return 0;
}
static int SPIEraseSector(uint32_t i) {
  assert(i < image::limit / 4096);
  memset(flash + i * 4096, 255, 4096);
  return 0;
}
static int SPIWrite(uint32_t a, const void* p, uint32_t n) {
  assert(a <= image::limit - n);
  for (uint32_t j = 0; j < n; j++) assert(flash[a + j] == 255);
  memcpy(flash + a, p, n);
  writes += n;
  return 0;
}
static void ets_putc(char) {}
#include "raw.inc"
std::vector<uint8_t> load(const char* path) {
  std::ifstream f(path, std::ios::binary);
  assert(f);
  return std::vector<uint8_t>(std::istreambuf_iterator<char>(f), {});
}
int main(int argc, char** argv) {
  assert(argc == 3);
  const auto app = load(argv[1]), stock = load(argv[2]);
  assert(stock.size() == image::stockSize && app.size() <= image::limit);
  // Starting point after a successful first boot into Cove.
  memset(flash, 255, sizeof(flash));
  memcpy(flash, app.data(), app.size());
  const auto start = image::stage(stock.size());
  assert(start == 0x88000 && start + stock.size() <= image::fsStart);
  memcpy(flash + start, stock.data(), stock.size());
  auto read = [&](uint32_t p, uint8_t* q, size_t n) { return !SPIRead(start + p, q, n); };
  assert(!image::check(stock.size(), true, read));
  assert(!memcmp(flash, app.data(), app.size()));
  assert(copy_raw(start, 0, stock.size(), false) == 0);
  assert(copy_raw(start, 0, stock.size(), true) == 0);
  assert(writes == image::rounded(stock.size()));
  assert(!memcmp(flash, stock.data(), stock.size()));
  printf("%u bytes copied, %zu vendor bytes identical. Upper flash inaccessible.\n", writes,
         stock.size());
}
