// Runs the sketch of the always-on board against a pretend motion module and a pretend camera.
// Runs on a computer: tests/run.sh
#include <cstdio>

#include "snapshot_camera.ino"

uint32_t fakeMs = 0;
uint16_t fakeBatteryMv = 4000;
int32_t fakeSwitchOn = 1;

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static uint32_t signalAt = 0, signalMs = 0;  // the motion module
static void move(uint32_t ms = 2000) { signalAt = millis(); signalMs = ms; }

// The camera: takes six seconds, then answers with a signal of answerMs. 0: says nothing.
static bool powered = false, stuckHigh = false, glitch = false;
static uint32_t poweredAt = 0, answerMs = 200, takes = 0, longestOn = 0;
int fakeRead(uint8_t pin) {
  if (pin == D7) return millis() - signalAt < signalMs ? HIGH : LOW;
  if (pin != D0) return LOW;
  if (stuckHigh) return HIGH;
  if (!powered) return LOW;
  const uint32_t t = millis() - poweredAt;
  if (glitch && t < 50) return HIGH;
  return t >= 6000 && t < 6000 + answerMs ? HIGH : LOW;
}
void fakeWrite(uint8_t pin, int value) {
  if (pin != D6) return;
  if (value && !powered) { poweredAt = millis(); takes++; }
  if (!value && powered && millis() - poweredAt > longestOn) longestOn = millis() - poweredAt;
  powered = value;
}

static bool receiverThere = true;
static int early = 0;
static uint32_t lastRoundAt = 0;
static sensorlink::Report last;
static void round() {
  last = sensorlink::Report();
  measure(last, 25);
  delay(400);
  reported(receiverThere);
  lastRoundAt = millis();
}
static void sleepMs(uint32_t ms) {
  const uint32_t start = millis();
  while (millis() - start < ms) {
    if (reportNow() && millis() - lastRoundAt >= 5000) { early++; round(); }
    CHECK(!powered);  // never left on between two looks
    delay(SLEEP_STEP_MS);
  }
}
static int32_t value(uint8_t code) { return last.values.get(code, -1); }

int main() {
  setup();
  CHECK(!powered);
  // The module's false signals after power-up take no picture
  move(20000);
  round();
  sleepMs(70000);
  CHECK(takes == 0 && value(sensorlink::kMotion) == 0 && value(sensorlink::kPhotos) == 0);

  // One short movement: a picture, and then the report about it
  early = 0;
  move();
  sleepMs(8000);
  CHECK(takes == 1 && early == 1);
  CHECK(value(sensorlink::kMotion) == 1 && value(sensorlink::kPhotos) == 1 && value(sensorlink::kSwitchedOn) == 1 && value(sensorlink::kSensorFault) == 0);
  CHECK(last.values.list[0].code == sensorlink::kMotion);
  // Over after three minutes. Two more pictures follow while motion is on, a minute apart
  sleepMs(4 * 60000);
  CHECK(takes == 3 && early == 2 && value(sensorlink::kMotion) == 0 && value(sensorlink::kPhotos) == 3);

  // Somebody who stays is still only three pictures
  takes = 0;
  for (int i = 0; i < 20; i++) { move(); sleepMs(2 * 60000); }
  CHECK(takes == 3);
  sleepMs(4 * 60000);

  // Pictures switched off: motion is told, and the camera never gets power
  fakeSwitchOn = 0;
  takes = 0;
  move();
  sleepMs(10 * 60000);
  CHECK(takes == 0 && value(sensorlink::kSwitchedOn) == 0);
  fakeSwitchOn = 1;

  // The receiver is away: pictures do not depend on it
  receiverThere = false;
  move();
  sleepMs(10000);
  CHECK(takes == 1);
  receiverThere = true;
  sleepMs(5 * 60000);

  // A battery that is too low for the camera still tells about motion
  fakeBatteryMv = 3600;
  takes = 0, early = 0;
  move();
  sleepMs(3000);
  CHECK(takes == 0 && early == 1 && value(sensorlink::kMotion) == 1);
  sleepMs(5 * 60000);
  fakeBatteryMv = 4000;

  // Noise while the camera starts is no answer
  glitch = true;
  const uint32_t before = plan.sent();
  move();
  sleepMs(7000);
  CHECK(plan.sent() == before + 1);
  glitch = false;
  sleepMs(6 * 60000);

  // "Not sent" three times: a fault, and then a rest of half an hour
  answerMs = 600;
  takes = 0;
  move();
  sleepMs(4 * 60000);
  CHECK(takes == 3 && value(sensorlink::kSensorFault) == 1);
  move();
  sleepMs(4 * 60000);
  CHECK(takes == 3);
  sleepMs(30 * 60000);
  // The next picture that arrives ends the fault, and that is told at once
  answerMs = 200;
  move();
  sleepMs(10000);
  CHECK(takes == 4 && value(sensorlink::kSensorFault) == 0);
  sleepMs(10 * 60000);

  // A dead camera, one that is stuck, and one whose wire is always high: power is always cut
  sleepMs(10u * 3600000);  // earn pictures again
  answerMs = 0;
  longestOn = 0;
  move();
  sleepMs(4 * 60000);
  CHECK(value(sensorlink::kSensorFault) == 1 && longestOn >= 25000 && longestOn < 25100 && !powered);
  sleepMs(40 * 60000);
  answerMs = 60000;
  longestOn = 0;
  move();
  sleepMs(30000);
  CHECK(longestOn < 7200 && value(sensorlink::kSensorFault) == 1);
  sleepMs(40 * 60000);
  stuckHigh = true;
  takes = 0;
  move();
  sleepMs(30000);
  CHECK(takes == 0 && !powered);
  stuckHigh = false;
  answerMs = 200;
  sleepMs(3600000);

  // A busy day: a visit every five minutes. The battery is spared
  sleepMs(10u * 3600000);
  takes = 0;
  for (int i = 0; i < 24 * 12; i++) { move(); sleepMs(5 * 60000); }
  CHECK(takes >= 60 && takes <= 15 + 49);

  std::printf(failures ? "%d checks failed\n" : "All checks of the always-on board passed\n", failures);
  return failures != 0;
}
