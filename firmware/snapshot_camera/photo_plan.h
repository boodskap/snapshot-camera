// Decides when a picture is due, so that a busy place cannot empty the battery, and remembers how
// the last tries went. It uses no Arduino code, so it can be tested on a computer.
#pragma once
#include <stdint.h>

enum class Photo : uint8_t {
  kSent,     // the album at home has it
  kNotSent,  // no Wi-Fi, no album, or the camera is not set up
  kNoAnswer  // the camera did not say anything: look at its wires
};

class PhotoPlan {
 public:
  struct Limits {
    uint32_t gapS;
    uint8_t perVisit, savedUp;
    uint32_t earnedS, restS;
  };
  explicit PhotoPlan(const Limits& limits) : limits_(limits), left_(limits.savedUp) {}

  // Call it often, with the time since the last call. visits: how often motion has begun.
  void look(uint32_t stepMs, bool motion, uint32_t visits) {
    sinceMs_ = sinceMs_ > kLongest ? sinceMs_ : sinceMs_ + stepMs;
    earnMs_ += stepMs;
    while (earnMs_ >= limits_.earnedS * 1000) {
      earnMs_ -= limits_.earnedS * 1000;
      if (left_ < limits_.savedUp) left_++;
    }
    motion_ = motion;
    if (visits != visits_) {
      visits_ = visits;
      thisVisit_ = 0;
    }
  }

  bool due() const {
    if (!motion_ || left_ == 0 || thisVisit_ >= limits_.perVisit) return false;
    if (failures_ >= kFaultAfter && sinceMs_ < limits_.restS * 1000) return false;
    return thisVisit_ == 0 || sinceMs_ >= limits_.gapS * 1000;
  }

  void tried(Photo result) {
    sinceMs_ = 0;
    left_--;
    thisVisit_++;
    if (result == Photo::kSent) {
      failures_ = 0;
      sent_++;
    } else if (failures_ < 255) {
      failures_++;
    }
  }

  uint32_t sent() const { return sent_; }                    // pictures at home since power-up
  bool fault() const { return failures_ >= kFaultAfter; }  // three tries in a row went wrong

 private:
  static constexpr uint8_t kFaultAfter = 3;
  static constexpr uint32_t kLongest = 0x7FFFFFFF;
  const Limits limits_;
  uint8_t left_, thisVisit_ = 0, failures_ = 0;
  uint32_t sinceMs_ = 0, earnMs_ = 0, visits_ = 0, sent_ = 0;
  bool motion_ = false;
};
