/**
 * Host stand-in for the slice of the Arduino core the firmware uses:
 * String, Serial, millis, delay, xTaskCreate and the XIAO pin names.
 */

#pragma once

#include <chrono>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

static const uint8_t D2 = 4;


class String {
public:
  String() = default;
  String(const char* text) : value(text ? text : "") {}
  String(std::string text) : value(std::move(text)) {}
  String(int number) : value(std::to_string(number)) {}

  const char* c_str() const { return value.c_str(); }
  unsigned int length() const { return value.size(); }

  int indexOf(const String& needle) const {
    auto at = value.find(needle.value);
    return at == std::string::npos ? -1 : static_cast<int>(at);
  }

  String& operator+=(const String& other) { value += other.value; return *this; }
  friend String operator+(String left, const String& right) { return left += right; }
  friend String operator+(const char* left, const String& right) { return String(left) += right; }

  std::string value;
};


struct SerialPort {
  void begin(unsigned long) {}
  void print(const String& text) { std::fputs(text.c_str(), stdout); }
  void println(const String& text = "") { std::printf("%s\n", text.c_str()); }

  void printf(const char* format, ...) {
    va_list args;
    va_start(args, format);
    std::vprintf(format, args);
    va_end(args);
  }
};

inline SerialPort Serial;


inline uint32_t millis() {
  static auto start = std::chrono::steady_clock::now();
  auto elapsed = std::chrono::steady_clock::now() - start;
  return std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
}

inline void delay(uint32_t ms) {
  std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}


/**
 * Runs a FreeRTOS-style task on its own thread. Stack size and priority mean nothing here.
 * @example xTaskCreate(sendForever, "sonos", 8192, nullptr, 1, nullptr);
 */
inline int xTaskCreate(void (*task)(void*), const char*, uint32_t, void* parameter, unsigned, void*) {
  std::thread(task, parameter).detach();
  return 1;
}
