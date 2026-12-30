#pragma once

#include "convergence/internal/errors.hpp"
#include <expected>
#include <source_location>
#include <string>

namespace conv::io {

// Note: using with_* style building in this class is kind of overkill
// given it has exactly one member variable, but it is there as a proof of
// concept for when there will be more options

class CSVOptions {
  private:
    char separator_{','};

  public:
    [[nodiscard]] char separator() const {
        return this->separator_;
    }

    std::expected<CSVOptions, std::string> try_with_separator(char c) {
        if (c == '\n' || c == '\r') { return std::unexpected{"Separator cannot be a newline"}; }
        if (c == '"' || c == '\'') { return std::unexpected{"Separator cannot be a quote"}; }
        CSVOptions copy = *this;
        copy.separator_ = c;
        return copy;
    }

    CSVOptions with_separator(char c) {
        const auto result = this->try_with_separator(c);
        if (!result) { conv::internal::panic(result.error(), std::source_location::current()); }
        return result.value();
    }
};

} // namespace conv::io
