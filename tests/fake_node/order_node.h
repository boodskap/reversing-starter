// Stands in for the shared order_node.h and sensor_node.h: settings, and no radio.
#pragma once
#include <map>

#include "Arduino.h"
#include "config.h"
#include "order_link.h"

void prepareSensor();
void measure(sensorlink::Report& report, float chipC);
bool reportNow();
void reported(bool delivered);
void obeyOrder(const sensorlink::UnitOrder& order, sensorlink::UnitReply& reply);
uint8_t unitState();

extern std::map<uint8_t, int32_t> fakeSettings;  // what differs from config.h
inline int32_t setting(uint8_t code) {
  if (fakeSettings.count(code)) return fakeSettings[code];
  for (const sensorlink::Item& i : PRODUCT_SETTINGS) if (i.code == code) return i.value;
  return 0;
}
inline void beginNode() { prepareSensor(); }
inline void runNode() {}
