#include "qr_view.h"

namespace fdb {

void QrView::open(int64_t now) {
  if (open_) return;
  open_ = true;
  since_ = now;
}

void QrView::close(int64_t now) {
  if (!open_) return;
  open_ = false;
  paused_ += now - since_;
}

bool QrView::update(int64_t now) {
  if (open_ && now - since_ >= QR_HOLD_MS) close(now);
  return open_;
}

int QrView::seconds_left(int64_t now) const {
  if (!open_) return 0;
  const int64_t left = QR_HOLD_MS - (now - since_);
  return left <= 0 ? 0 : static_cast<int>((left + 999) / 1000);
}

int64_t QrView::card_time(int64_t now) const { return (open_ ? since_ : now) - paused_; }

}  // namespace fdb
