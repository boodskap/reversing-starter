// Just enough of Arduino, FreeRTOS and the chip to run the sketch on a computer. Time passes only in
// vTaskDelay(), which also lets the pretend panel work.
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum { LOW, HIGH, INPUT, OUTPUT, D0 = 0, D4 = 4, D6 = 6, D7 = 7 };
enum { MSBFIRST, SPI_MODE0 };
constexpr uint32_t configTICK_RATE_HZ = 1024;
constexpr int TASK_PRIO_HIGH = 3;
extern uint32_t fakeTicks;
extern uint8_t fakeLevel[8];
inline uint32_t xTaskGetTickCount() { return fakeTicks; }
inline uint32_t millis() { return uint64_t(fakeTicks) * 1000 / configTICK_RATE_HZ; }
void vTaskDelay(uint32_t ticks);
inline void xTaskCreate(void (*)(void*), const char*, int, void*, int, void*) {}
inline void taskENTER_CRITICAL() {}
inline void taskEXIT_CRITICAL() {}
inline void pinMode(uint8_t, uint8_t) {}
inline uint8_t digitalRead(uint8_t pin) { return fakeLevel[pin]; }
void digitalWrite(uint8_t pin, uint8_t level);
inline void NVIC_SystemReset() { throw "restart"; }

constexpr uint32_t POWER_USBREGSTATUS_VBUSDETECT_Msk = 1;
struct FakePower { uint32_t USBREGSTATUS; };
extern FakePower fakePower;
#define NRF_POWER (&fakePower)

// The converter finishes at once, and writes what the clamp gives
int16_t fakeClamp();
struct FakeEvent {
  bool happened = true;
  void operator=(int) {}
  operator bool() const { return happened; }
};
struct FakeAdc {
  uint32_t ENABLE = 0, RESOLUTION = 0, OVERSAMPLE = 0;
  struct { uint32_t PSELN, PSELP, CONFIG; } CH[1] = {};
  struct { uintptr_t PTR; uint32_t MAXCNT; } RESULT = {};
  struct Sample {
    FakeAdc* adc;
    void operator=(int) { *reinterpret_cast<volatile int16_t*>(adc->RESULT.PTR) = fakeClamp(); }
  } TASKS_SAMPLE = {this};
  uint32_t TASKS_START = 0, TASKS_STOP = 0;
  FakeEvent EVENTS_STARTED, EVENTS_END, EVENTS_STOPPED;
};
extern FakeAdc fakeAdc;
#define NRF_SAADC (&fakeAdc)
enum : uint32_t {
  SAADC_RESOLUTION_VAL_12bit = 2, SAADC_CH_PSELP_PSELP_AnalogInput0 = 1,
  SAADC_CH_CONFIG_RESP_Pos = 0, SAADC_CH_CONFIG_RESP_Bypass = 0, SAADC_CH_CONFIG_RESP_Pulldown = 1,
  SAADC_CH_CONFIG_GAIN_Pos = 8, SAADC_CH_CONFIG_GAIN_Gain1_6 = 0, SAADC_CH_CONFIG_REFSEL_Pos = 12, SAADC_CH_CONFIG_REFSEL_Internal = 0,
  SAADC_CH_CONFIG_TACQ_Pos = 16, SAADC_CH_CONFIG_TACQ_10us = 2, SAADC_CH_CONFIG_TACQ_40us = 5
};
