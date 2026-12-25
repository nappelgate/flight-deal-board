#pragma once
#include <cstddef>

namespace fdb {

// White squares kept around a code so phones can find its edges. The standard asks for 4;
// 2 is enough on this screen, where the code is large and evenly lit.
constexpr int QR_BORDER = 2;

struct QrFit {
  int code = 0;  // code width in px, 0 if the text is too long
  int box = 0;   // width of the white box around it
};

// The largest whole-pixel code for `len` bytes (error correction M) whose box fits in max_box.
QrFit qr_fit(size_t len, int max_box);

}  // namespace fdb
