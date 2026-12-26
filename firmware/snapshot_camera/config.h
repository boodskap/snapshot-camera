// Settings built into this sensor. The parts marked SAME must match the receiver's config.h.
// The same program goes on every sensor: what differs from sensor to sensor (the link, the LoRaWAN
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
// receiver's web page, from the LoRaWAN gateway and over USB. Codes are in sensor_link.h.
constexpr sensorlink::ProductCode PRODUCT = sensorlink::kCameraProduct;
constexpr const char* PRODUCT_NAME = "Camera";
static const sensorlink::Item PRODUCT_SETTINGS[] = {
    {sensorlink::kPeriodS, 900},  // the "still here" report when nothing happens. Settings arrive with it
    {sensorlink::kHoldMin, 3},    // motion stays "yes" for this many minutes after the last movement
    {sensorlink::kSwitchOn, 1},   // 1: take pictures. 0: only tell about motion, the camera gets no power
};

// How often the motion module is looked at while the sensor sleeps. A picture comes about two to
// three seconds after the movement, so do not add much to that here.
#define SLEEP_STEP_MS 200

// How many pictures at most. They keep a busy place from emptying the battery.
constexpr uint32_t PHOTO_GAP_S = 60;         // between two pictures of the same visit
constexpr uint8_t PHOTOS_PER_VISIT = 3;      // a visit lasts until motion is over
constexpr uint8_t PHOTOS_SAVED_UP = 15;      // this many can come in a row
constexpr uint32_t PHOTO_EARNED_S = 1800;    // and then one more for every half hour: 48 a day
constexpr uint32_t PHOTO_REST_S = 1800;      // after three failures in a row, wait this long to try again
constexpr uint16_t CAMERA_MIN_MV = 3650;     // below this, no pictures: Wi-Fi takes strong bursts of current

// Battery limits for a 3.7 V lithium cell
constexpr uint16_t BATTERY_SAVE_MV = 3550;    // below this, report hourly
constexpr uint16_t BATTERY_STOP_MV = 3300;    // below this, send nothing until it is charged
constexpr uint16_t BATTERY_SAVE_PERIOD_S = 3600;
