#pragma once
#include <cstdint>

namespace fdb {

constexpr int64_t QR_HOLD_MS = 30000;

// The booking code opens on a tap and closes by itself. The card rotation stands still
// meanwhile, so the same fare is there afterwards.
class QrView {
 public:
  void open(int64_t now_ms);
  void close(int64_t now_ms);
  // Closes the code when its time is up. Returns whether it is open.
  bool update(int64_t now_ms);
  bool is_open() const { return open_; }
  int seconds_left(int64_t now_ms) const;
  int64_t card_time(int64_t now_ms) const;  // now, less all the time spent showing codes

 private:
  bool open_ = false;
  int64_t since_ = 0, paused_ = 0;
};

}  // namespace fdb
