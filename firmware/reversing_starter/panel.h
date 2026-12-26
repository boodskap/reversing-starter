// The unit's connections to the starter panel: four contacts and the start relay through a port
// expander (MCP23S17), the current clamp on D0, and the run permit on D7.
//
// Everything here is called from the motor task only. That task has a higher priority than the radio
// code, which uses the same SPI pins. It can interrupt the radio code at any place, so it uses the bus
// only while the radio's chip select is HIGH, and never waits inside a transfer.
#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <math.h>

namespace panel {

constexpr uint8_t PIN_CLAMP = D0, PIN_EXPANDER = D6, PIN_PERMIT = D7;
constexpr uint8_t PIN_RADIO_SELECT = D4;

// Port B of the expander. A closed contact pulls its input LOW.
enum : uint8_t { kRemoteBit = 1, kRunBit = 2, kHealthyBit = 4, kSupplyBit = 8, kStartBit = 16, kLightBit = 32 };

struct Contacts {
  bool known = false;    // the expander answers as it should
  bool remote = false;   // selector on Remote
  bool runs = false;     // the starter's auxiliary contact
  bool healthy = false;  // overload relay's closed contact: opens when it trips, or when a wire breaks
  bool supply = false;   // phase-failure relay, or a bridge
};

inline bool transfer(uint8_t* data, size_t size) {
  if (digitalRead(PIN_RADIO_SELECT) == LOW) return false;  // the radio is in the middle of something
  SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));  // the same as RadioLib's
  digitalWrite(PIN_EXPANDER, LOW);
  for (size_t i = 0; i < size; i++) data[i] = SPI.transfer(data[i]);
  digitalWrite(PIN_EXPANDER, HIGH);
  // No endTransaction(): it would switch the bus off, and the radio code may have just switched it on.
  return true;
}

class Expander {
 public:
  // Sets the outputs and reads the contacts. Returns false if the bus was busy: try again soon.
  bool exchange(bool start, bool light, Contacts& now) {
    // Directions, outputs and pull-ups are written each time, so that a disturbed chip recovers.
    uint8_t outputs[] = {0x40, 0x14, 0x01, uint8_t((start ? kStartBit : 0) | (light ? kLightBit : 0))};
    // Other than in the family's other units, GPA1 is an output here: it drives the second start relay.
    uint8_t directions[] = {0x40, 0x00, 0x00, 0x0F};
    uint8_t pullUps[] = {0x40, 0x0C, 0x00, 0x00};
    uint8_t check[] = {0x41, 0x00, 0, 0};
    uint8_t read[] = {0x41, 0x13, 0};
    uint8_t mode[] = {0x40, 0x0A, 0x00}, notInverted[] = {0x40, 0x02, 0x00, 0x00};
    if (!transfer(mode, sizeof(mode))) return false;
    transfer(outputs, sizeof(outputs));
    transfer(notInverted, sizeof(notInverted));
    transfer(directions, sizeof(directions));
    transfer(pullUps, sizeof(pullUps));
    transfer(check, sizeof(check));
    transfer(read, sizeof(read));
    now = Contacts();
    now.known = check[2] == 0x00 && check[3] == 0x0F;
    if (!now.known) return true;
    const uint8_t open = read[2];
    now.remote = !(open & kRemoteBit);
    now.runs = !(open & kRunBit);
    now.healthy = !(open & kHealthyBit);
    now.supply = !(open & kSupplyBit);
    return true;
  }
};

// The clamp rides on half of the 3.3 V supply. One sample a millisecond, one result for 200 of them,
// which is ten turns of a 50 Hz supply and twelve of 60 Hz.
class Clamp {
 public:
  void sample() {
    int16_t raw;
    if (!convert(raw)) return;
    sum_ += raw;
    squares_ += int64_t(raw) * raw;
    if (++n_ < 200) return;
    const float mean = float(sum_) / n_;
    const float spread = float(squares_) / n_ - mean * mean;
    const float volts = 3.6f / 4096;
    middle_ = mean * volts;
    amps_ = sqrtf(spread > 0 ? spread : 0) * volts * CLAMP_AMPS_PER_VOLT;
    sum_ = 0;
    squares_ = 0;
    n_ = 0;
    ready_ = true;
    lookForBrokenWire();
  }
  bool ready() const { return ready_; }
  // Outside this band a wire is off, or something is wired wrongly. Only a current far above the clamp's
  // range also lifts the middle, because the protection diodes cut its lower half off. That one is real.
  bool plausible() const {
    return ready_ && !broken() && middle_ > 1.4f && (middle_ < 1.9f || amps_ > CLAMP_AMPS_PER_VOLT / 2);
  }
  uint32_t milliamps() const { return uint32_t(amps_ * 1000 + 0.5f); }

 private:
  bool broken() const { return opens_ >= 3; }

  // A wire that ends in the air can pick up a voltage that looks like a current. So the chip's own weak
  // resistor pulls at the input for a moment: a clamp holds its voltage, a loose wire falls to nothing.
  // The mains swing meanwhile, so one result is not enough.
  void lookForBrokenWire() {
    int16_t before, after = 0;
    if (!convert(before) || before < kEnoughToTell) return;
    for (int i = 0; i < 8; i++)
      if (!convert(after, true)) return;
    if (after > before / 2) opens_ = 0;
    else if (opens_ < 3) opens_++;
  }

  // Straight to the converter. The battery is read elsewhere with analogRead(), which switches the
  // converter on for each reading, so while it is on this one is left out.
  static bool convert(int16_t& raw, bool pull = false) {
    if (NRF_SAADC->ENABLE) return false;
    static volatile int16_t result;
    NRF_SAADC->RESOLUTION = SAADC_RESOLUTION_VAL_12bit;
    NRF_SAADC->OVERSAMPLE = 0;
    NRF_SAADC->CH[0].PSELN = 0;
    NRF_SAADC->CH[0].PSELP = SAADC_CH_PSELP_PSELP_AnalogInput0;  // D0 is P0.02
    NRF_SAADC->CH[0].CONFIG = (SAADC_CH_CONFIG_GAIN_Gain1_6 << SAADC_CH_CONFIG_GAIN_Pos) |
                              (SAADC_CH_CONFIG_REFSEL_Internal << SAADC_CH_CONFIG_REFSEL_Pos) |
                              ((pull ? SAADC_CH_CONFIG_TACQ_40us : SAADC_CH_CONFIG_TACQ_10us) << SAADC_CH_CONFIG_TACQ_Pos) |
                              ((pull ? SAADC_CH_CONFIG_RESP_Pulldown : SAADC_CH_CONFIG_RESP_Bypass) << SAADC_CH_CONFIG_RESP_Pos);
    NRF_SAADC->RESULT.PTR = reinterpret_cast<uintptr_t>(&result);
    NRF_SAADC->RESULT.MAXCNT = 1;
    NRF_SAADC->ENABLE = 1;
    run(NRF_SAADC->TASKS_START, NRF_SAADC->EVENTS_STARTED);
    const bool good = run(NRF_SAADC->TASKS_SAMPLE, NRF_SAADC->EVENTS_END);
    run(NRF_SAADC->TASKS_STOP, NRF_SAADC->EVENTS_STOPPED);
    NRF_SAADC->ENABLE = 0;
    NRF_SAADC->CH[0].PSELP = 0;
    raw = result;
    return good;
  }
  template <class Task, class Event>
  static bool run(Task& task, Event& event) {
    event = 0;
    task = 1;
    for (int i = 0; i < 2000; i++)
      if (event) {
        event = 0;
        return true;
      }
    return false;
  }

  static constexpr int16_t kEnoughToTell = 1000;  // 0.88 V
  int opens_ = 0;
  int64_t sum_ = 0, squares_ = 0;
  int n_ = 0;
  float middle_ = 0, amps_ = 0;
  bool ready_ = false;
};

}  // namespace panel
