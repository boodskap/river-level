// Solar river level sensor: Seeed XIAO nRF52840 + Wio-SX1262 + a waterproof ultrasonic sensor.
// It hangs over the water, measures the distance down to it, and works out the level and how fast it
// rises. Sleeping, radio, LoRaWAN and settings are in sensor_node.h, which every sensor product shares.
#include "sensor_node.h"
#include "river_math.h"

constexpr uint8_t PIN_SENSOR_POWER = D6;  // two transistors: HIGH gives the sensor the battery's voltage
constexpr uint8_t PIN_SENSOR_DATA = D7;   // the sensor's TX, through two resistors that also hold it LOW while it is off
// The serial port also wants a pin to send on, and D6 would be its own choice. The blue light gets it
// instead: that pin only rests at HIGH, which is "off" for the light. We never send anything.
constexpr uint8_t PIN_NOT_USED = LED_BLUE;

river::RiseWatch riseWatch;
river::HighWatch highWatch;
river::FaultWatch faultWatch;

int32_t distanceMm = river::kUnknown;  // of the last look
int32_t rise = river::kUnknown;        // mm an hour
bool haveLook = false;
uint32_t lookedAt = 0;

bool highTold = false, faultTold = false;  // as the receiver knows them
bool highSent = false, faultSent = false;  // as in the report on its way

int32_t readSensor() {
  int32_t readings[READINGS_PER_LOOK];
  size_t count = 0, skipped = 0;
  SENSOR_READER reader;
  Serial1.setPins(PIN_SENSOR_DATA, PIN_NOT_USED);
  Serial1.begin(9600);
  digitalWrite(PIN_SENSOR_POWER, HIGH);
  const uint32_t start = millis();
  while (count < READINGS_PER_LOOK && millis() - start < LOOK_MS) {
    if (!Serial1.available()) {
      delay(5);
      continue;
    }
    const int32_t mm = reader.take(static_cast<uint8_t>(Serial1.read()));
    if (mm == river::kUnknown) continue;
    if (skipped < SKIP_FIRST) skipped++;  // the sensor is still waking up
    else if (mm >= SENSOR_NEAREST_MM && mm <= SENSOR_FARTHEST_MM) readings[count++] = mm;
  }
  digitalWrite(PIN_SENSOR_POWER, LOW);
  Serial1.end();
  pinMode(PIN_SENSOR_DATA, INPUT);  // without the pull-up of the serial port
  return river::judge(readings, count, FEWEST_READINGS, MOST_SPREAD_MM);
}

void look() {
  distanceMm = readSensor();
  lookedAt = millis();
  haveLook = true;
  const bool good = distanceMm != river::kUnknown;
  if (good) riseWatch.add(distanceMm, lookedAt);
  rise = riseWatch.mmPerHour(lookedAt);
  faultWatch.update(good);
  highWatch.update(distanceMm, rise, setting(sensorlink::kHighWaterMm), setting(sensorlink::kHighRiseMmh));
}

// Soon again to confirm a change, more often in a flood, otherwise every few minutes.
uint32_t lookAgainMs() {
  if (highWatch.unsure()) return LOOK_CONFIRM_MS;
  const bool fast = rise != river::kUnknown && rise > setting(sensorlink::kHighRiseMmh) / 2;
  return highWatch.high() || fast ? LOOK_FLOOD_MS : LOOK_EVERY_MS;
}

// ---------- What every sensor product has to give ----------

void prepareSensor() {
  digitalWrite(PIN_SENSOR_POWER, LOW);
  pinMode(PIN_SENSOR_POWER, OUTPUT);
  digitalWrite(PIN_SENSOR_POWER, LOW);
  pinMode(PIN_SENSOR_DATA, INPUT);
}

void measure(sensorlink::Report& report, float chipC) {
  if (!haveLook || millis() - lookedAt >= LOOK_CONFIRM_MS) look();
  highSent = highWatch.high();
  faultSent = faultWatch.fault();
  if (distanceMm != river::kUnknown) {
    const int32_t level = river::levelTenths(distanceMm, setting(sensorlink::kEmptyMm), setting(sensorlink::kFullMm));
    if (level != river::kUnknown) report.values.add(sensorlink::kLevel, level);
    report.values.add(sensorlink::kDistance, distanceMm);
    if (rise != river::kUnknown) report.values.add(sensorlink::kRising, rise);
  }
  // With a fault nobody can say that the water is low, so then only a warning that is on is repeated.
  if (highSent || !faultSent) report.values.add(sensorlink::kWaterHigh, highSent);
  report.values.add(sensorlink::kSensorFault, faultSent);
  report.values.add(sensorlink::kTemperature, lroundf(chipC * 10));
}

// Asked every two seconds during sleep.
bool reportNow() {
  static bool tooEmpty = false;
  if (!haveLook || millis() - lookedAt >= lookAgainMs()) {
    // Leave the sensor off when the battery is nearly empty.
    tooEmpty = readBatteryMv() < BATTERY_STOP_MV;
    if (tooEmpty) lookedAt = millis();
    else look();
  }
  if (tooEmpty) return false;
  return highWatch.high() != highTold || faultWatch.fault() != faultTold;
}

void reported(bool delivered) {
  if (!delivered) return;
  highTold = highSent;
  faultTold = faultSent;
}

void setup() { beginNode(); }
void loop() { runNode(); }
