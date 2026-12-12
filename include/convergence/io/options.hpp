#pragma once

#include <string>

namespace conv::io {

struct CSVOptions {
    std::string separator;

    CSVOptions() : separator{","} {}
};

} // namespace conv::io
