/**
 * Host stand-in for the ESP32 WiFi object. The host is always online,
 * so joining succeeds at once and the address names the simulator.
 */

#pragma once

#include "Arduino.h"

enum WiFiMode { WIFI_STA };
enum WiFiStatus { WL_DISCONNECTED, WL_CONNECTED };

struct IPAddress {
  String toString() const { return "this Mac (simulator)"; }
};

struct WiFiRadio {
  void mode(WiFiMode) {}
  void setSleep(bool) {}
  void setAutoReconnect(bool) {}
  void begin(const char*, const char*) {}
  WiFiStatus status() const { return WL_CONNECTED; }
  IPAddress localIP() const { return {}; }
};

inline WiFiRadio WiFi;
