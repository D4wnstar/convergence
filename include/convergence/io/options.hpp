#pragma once

#include <expected>
#include <stdexcept>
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
        if (this->separator_ == '\n' || this->separator_ == '\r') {
            return std::unexpected{"Separator cannot be a newline"};
        }
        if (this->separator_ == '"' || this->separator_ == '\'') {
            return std::unexpected{"Separator cannot be a quote"};
        }
        CSVOptions copy = *this;
        copy.separator_ = c;
        return copy;
    }

    CSVOptions with_separator(char c) {
        const auto result = this->try_with_separator(c);
        if (!result) { throw std::invalid_argument{result.error()}; }
        return result.value();
    }
};

} // namespace conv::io
