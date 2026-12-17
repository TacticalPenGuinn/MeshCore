#pragma once

#include <Arduino.h>

// Host (Flipper / phone) battery pushed over companion serial.
// UART has no link-sense; freshness window stands in for disconnect.

#ifndef HOST_BATTERY_FRESH_MS
#define HOST_BATTERY_FRESH_MS 90000UL // 90 seconds
#endif

class HostBatteryState {
  bool _valid = false;
  uint8_t _percent = 0;
  uint16_t _millivolts = 0;
  uint32_t _updated_ms = 0;

public:
  void set(uint8_t percent, uint16_t millivolts = 0) {
    _percent = percent;
    _millivolts = millivolts;
    _updated_ms = millis();
    _valid = true;
  }

  void clear() {
    _valid = false;
    _percent = 0;
    _millivolts = 0;
    _updated_ms = 0;
  }

  bool isFresh() const {
    if (!_valid) return false;
    return (millis() - _updated_ms) <= HOST_BATTERY_FRESH_MS;
  }

  // Drop stale host value (Flipper unplugged / stopped updating).
  void expireIfStale() {
    if (_valid && !isFresh()) clear();
  }

  uint8_t getPercent() const { return _percent; }
  uint16_t getMilliVolts() const { return _millivolts; }
};

extern HostBatteryState host_battery;
