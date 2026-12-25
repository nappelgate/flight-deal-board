#include "qr_fit.h"

namespace fdb {

QrFit qr_fit(size_t len, int max_box) {
  // Bytes that fit in QR versions 1, 2, 3... at level M
  static const size_t CAPACITY[] = {14, 26, 42, 62, 84, 106, 122, 152, 180, 213,
                                    251, 287, 331, 362, 412, 450, 504, 560, 624, 666};
  int modules = 17;
  for (size_t cap : CAPACITY) {
    modules += 4;
    if (len > cap) continue;
    const int scale = max_box / (modules + 2 * QR_BORDER);
    if (scale < 1) return {};
    return {modules * scale, (modules + 2 * QR_BORDER) * scale};
  }
  return {};
}

}  // namespace fdb
