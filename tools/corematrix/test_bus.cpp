// Native test with a recording I2C target. No hardware access.
#include <cassert>
#include <cstdint>
#include <cstring>
#include <vector>
#include <utility>
using Bytes = std::vector<uint8_t>;
struct {
  std::vector<std::pair<uint8_t, Bytes>> log;
  bool begin(int sda, int scl, unsigned hz) { return sda == 0 && scl == 1 && hz == 100000; }
  void beginTransmission(uint8_t addr) { log.emplace_back(addr, Bytes{}); }
  size_t write(const uint8_t* data, size_t size) {
    log.back().second.assign(data, data + size);
    return size;
  }
  int endTransmission() { return 0; }
  int requestFrom(uint8_t addr, size_t n) { return addr == 0x4F && n == 1; }
  int read() { return log.back().second[0] == 0x13 ? 0xFF : 0xA0; }
} Wire;
unsigned millis() { return 0; }
void delay(unsigned) {}
enum { TYPE_COREMATRIX = 72, RGBW_MODE_MANUAL_ONLY = 0 };
struct Bus {
  bool _valid, _hasRgb, _hasWhite, _hasCCT;
  uint16_t _bri16 = 0;
  Bus(int, int, int, int) {}
  virtual void setPixelColor(unsigned, uint32_t) = 0;
  virtual uint32_t getPixelColor(unsigned) const = 0;
  virtual void clearPixels() = 0;
  virtual void show() = 0;
};
#include "../../wled00/bus_corematrix.h"
int main() {
  BusCoreMatrix panel;
  assert(panel._valid);
  assert(Wire.log.at(4).second == Bytes({0x13, 0xF7}));
  assert(Wire.log.at(6).second == Bytes({3, 0xA8}));
  assert(Wire.log.at(8).second == Bytes({5, 0xA8}));
  panel.setPixelColor(255, 0xFFFFFF);
  panel.setPixelColor(256, 0xFFFFFF);
  assert(panel.getPixelColor(256) == 0);
  panel._bri16 = 255U << 8;
  panel.show();
  Bytes frame(33);
  frame[32] = 8;
  assert(Wire.log.at(10).first == 0x72 && Wire.log.at(10).second == frame);
  assert(Wire.log.back().second == Bytes({0xBF, 0x83}));
  panel.clearPixels();
  panel.show();
  assert(Wire.log.back().second == Bytes(33));
  panel._bri16 = 0;
  panel.show();
  assert(Wire.log.back().second == Bytes({0x82}));
}
