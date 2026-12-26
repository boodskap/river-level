// Tests of the arithmetic and the rules. Runs on a computer: tests/run.sh
#include <cstdio>
#include <initializer_list>

#include "../firmware/river_level/river_math.h"

using namespace river;
static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static int32_t feed(FrameReader& r, int mm, bool spoil = false) {
  const uint8_t f[3] = {0xFF, static_cast<uint8_t>(mm >> 8), static_cast<uint8_t>(mm)};
  for (uint8_t b : f) CHECK(r.take(b) == kUnknown);
  return r.take(static_cast<uint8_t>(f[0] + f[1] + f[2] + (spoil ? 1 : 0)));
}
static int32_t line(LineReader& r, const char* text) {
  int32_t mm = kUnknown;
  for (; *text; text++) {
    const int32_t v = r.take(static_cast<uint8_t>(*text));
    if (v != kUnknown) mm = v;
  }
  return mm;
}

int main() {
  // The maker's own example: FF 07 A1 A7 is 1953 mm
  FrameReader r;
  CHECK(r.take(0xFF) == kUnknown && r.take(0x07) == kUnknown && r.take(0xA1) == kUnknown && r.take(0xA7) == 1953);
  CHECK(feed(r, 280) == 280);
  CHECK(feed(r, 7500) == 7500);
  CHECK(feed(r, 1000, true) == kUnknown);
  CHECK(feed(r, 1000) == 1000);
  // Started in the middle of a frame, also where a byte of the distance is 0xFF
  for (int mm = 280; mm <= 7500; mm += 7) {
    for (int from = 1; from < 4; from++) {
      FrameReader late;
      const uint8_t f[4] = {0xFF, static_cast<uint8_t>(mm >> 8), static_cast<uint8_t>(mm), static_cast<uint8_t>(0xFF + (mm >> 8) + mm)};
      int right = 0, wrong = 0;
      for (int i = from; i < 4 * 6; i++) {
        const int32_t v = late.take(f[i % 4]);
        if (v == mm) right++;
        else if (v != kUnknown && v <= 7500) wrong++;
      }
      // 511 mm (FF 01 FF FF) then reads as 65281, which is thrown away as too far. It takes a sensor that
      // was on before we listened, and ours is switched on afterwards.
      CHECK((right >= 2 || mm == 511) && wrong <= 1);
    }
  }

  LineReader l;
  CHECK(line(l, "R1234\r") == 1234);
  CHECK(line(l, "34\rR0300\r") == 300);
  CHECK(line(l, "R12x4\r") == kUnknown);
  CHECK(line(l, "R123\r") == kUnknown);
  CHECK(line(l, "R12345\r") == kUnknown);
  CHECK(line(l, "R5000\r") == 5000);

  int32_t a[] = {2000, 2010, 1990, 900, 2005, 7000, 1995};
  CHECK(judge(a, 7, 5, 200) == 2000);
  int32_t b[] = {2000, 2010, 1990, 2000};
  CHECK(judge(b, 4, 5, 200) == kUnknown);
  int32_t c[] = {1000, 1500, 2000, 2500, 3000, 3500, 4000};
  CHECK(judge(c, 7, 5, 200) == kUnknown);
  CHECK(judge(c, 0, 0, 200) == kUnknown);

  CHECK(levelTenths(5000, 5000, 1000) == 0 && levelTenths(6000, 5000, 1000) == 0);
  CHECK(levelTenths(1000, 5000, 1000) == 1000 && levelTenths(500, 5000, 1000) == 1000);
  CHECK(levelTenths(3000, 5000, 1000) == 500 && levelTenths(4000, 5000, 1000) == 250);
  CHECK(levelTenths(4999, 5000, 1000) == 0 && levelTenths(3000, 1000, 1000) == kUnknown && levelTenths(3000, 1000, 5000) == kUnknown);
  CHECK(levelTenths(50, 100000, 99999) == 1000);

  // Rising: 25 mm in five minutes are 300 mm an hour. Across the clock's wrap, too.
  for (uint32_t t0 : {0u, 0xFFFFFFFFu - 700000u}) {
    RiseWatch w;
    for (int i = 0; i < 12; i++) {
      const uint32_t now = t0 + i * 300000u;
      w.add(3000 - 25 * i, now);
      CHECK(w.mmPerHour(now) == (i < 3 ? kUnknown : 300));
    }
  }
  // One boat does not change it, and falling water is negative
  RiseWatch w;
  for (int i = 0; i < 7; i++) w.add(i == 4 ? 1200 : 3000 + 10 * i, i * 300000u);
  CHECK(w.mmPerHour(1800000) >= -150 && w.mmPerHour(1800000) <= -100);
  // Echoes that jump by 1 cm either way look like less than 100 mm an hour
  RiseWatch jitter;
  const int noise[] = {10, -10, 8, -9, 10, -7, 9, -10, 10, -4, 6, -10};
  for (int i = 0; i < 12; i++) {
    jitter.add(3000 + noise[i], i * 300000u);
    const int32_t v = jitter.mmPerHour(i * 300000u);
    CHECK(v == kUnknown || (v < 100 && v > -100));
  }
  // Repeated looks replace each other, and old ones are forgotten
  RiseWatch quick;
  for (int i = 0; i < 100; i++) quick.add(3000 - i, i * 30000u);
  CHECK(quick.mmPerHour(99 * 30000u) == kUnknown || quick.mmPerHour(99 * 30000u) > 0);
  CHECK(w.mmPerHour(1800000 + 40 * 60000u) == kUnknown);
  RiseWatch flood;  // every two minutes: more looks than there is room for
  for (int i = 0; i < 60; i++) flood.add(7000 - 100 * i, i * 120000u);
  CHECK(flood.mmPerHour(59 * 120000u) == 3000);

  HighWatch h;
  h.update(1499, kUnknown, 1500, 300);
  h.update(1499, kUnknown, 1500, 300);
  CHECK(!h.high() && h.unsure());
  h.update(1600, 0, 1500, 300);  // one look says no: start again
  CHECK(!h.high() && !h.unsure());
  for (int i = 0; i < 3; i++) h.update(1499, 0, 1500, 300);
  CHECK(h.high());
  for (int i = 0; i < 50; i++) h.update(kUnknown, kUnknown, 1500, 300);  // no echo never ends it
  CHECK(h.high());
  for (int i = 0; i < 9; i++) h.update(1540, 0, 1500, 300);  // not far enough back
  CHECK(h.high());
  for (int i = 0; i < 3; i++) h.update(1550, 0, 1500, 300);
  CHECK(!h.high());
  for (int i = 0; i < 9; i++) h.update(3000, 300, 1500, 300);
  CHECK(!h.high());
  for (int i = 0; i < 3; i++) h.update(3000, 301, 1500, 300);
  CHECK(h.high());
  for (int i = 0; i < 9; i++) h.update(3000, 250, 1500, 300);
  CHECK(h.high());
  for (int i = 0; i < 3; i++) h.update(3000, 240, 1500, 300);
  CHECK(!h.high());

  FaultWatch f;
  f.update(false), f.update(false);
  CHECK(!f.fault());
  f.update(false);
  CHECK(f.fault());
  f.update(true);
  CHECK(!f.fault());

  std::printf(failures ? "%d checks failed\n" : "river_math.h: all checks passed\n", failures);
  return failures != 0;
}
