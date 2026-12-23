#pragma once

#include <string>

namespace conv::expr::utils {

inline std::string trim(const std::string& s) {
    const auto first = s.find_first_not_of(" \t\n\r\f\v");
    if (first == std::string::npos) { return ""; }
    const auto last = s.find_last_not_of(" \t\n\r\f\v");
    return s.substr(first, last - first + 1);
}

} // namespace conv::expr::utils