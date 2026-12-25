// Just enough of the ESP32's Arduino, camera, storage and network to run camera_eye.ino on a
// computer. The network calls are real, so they reach the real album program.
#pragma once
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

#define ARDUINO_USB_MODE 1
#define ARDUINO_USB_CDC_ON_BOOT 1
#define BOARD_HAS_PSRAM

enum { LOW, HIGH, INPUT, OUTPUT, D1 = 2 };
extern uint32_t fakeMs, highMs;
extern int answerPin;
inline uint32_t millis() { return fakeMs; }
inline void delay(uint32_t ms) { fakeMs += ms; if (answerPin) highMs += ms; }
inline void pinMode(uint8_t, uint8_t) {}
inline void digitalWrite(uint8_t pin, int value) { if (pin == D1) answerPin = value; }
inline void* ps_malloc(size_t size) { return malloc(size); }

class String {
 public:
  String(const char* text = "") : text_(text) {}
  const char* c_str() const { return text_.c_str(); }
 private:
  std::string text_;
};
class IPAddress {
 public:
  IPAddress(int a, int b, int c, int d) : text_(std::to_string(a) + "." + std::to_string(b) + "." + std::to_string(c) + "." + std::to_string(d)) {}
  String toString() const { return String(text_.c_str()); }
 private:
  std::string text_;
};

struct HWCDC {
  static bool isPlugged();
  explicit operator bool() const { return true; }
  void begin(int) {}
  int available();
  char read();
  void println(const char* text);
  template <typename... T> void printf(const char* format, T... values) {
    char line[300];
    snprintf(line, sizeof(line), format, values...);
    print(line);
  }
  void print(const char* text);
};
extern HWCDC Serial;
