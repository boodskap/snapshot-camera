// Gives the camera board power for one picture and waits until it says how that went. The camera
// has no power at any other time, so it cannot take a picture on its own.
//
// The camera answers with one HIGH signal on its wire: about 200 ms for "the album has it", and
// about 600 ms for "not sent". The camera's red light hangs on the camera's own 3.3 V and not on a
// pin, so no program can take a picture with the light off.
#pragma once
#include <Arduino.h>

#include "photo_plan.h"

class CameraSwitch {
 public:
  CameraSwitch(uint8_t powerPin, uint8_t answerPin) : power_(powerPin), answer_(answerPin) {}

  void begin() {
    pinMode(power_, OUTPUT);
    digitalWrite(power_, LOW);
    pinMode(answer_, INPUT);  // 100 k to GND holds it down
  }

  // Takes up to kLongestMs.
  Photo take() {
    // HIGH before the camera has power: pin D0 was not cut, or the camera runs from a USB cable.
    if (digitalRead(answer_) == HIGH) return Photo::kNoAnswer;
    digitalWrite(power_, HIGH);
    const Photo result = listen();
    digitalWrite(power_, LOW);
    return result;
  }

 private:
  static constexpr uint32_t kLongestMs = 25000, kStepMs = 10;
  // Shorter signals are noise from the camera starting up, longer ones a wiring fault.
  static constexpr uint32_t kShortestMs = 100, kBetweenMs = 400, kTooLongMs = 1000;

  Photo listen() {
    const uint32_t start = millis();
    uint32_t highMs = 0;
    while (millis() - start < kLongestMs) {
      delay(kStepMs);
      if (digitalRead(answer_) == HIGH) {
        highMs += kStepMs;
        if (highMs > kTooLongMs) return Photo::kNoAnswer;
      } else if (highMs >= kShortestMs) {
        return highMs < kBetweenMs ? Photo::kSent : Photo::kNotSent;
      } else {
        highMs = 0;
      }
    }
    return Photo::kNoAnswer;
  }

  const uint8_t power_, answer_;
};
