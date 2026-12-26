// The direction board on the EXTENSION pins: the start relay for "backward", and three more contacts.
// No pin of the XIAO is free, so the port expander does two things for it: its pin GPA0 selects the
// board's converter (MCP3204), and GPA1 drives the start relay. The contacts are read as voltages.
//
// Called from the motor task only, under the same rules as panel.h: never while the radio is selected.
// The converter is selected and released again within one call, so the radio never finds it on the bus.
#pragma once
#include "panel.h"

namespace panel {

struct WayContacts {
  bool known = false;         // the board is there and answers as it should
  bool backwardIn = false;    // the contact of the contactor for "backward"
  bool forwardClear = false;  // closed until the end switch is reached, or a wire breaks
  bool backwardClear = false;
};

class DirectionBoard {
 public:
  // Call it right after Expander::exchange(), which puts GPA1 back to LOW for a moment: far too short
  // for the relay to notice. Returns false if the bus was busy: try again soon.
  bool exchange(bool startBackward, WayContacts& now) {
    const uint8_t start = startBackward ? 2 : 0;
    int16_t raw[4];
    for (int i = 0; i < 4; i++)
      if (!convert(i, start, raw[i])) return false;
    now = WayContacts();
    // The fourth input rests at half of the supply. Without the board it reads 0 or 3.3 V.
    now.known = raw[3] > 1700 && raw[3] < 2400;
    if (!now.known) return true;
    now.backwardIn = raw[0] < kClosed;
    now.forwardClear = raw[1] < kClosed;
    now.backwardClear = raw[2] < kClosed;
    return true;
  }

 private:
  static constexpr int16_t kClosed = 1000;  // 0.8 V

  static bool convert(int channel, uint8_t start, int16_t& raw) {
    uint8_t on[] = {0x40, 0x14, start}, off[] = {0x40, 0x14, uint8_t(1 | start)};
    if (!transfer(on, sizeof(on))) return false;
    uint8_t data[] = {0x06, uint8_t(channel << 6), 0};  // start bit, one input against GND, which input
    SPI.beginTransaction(SPISettings(500000, MSBFIRST, SPI_MODE0));  // at 3.3 V it is too slow for 2 MHz
    for (uint8_t& b : data) b = SPI.transfer(b);
    transfer(off, sizeof(off));  // the radio can't have come in between: this task has the higher priority
    raw = int16_t((data[1] & 0x0F) << 8 | data[2]);
    return true;
  }
};

}  // namespace panel
