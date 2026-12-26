// Arithmetic and rules of the river level sensor. It uses no Arduino code, so it can also be tested
// on a computer.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace river {

constexpr int32_t kUnknown = INT32_MIN;

// ---------- What the sensor sends ----------

// DYP-A01 and its relatives send four bytes: 0xFF, the distance in mm (high byte first), and the sum
// of the first three. Feed it one byte at a time. It gives a distance once a whole frame is right.
class FrameReader {
 public:
  int32_t take(uint8_t byte) {
    if (have_ == 0 && byte != 0xFF) return kUnknown;
    frame_[have_++] = byte;
    if (have_ < 4) return kUnknown;
    const uint8_t sum = static_cast<uint8_t>(frame_[0] + frame_[1] + frame_[2]);
    if (sum == frame_[3]) {
      have_ = 0;
      return static_cast<int32_t>(frame_[1]) << 8 | frame_[2];
    }
    // We may have started inside a frame, so go on from the next 0xFF in what is there.
    uint8_t from = 1;
    while (from < 4 && frame_[from] != 0xFF) from++;
    have_ = static_cast<uint8_t>(4 - from);
    for (uint8_t i = 0; i < have_; i++) frame_[i] = frame_[from + i];
    return kUnknown;
  }

 private:
  uint8_t frame_[4] = {};
  uint8_t have_ = 0;
};

// MaxBotix HRXL-MaxSonar sends a line instead: R, four digits (mm), carriage return.
class LineReader {
 public:
  int32_t take(uint8_t byte) {
    if (byte == 'R') {
      digits_ = 0;
      mm_ = 0;
      in_ = true;
    } else if (in_ && byte >= '0' && byte <= '9' && digits_ < 4) {
      mm_ = mm_ * 10 + (byte - '0');
      digits_++;
    } else {
      const bool whole = in_ && byte == '\r' && digits_ == 4;
      in_ = false;
      if (whole) return mm_;
    }
    return kUnknown;
  }

 private:
  int32_t mm_ = 0;
  uint8_t digits_ = 0;
  bool in_ = false;
};

template <typename T>
void sortList(T* list, size_t count) {
  for (size_t i = 1; i < count; i++) {
    const T v = list[i];
    size_t j = i;
    for (; j > 0 && list[j - 1] > v; j--) list[j] = list[j - 1];
    list[j] = v;
  }
}

// The middle one of a look's readings, or unknown if there are too few or they disagree too much.
// Sorts the list in place.
inline int32_t judge(int32_t* readings, size_t count, size_t fewest, int32_t mostSpread) {
  if (count == 0 || count < fewest) return kUnknown;
  sortList(readings, count);
  if (readings[count - 1 - count / 4] - readings[count / 4] > mostSpread) return kUnknown;
  return readings[count / 2];
}

// ---------- Level ----------

// Tenths of a percent, 0 to 1000, or unknown when the settings make no sense. empty is the distance
// down to the lowest water, full the one to the highest, so full is the smaller number.
inline int32_t levelTenths(int32_t mm, int32_t empty, int32_t full) {
  if (empty <= full) return kUnknown;
  const int32_t span = empty - full;
  const int32_t tenths = static_cast<int32_t>((static_cast<int64_t>(empty - mm) * 1000 + span / 2) / span);
  if (mm >= empty || tenths < 0) return 0;
  return tenths > 1000 ? 1000 : tenths;
}

// ---------- How fast the water rises ----------

// Keeps the looks of the last half hour. The speed is the middle one of the slopes between every two
// of them, so a boat, a branch or a single wrong echo does not change it much.
class RiseWatch {
 public:
  static constexpr size_t kMost = 20;
  static constexpr size_t kFewest = 4;
  static constexpr uint32_t kWindowMs = 32UL * 60000;    // seven looks, five minutes apart
  static constexpr uint32_t kShortestMs = 14UL * 60000;  // say nothing before
  static constexpr uint32_t kApartMs = 90000;            // looks closer together count as one

  void add(int32_t mm, uint32_t now) {
    forgetOld(now);
    if (count_ > 1 && now - at_[count_ - 1] < kApartMs) count_--;  // a repeated look replaces the last one
    if (count_ == kMost) drop(1);
    mm_[count_] = mm;
    at_[count_++] = now;
  }

  void clear() { count_ = 0; }

  // Millimetres an hour, positive when the water comes nearer. Unknown with too few looks.
  int32_t mmPerHour(uint32_t now) {
    forgetOld(now);
    if (count_ < kFewest || at_[count_ - 1] - at_[0] < kShortestMs) return kUnknown;
    int32_t slopes[kMost * (kMost - 1) / 2];
    size_t n = 0;
    for (size_t i = 0; i < count_; i++) {
      for (size_t j = i + 1; j < count_; j++) {
        const int64_t ms = at_[j] - at_[i];
        slopes[n++] = static_cast<int32_t>(static_cast<int64_t>(mm_[i] - mm_[j]) * 3600000 / ms);
      }
    }
    sortList(slopes, n);
    return n % 2 ? slopes[n / 2] : static_cast<int32_t>((static_cast<int64_t>(slopes[n / 2 - 1]) + slopes[n / 2]) / 2);
  }

 private:
  void forgetOld(uint32_t now) {
    size_t old = 0;
    while (old < count_ && now - at_[old] > kWindowMs) old++;
    drop(old);
  }
  void drop(size_t first) {
    if (first == 0) return;
    for (size_t i = first; i < count_; i++) {
      mm_[i - first] = mm_[i];
      at_[i - first] = at_[i];
    }
    count_ -= first;
  }
  int32_t mm_[kMost] = {};
  uint32_t at_[kMost] = {};
  size_t count_ = 0;
};

// ---------- Warnings ----------

constexpr uint8_t kLooksInARow = 3;
constexpr int32_t kBackMm = 50;  // the water has to go down this much below the limit to end a warning

// High water: nearer than the limit, or rising faster than the other limit. Three looks in a row have
// to agree before it changes. A look without an echo changes nothing: in a flood the water may stand
// too close to the sensor, and that must not end the warning.
class HighWatch {
 public:
  void update(int32_t mm, int32_t rise, int32_t highMm, int32_t highRise) {
    if (mm == kUnknown) return;
    const int32_t nearMm = high_ ? highMm + kBackMm : highMm;
    const int32_t fast = high_ ? highRise - highRise / 5 : highRise;
    const bool now = mm < nearMm || (rise != kUnknown && rise > fast);
    if (now == high_) {
      against_ = 0;
    } else if (++against_ >= kLooksInARow) {
      high_ = now;
      against_ = 0;
    }
  }
  bool high() const { return high_; }
  bool unsure() const { return against_ > 0; }  // look again soon

 private:
  bool high_ = false;
  uint8_t against_ = 0;
};

// Three looks in a row without a usable distance make a fault. One good look ends it.
class FaultWatch {
 public:
  void update(bool good) {
    if (good) bad_ = 0;
    else if (bad_ < kLooksInARow) bad_++;
  }
  bool fault() const { return bad_ >= kLooksInARow; }

 private:
  uint8_t bad_ = 0;
};

}  // namespace river
