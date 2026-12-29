#pragma once

#include <chrono>
#include <format>
#include <random>
#include <string>

namespace conv::io::utils {

inline std::string unique_string() {
    auto seed = std::seed_seq{
        std::random_device{}(),
        static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()),
    };
    const auto random = std::mt19937_64{seed}();
    return std::format("{:016x}", random);
}

} // namespace conv::io::utils
