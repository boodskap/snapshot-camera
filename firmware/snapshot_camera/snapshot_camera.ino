// Snapshot camera, the half that never sleeps deeply: Seeed XIAO nRF52840 + Wio-SX1262 + an AM312
// infrared motion module. When something moves it switches on the camera board, which sends one
// picture over the home's Wi-Fi and loses its power again. By LoRa it only tells that something
// moved, never a picture. The camera board's own program is in firmware/camera_eye.
// Sleeping, radio, LoRaWAN and settings are in sensor_node.h, which every sensor product shares.
#include "sensor_node.h"

#include "camera_switch.h"
#include "motion_watch.h"
#include "photo_plan.h"

MotionWatch watch(D7);
CameraSwitch camera(D6, D0);
PhotoPlan plan({PHOTO_GAP_S, PHOTOS_PER_VISIT, PHOTOS_SAVED_UP, PHOTO_EARNED_S, PHOTO_REST_S});
uint32_t lookedAt = 0;
bool toldFault = false, sendingFault = false;

void look() {
  watch.look(setting(sensorlink::kHoldMin) * 60000UL);
  // The limit is for the jump that the board's clock makes every seven weeks.
  uint32_t step = millis() - lookedAt;
  if (step > 60000) step = 60000;
  lookedAt = millis();
  plan.look(step, watch.motion(), watch.times());
}

void prepareSensor() {
  camera.begin();  // first of all, so that the camera stays off
  watch.begin();
  lookedAt = millis();
}

// sensor_node.h asks this every SLEEP_STEP_MS while the sensor sleeps. The picture comes first and
// does not depend on LoRa. While it is taken, up to 25 s, nothing else happens.
bool reportNow() {
  look();
  if (setting(sensorlink::kSwitchOn) == 1 && plan.due() && readBatteryMv() >= CAMERA_MIN_MV) {
    plan.tried(camera.take());
    look();
  }
  return (watch.news() || plan.fault() != toldFault) && readBatteryMv() >= BATTERY_STOP_MV;
}

void measure(sensorlink::Report& report, float) {
  look();
  watch.sending();
  sendingFault = plan.fault();
  // For the first minute after power-up the module gives false signals, so motion is left out.
  if (watch.ready()) report.values.add(sensorlink::kMotion, watch.motion());
  report.values.add(sensorlink::kPhotos, plan.sent());
  report.values.add(sensorlink::kSwitchedOn, setting(sensorlink::kSwitchOn) == 1);
  report.values.add(sensorlink::kSensorFault, sendingFault);
}

void reported(bool delivered) {
  watch.sent(delivered);
  if (delivered) toldFault = sendingFault;
}

void setup() { beginNode(); }
void loop() { runNode(); }
