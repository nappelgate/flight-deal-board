#pragma once
#include <cstdint>

namespace fdb {

constexpr int64_t WAKE_MS = 60000;

// During quiet hours a tap lights the screen for a minute, and each further tap restarts that
// minute. The tap that wakes the screen does nothing else.
class TapWake {
 public:
  // Call with every touch reading. Returns whether the screen's buttons should feel it.
  bool touch(bool down, bool lit, int64_t now_ms);
  bool awake(int64_t now_ms) const { return touched_ && now_ms - last_ < WAKE_MS; }

 private:
  bool touched_ = false, waking_ = false;
  int64_t last_ = 0;
};

}  // namespace fdb
