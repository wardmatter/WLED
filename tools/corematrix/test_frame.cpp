#include <cassert>
#include <cstring>
#include "../../wled00/corematrix_frame.h"

int main() {
  constexpr uint8_t bits[] = {16, 32, 64, 128, 1, 2, 4, 8};
  for (unsigned i = 0; i < 256; ++i) {
    for (uint32_t channel = 255; channel <= 0xFF0000; channel <<= 8) {
      uint8_t ram[32] = {};
      uint8_t expected[32] = {};
      expected[(i / 16) * 2 + (i % 16 >= 8)] = bits[i % 8];
      CoreMatrix::pack(ram, i, channel);
      assert(!memcmp(ram, expected, sizeof(ram)));
    }
  }
  unsigned previous = 0;
  for (unsigned level = 0; level < 256; ++level) {
    uint8_t ram[32] = {};
    for (unsigned i = 0; i < 256; ++i) CoreMatrix::pack(ram, i, level * 0x010101);
    unsigned lit = 0;
    for (auto b : ram) lit += __builtin_popcount(b);
    assert(lit >= previous);
    if (level == 0 || level == 128) assert(lit == level);
    previous = lit;
  }
  assert(previous == 256);
}
