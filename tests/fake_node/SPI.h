// The port expander at the other end of the bus
#pragma once
#include "Arduino.h"
struct SPISettings { SPISettings(int, int, int) {} };
struct FakeExpander {
  uint8_t reg[0x16] = {};
  bool broken = false;
  uint8_t n = 0, op = 0, at = 0;
  FakeExpander() { reg[0] = reg[1] = 0xFF; }  // after power-up all pins are inputs
  // What comes out at a pin. An input with its pull-up on counts as on: that is enough for a transistor.
  bool pinA(int i) const { return (reg[0x00] >> i & 1 ? reg[0x0C] : reg[0x14]) >> i & 1; }
  bool pinB(int i) const { return (reg[0x01] >> i & 1 ? reg[0x0D] : reg[0x15]) >> i & 1; }
  bool selectsConverter() const { return !(reg[0x00] & 1) && !(reg[0x14] & 1); }
  void select() { n = 0; }
  uint8_t exchange(uint8_t in) {
    if (broken) return 0xFF;
    uint8_t out = 0;
    if (n == 0) op = in;
    else if (n == 1) at = in;
    else {
      if (op == 0x41) out = reg[at];
      else if (at < 0x12) reg[at] = in;
      else if (at >= 0x14) reg[at] = in;
      at++;
    }
    n++;
    return out;
  }
};
extern FakeExpander expanderChip;
// The converter of the direction board, an MCP3204. The expander's pin GPA0 selects it
int16_t fakeInput(int which);
struct FakeConverter {
  bool there = true, wasOn = false;
  int bits = 0;
  uint32_t in = 0;
  uint8_t exchange(uint8_t v) {
    in = in << 8 | v;
    if (++bits == 2) result = uint16_t(fakeInput(v >> 6));
    if (bits == 2) return (v & 0x3F) == 0 && (in >> 8 & 0xFF) == 6 ? uint8_t(result >> 8 & 0x0F) : 0;
    return bits == 3 ? uint8_t(result) : 0;
  }
  uint16_t result = 0;
};
extern FakeConverter converterChip;
extern uint8_t fakeLevel[8];
void afterByte();  // the test looks at the expander's pins
struct FakeSpi {
  void beginTransaction(SPISettings) {}
  uint8_t transfer(uint8_t v) {
    if (fakeLevel[D4] == LOW) throw "the radio is on the bus";
    const bool converter = expanderChip.selectsConverter();
    if (fakeLevel[D6] == LOW) {
      const uint8_t out = expanderChip.exchange(v);
      if (!converter && expanderChip.selectsConverter()) converterChip.bits = 0;
      afterByte();
      return out;
    }
    return converter && converterChip.there ? converterChip.exchange(v) : 0xFF;
  }
};
extern FakeSpi SPI;
