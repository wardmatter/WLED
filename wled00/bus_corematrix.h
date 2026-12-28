#pragma once
#include "corematrix_frame.h"

class BusCoreMatrix final : public Bus {
  static constexpr uint8_t TM_ADDR = 0x72;
  static constexpr uint8_t IOE = 0x4F;
  uint32_t pixels[256] = {};
  int lastDuty = -1;

  static bool writeBytes(uint8_t addr, const uint8_t* bytes, size_t len) {
    Wire.beginTransmission(addr);
    size_t count = Wire.write(bytes, len);
    return Wire.endTransmission() == 0 && count == len;
  }

  static bool writeReg(uint8_t addr, uint8_t reg, uint8_t value) {
    const uint8_t bytes[] = {reg, value};
    return writeBytes(addr, bytes, sizeof(bytes));
  }

  static bool enablePin(uint8_t reg, bool high) {
    if (!writeBytes(IOE, &reg, 1) || Wire.requestFrom(IOE, size_t(1)) != 1) return false;
    uint8_t val = Wire.read();
    return writeReg(IOE, reg, high ? val | 8U : val & 0xF7U);
  }

  static bool initPanel() {
    if (!Wire.begin(0, 1, 100000)) return false;
    // M5GFX corematrix_power_on: PM1, then IOE1 LED enable, preserving adjacent pins.
    if (!writeReg(0x6E, 9, 0) || !writeReg(0x6E, 10, 0)) return false;
    uint32_t start = millis();
    while (!writeReg(IOE, 0x23, 0)) {
      if (millis() - start >= 2000) return false;
      delay(5);
    }
    if (!enablePin(0x13, false) || !enablePin(3, true) || !enablePin(5, true)) return false;
    delay(20);
    const uint8_t init[] = {0x80, 0xA4, 0x98, 0x81, 0x82};
    return writeBytes(TM_ADDR, init, sizeof(init));
  }

public:
  BusCoreMatrix() : Bus(TYPE_COREMATRIX, 0, RGBW_MODE_MANUAL_ONLY, 256) {
    _hasRgb = true;
    _hasWhite = _hasCCT = false;
    _valid = initPanel();
  }
  void setPixelColor(unsigned pix, uint32_t c) override {
    if (pix < 256) pixels[pix] = c;
  }
  uint32_t getPixelColor(unsigned pix) const override {
    return pix < 256 ? pixels[pix] : 0;
  }
  void clearPixels() override { memset(pixels, 0, sizeof(pixels)); }
  void show() override {
    if (!_valid) return;
    uint8_t frame[33] = {}; // RAM start address followed by 16 rows
    for (unsigned i = 0; i < 256; ++i) CoreMatrix::pack(frame + 1, i, pixels[i]);
    if (!writeBytes(TM_ADDR, frame, sizeof(frame))) return;
    int duty = _bri16 ? 1 + (_bri16 >> 12) : 0;
    if (lastDuty == duty) return;
    uint8_t command[] = {uint8_t(duty ? 0xAF + duty : 0x82), 0x83};
    if (writeBytes(TM_ADDR, command, duty ? 2 : 1)) lastDuty = duty;
  }
};
