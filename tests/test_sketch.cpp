// Runs the sketch itself against a pretend river. Runs on a computer: tests/run.sh
#include <cstdio>

#include "river_level.ino"

uint32_t fakeMs = 0, fakePoweredAt = 0, fakeOnMs = 0;
bool fakePower = false;
uint16_t fakeBatteryMv = 4000;
int32_t fakeHighMm = 0;
FakeSerial Serial1;

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

// ---------- The river and the sensor over it ----------
enum Sensor { kWorks, kSilent, kGarbage };
static Sensor sensor = kWorks;
static double waterMm = 3000, mmPerHour = 0;  // distance down, and how fast it comes nearer
static uint32_t waterSince = 0;
static double waterNow() { return waterMm - mmPerHour * (fakeMs - waterSince) / 3600000.0; }
static void water(double mm, double speed = 0) { waterMm = mm, mmPerHour = speed, waterSince = fakeMs; }
static uint32_t taken = 0, takenSince = 0;
int FakeSerial::available() {
  if (!on || !fakePower || sensor == kSilent) return 0;
  CHECK(rx == D7 && tx != D6);  // sending on D6 would fight with the power switch
  if (takenSince != fakePoweredAt) takenSince = fakePoweredAt, taken = 0;
  const uint32_t ms = fakeMs - fakePoweredAt;
  const uint32_t frames = ms < 500 ? 0 : (ms - 500) / 300;  // one frame every 0.3 s
  return static_cast<int>(frames * 4 - taken);
}
int FakeSerial::read() {
  const uint32_t frame = taken / 4;
  const int jitter = frame % 3 == 0 ? 6 : frame % 3 == 1 ? -5 : 1;
  int mm = static_cast<int>(waterNow() + 0.5) + jitter;
  if (mm < 280) mm = 280;
  const uint8_t f[4] = {0xFF, static_cast<uint8_t>(mm >> 8), static_cast<uint8_t>(mm), static_cast<uint8_t>(0xFF + (mm >> 8) + mm)};
  const uint8_t b = f[taken++ % 4];
  return sensor == kGarbage ? b ^ 0x5A : b;
}

// ---------- The shared part ----------
static bool receiverThere = true;
static int early = 0;
static uint32_t earlyAt = 0;
static sensorlink::Report last;
static void round() {
  last = sensorlink::Report();
  measure(last, 25);
  delay(400);  // the radio
  reported(receiverThere);
}
// Sleeps and reports as sensor_node.h does.
static void hours(double h) {
  const uint32_t start = fakeMs, ms = static_cast<uint32_t>(h * 3600000);
  uint32_t rounded = fakeMs;
  while (fakeMs - start < ms) {
    if (fakeMs - rounded >= 5000 && reportNow()) {
      early++;
      earlyAt = fakeMs;
      round();
      rounded = fakeMs;
    } else if (fakeMs - rounded >= 900000) {
      round();
      rounded = fakeMs;
    }
    CHECK(!fakePower && !Serial1.on);  // never left on: it would drain the battery
    delay(2000);
  }
}
static int32_t value(uint8_t code) { return last.values.get(code, -99999); }
using namespace sensorlink;

int main() {
  CHECK(PRODUCT == kRiverProduct);
  setup();
  CHECK(!fakePower);
  round();
  CHECK(value(kDistance) >= 2995 && value(kDistance) <= 3006 && value(kLevel) >= 498 && value(kLevel) <= 502);
  CHECK(value(kWaterHigh) == 0 && value(kSensorFault) == 0 && value(kRising) == -99999);
  CHECK(last.values.list[0].code == kLevel && last.values.list[1].code == kDistance);

  // A quiet day: the speed shows, no warning, and the sensor is on for a small part of the time
  fakeOnMs = 0;
  hours(24);
  CHECK(value(kRising) >= -20 && value(kRising) <= 20 && value(kWaterHigh) == 0 && early == 0);
  const double onShare = fakeOnMs / (24 * 3600000.0);
  CHECK(onShare > 0.005 && onShare < 0.02);

  // Rises slowly up to the limit of 1500 mm
  water(1700);
  hours(2);
  CHECK(value(kWaterHigh) == 0);
  early = 0;
  water(1700, 150);
  hours(1);
  CHECK(value(kWaterHigh) == 0);
  hours(1);
  CHECK(value(kWaterHigh) == 1 && early == 1 && waterNow() < 1500);
  // and falls again
  water(1700, -20);
  hours(1);
  CHECK(value(kWaterHigh) == 0 && early == 2);

  // A sudden flood from far below the limit: the speed alone gives the warning
  water(4000);
  hours(2);
  early = 0;
  water(4000, 600);
  const uint32_t from = fakeMs;
  hours(1);
  CHECK(value(kWaterHigh) == 1 && early == 1 && value(kRising) > 450 && value(kRising) < 750);
  std::printf("Rising by 600 mm/h is told after %.0f minutes\n", (earlyAt - from) / 60000.0);
  CHECK(earlyAt - from < 35 * 60000u);
  // The water comes closer than the sensor can see. It loses the echo, and the warning stays
  water(280);
  sensor = kSilent;
  hours(6);
  CHECK(value(kWaterHigh) == 1 && value(kSensorFault) == 1 && value(kDistance) == -99999 && value(kLevel) == -99999);
  sensor = kWorks;
  water(4000);
  hours(2);
  CHECK(value(kWaterHigh) == 0 && value(kSensorFault) == 0);

  // A sensor that breaks while the water is low: a fault, and no word about the water
  early = 0;
  sensor = kGarbage;
  hours(1);
  CHECK(value(kSensorFault) == 1 && early == 1 && value(kWaterHigh) == -99999);
  sensor = kWorks;
  hours(1);
  CHECK(value(kSensorFault) == 0 && value(kWaterHigh) == 0 && early == 2);

  // A boat under the bridge for four minutes gives at most one odd reading and no warning
  early = 0;
  water(1000);
  delay(240000);
  water(4000);
  hours(2);
  CHECK(early == 0 && value(kWaterHigh) == 0);

  // Nobody hears the warning: it is told again later
  early = 0;
  receiverThere = false;
  water(1200);
  hours(0.5);
  CHECK(early > 1);
  receiverThere = true;
  hours(0.5);
  CHECK(value(kWaterHigh) == 1);
  const int told = early;
  hours(3);
  CHECK(early == told);

  // An empty battery: the sensor stays off
  fakeBatteryMv = 3200;
  hours(0.2);
  fakeOnMs = 0;
  for (int i = 0; i < 3600; i++) {
    CHECK(!reportNow());
    delay(2000);
  }
  CHECK(fakeOnMs == 0);

  std::printf(failures ? "%d checks failed\n" : "river_level.ino: all checks passed\n", failures);
  return failures != 0;
}
