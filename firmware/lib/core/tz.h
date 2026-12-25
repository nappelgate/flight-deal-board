#pragma once
#include <string>

namespace fdb {

// IANA zone name -> POSIX TZ string for the zones the board supports. Unknown names give "UTC0".
std::string posix_tz(const std::string& iana);

}  // namespace fdb
