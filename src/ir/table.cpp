#include "convergence/ir/table.hpp"
#include <cstdint>
#include <stdexcept>
#include <string>
#include <variant>

namespace conv::ir {

[[nodiscard]] std::string Cell::to_string() const {
    // Int64
    if (const auto* num = std::get_if<std::int64_t>(&this->value)) {
        return std::to_string(*num);
    }

    // Double
    if (const auto* num = std::get_if<double>(&this->value)) {
        // TODO: Preserve full precision
        return std::to_string(*num);
    }

    // String
    if (const auto* str = std::get_if<std::string>(&this->value)) {
        return *str;
    }

    throw std::invalid_argument("Cell value is not of a valid type");
}

} // namespace conv::ir
