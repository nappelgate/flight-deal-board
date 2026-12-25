#include "tap_wake.h"

namespace fdb {

bool TapWake::touch(bool down, bool lit, int64_t now) {
  if (!down) {
    waking_ = false;
    return false;
  }
  if (!lit) waking_ = true;  // stays set until the finger lifts
  touched_ = true;
  last_ = now;
  return !waking_;
}

}  // namespace fdb
