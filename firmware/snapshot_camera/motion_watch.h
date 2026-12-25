// Watches a small infrared motion module with a digital output, such as an AM312. Keeps "motion"
// on until nothing has moved for a while, counts how often it began, and says when there is
// something new to report. It knows nothing about the radio.
#pragma once
#include <Arduino.h>
#include <stdint.h>

class MotionWatch {
 public:
  // The module's output goes to this pin, with 100 k from the pin to GND.
  explicit MotionWatch(uint8_t pin) : pin_(pin) {}

  void begin() {
    // No pull from the chip: its 13 k would load the module's weak output.
    pinMode(pin_, INPUT);
    lookedAt_ = millis();
  }

  // Looks at the module. Call it at least every 2 s. holdMs: motion ends when nothing has moved
  // for this long.
  void look(uint32_t holdMs) {
    const uint32_t now = millis();
    // A step is never longer than a radio round. The limit is for the jump that the board's
    // clock makes every seven weeks.
    uint32_t step = now - lookedAt_;
    if (step > kLongestStep) step = kLongestStep;
    lookedAt_ = now;
    stillMs_ = stillMs_ > kLongest ? stillMs_ : stillMs_ + step;

    if (ignoreMs_ > step) {
      ignoreMs_ -= step;
    } else {
      ignoreMs_ = 0;
      now_.ready = true;
      if (digitalRead(pin_) == HIGH) {
        stillMs_ = 0;
        if (!now_.motion) {
          now_.motion = true;
          now_.times++;
        }
      }
    }
    if (now_.motion && stillMs_ >= holdMs) now_.motion = false;
  }

  bool ready() const { return now_.ready; }    // false while the module settles after power-up
  bool motion() const { return now_.motion; }
  uint32_t times() const { return now_.times; }  // how often motion began since power-up

  // True while the receiver has not heard the latest. Motion that was over before it could be
  // reported counts too.
  bool news() const { return !everTold_ || !(now_ == told_); }

  // Call sending() when a report is made up, and sent() when it is known whether it arrived.
  void sending() { onItsWay_ = now_; }
  void sent(bool arrived) {
    // The radio can set off a motion module. Do not listen until such a signal is over.
    if (ignoreMs_ < kAfterRadioMs) ignoreMs_ = kAfterRadioMs;
    lookedAt_ = millis();  // the wait begins now, not when the module was last looked at
    if (!arrived) return;
    told_ = onItsWay_;
    everTold_ = true;
  }

 private:
  static constexpr uint32_t kSettleMs = 60000, kAfterRadioMs = 5000;
  static constexpr uint32_t kLongest = 0x7FFFFFFF, kLongestStep = 60000;

  struct State {
    bool ready = false, motion = false;
    uint32_t times = 0;
    bool operator==(const State& o) const { return ready == o.ready && motion == o.motion && times == o.times; }
  };

  const uint8_t pin_;
  bool everTold_ = false;
  State now_, onItsWay_, told_;
  uint32_t ignoreMs_ = kSettleMs, stillMs_ = 0, lookedAt_ = 0;
};
