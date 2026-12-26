// Just enough of Arduino to run the sketch on a computer. Time passes only in delay().
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum { LOW, HIGH, INPUT, OUTPUT, D6 = 6, D7 = 7, LED_BLUE = 12 };
extern uint32_t fakeMs;
extern bool fakePower;  // the pin that feeds the sensor
extern uint32_t fakePoweredAt, fakeOnMs;
inline uint32_t millis() { return fakeMs; }
inline void delay(uint32_t ms) {
  fakeMs += ms;
  if (fakePower) fakeOnMs += ms;
}
inline void pinMode(uint8_t, uint8_t) {}
inline void digitalWrite(uint8_t pin, uint8_t level) {
  if (pin != D6) return;
  if (level == HIGH && !fakePower) fakePoweredAt = fakeMs;
  fakePower = level == HIGH;
}
// The ultrasonic sensor on the serial port. The test says what it sends.
struct FakeSerial {
  bool on = false;
  uint8_t rx = 0, tx = 0;
  void setPins(uint8_t r, uint8_t t) { rx = r; tx = t; }
  void begin(long) { on = true; }
  void end() { on = false; }
  int available();
  int read();
};
extern FakeSerial Serial1;
