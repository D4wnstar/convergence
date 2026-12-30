#pragma once

#include <cstdio>
#include <cstdlib>
#include <format>
#include <iostream>
#include <print>
#include <source_location>
#include <string_view>

namespace conv::internal {

[[noreturn]] inline void panic(std::string_view message, std::source_location loc) {
    std::println(
        std::cerr,
        "Irrecoverable error at line {}:{} of function '{}' in file '{}': {}",
        loc.line(),
        loc.column(),
        loc.function_name(),
        loc.file_name(),
        message
    );
    std::fflush(stderr);
    std::abort();
}

} // namespace conv::internal
