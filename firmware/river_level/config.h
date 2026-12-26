// Settings built into the river level sensor. The parts marked SAME must match the receiver's config.h.
// The same program goes on every sensor: what differs from home to home (the link, the LoRaWAN
// keys and so on) is set over USB or by radio, and kept on the sensor.
#pragma once
#include <stdint.h>

#include "sensor_link.h"

// SAME: the key that every sensor starts with. It is public, so anybody could pose as your sensor with it.
// You need not change it here: give each sensor the key of your home over USB, which the receiver shows
// under "Add a sensor" on its page. For many units it can be quicker to put your own 16 numbers here.
constexpr uint8_t LINK_KEY[16] = {0x31, 0x9C, 0x47, 0xE0, 0x5B, 0x12, 0xAA, 0x6D,
                                  0x84, 0x3F, 0xC1, 0x70, 0x2E, 0xD9, 0x56, 0x0B};
// SAME: radio settings for the home receiver, inside India's licence-exempt 865-868 MHz band.
constexpr uint32_t LORA_HZ = 865402500;
constexpr uint32_t LORA_BANDWIDTH_HZ = 125000;
constexpr uint8_t LORA_SPREADING = 9;
constexpr uint8_t LORA_CODING = 7;
constexpr uint8_t LORA_SYNC = 0x12;
constexpr uint16_t LORA_PREAMBLE = 12;

constexpr uint32_t ANSWER_WAIT_MS = 1200;  // how long to listen for the receiver's answer

constexpr int8_t POWER_START_DBM = 14;
constexpr int8_t POWER_MIN_DBM = 2;
constexpr int8_t POWER_MAX_DBM = 20;

// LoRaWAN region: IN865, EU868, US915, AU915, AS923, AS923_2, AS923_3, AS923_4, KR920 or CN470.
// US915 and AU915 usually need sub-band 2, CN470 sub-band 1, the others 0.
#define LORAWAN_REGION IN865
constexpr uint8_t LORAWAN_SUB_BAND = 0;
constexpr uint8_t LORAWAN_PORT = 1;
// The Things Network allows 30 s of sending a day, which is 1250 ms an hour.
constexpr uint32_t LORAWAN_AIRTIME_MS_PER_HOUR = 1250;

// What this product is, and its settings with their first values. They can be changed on the
// receiver's web page, from the LoRaWAN gateway and over USB. The distances are measured from the
// sensor down to the water, so a smaller number means higher water.
constexpr sensorlink::ProductCode PRODUCT = sensorlink::kRiverProduct;
constexpr const char* PRODUCT_NAME = "River level sensor";
static const sensorlink::Item PRODUCT_SETTINGS[] = {
    {sensorlink::kPeriodS, 900},
    {sensorlink::kEmptyMm, 5000},      // distance to the water at its lowest: level 0 percent
    {sensorlink::kFullMm, 1000},       // and at its highest: 100 percent
    {sensorlink::kHighWaterMm, 1500},  // warn when the water is nearer than this
    {sensorlink::kHighRiseMmh, 300},   // and when it rises faster than this, in mm an hour
};

// The ultrasonic sensor. Which one is it?
// 0: DYP-A01, A02, A07 or A16 in the version that sends four bytes over UART (DFRobot A01NYUB, A02YYUW)
// 1: MaxBotix HRXL-MaxSonar with TTL serial output, such as MB7389
#define SENSOR_KIND 0
#if SENSOR_KIND == 1
#define SENSOR_READER river::LineReader
constexpr int32_t SENSOR_NEAREST_MM = 320;    // it says 300 for everything that is nearer
constexpr int32_t SENSOR_FARTHEST_MM = 4900;  // and 5000 when it sees nothing
#else
#define SENSOR_READER river::FrameReader
constexpr int32_t SENSOR_NEAREST_MM = 290;  // the A01's blind zone ends at 280
constexpr int32_t SENSOR_FARTHEST_MM = 7450;
#endif

constexpr uint32_t LOOK_MS = 5000;        // the sensor is on for this long at most
constexpr size_t READINGS_PER_LOOK = 11;  // or until it has this many readings
constexpr size_t FEWEST_READINGS = 5;     // fewer are no answer
constexpr size_t SKIP_FIRST = 2;
constexpr int32_t MOST_SPREAD_MM = 200;   // the middle half of them must agree this well

constexpr uint32_t LOOK_EVERY_MS = 300000;  // between reports it looks this often
constexpr uint32_t LOOK_FLOOD_MS = 120000;  // and this often while the water is high or rises fast
constexpr uint32_t LOOK_CONFIRM_MS = 30000;  // a change has to show three times

// Battery limits for a 3.7 V lithium cell
constexpr uint16_t BATTERY_SAVE_MV = 3550;    // below this, report hourly
constexpr uint16_t BATTERY_STOP_MV = 3300;    // below this, stop measuring and wait for sun
constexpr uint16_t BATTERY_SAVE_PERIOD_S = 3600;
