#pragma once
#include <stdint.h>

namespace CoreMatrix {
  // The TM1680 stores x=0..3 in the high nibble and x=4..7 in the low one.
  inline void pack(uint8_t* ram, unsigned index, uint32_t rgb) {
    static constexpr uint8_t bayer[] = {0,8,2,10, 12,4,14,6, 3,11,1,9, 15,7,13,5};
    uint8_t level = rgb;
    if (uint8_t(rgb >> 8) > level) level = rgb >> 8;
    if (uint8_t(rgb >> 16) > level) level = rgb >> 16;
    unsigned cell = ((index >> 2) & 12U) | (index & 3U);
    if (level > 8U + 16U * bayer[cell]) ram[index >> 3] |= 1U << ((index & 7U) ^ 4U);
  }
}
