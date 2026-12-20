#include "image.h"
#include <fstream>
#include <vector>
#include <cstdio>
int main(int argc, char** argv) {
  if (argc != 3) return 2;
  std::ifstream f(argv[2], std::ios::binary);
  if (!f) return 2;
  std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), {});
  auto read = [&](uint32_t p, uint8_t* q, size_t n) {
    if (p + n > b.size()) return false;
    memcpy(q, b.data() + p, n);
    return true;
  };
  bool stock = std::string(argv[1]) == "stock";
  auto err = image::check(b.size(), stock, read);
  printf("%s (%zu bytes) %s\n", argv[2], b.size(), err ? err : "accepted");
  if (err) return 1;
  if (!image::check(b.size(), !stock, read)) return 3;
  if (!image::check(b.size() - 16, stock, read)) return 4;
  b[b.size() / 2] ^= 1;
  if (!image::check(b.size(), stock, read)) return 5;
  return 0;
}
