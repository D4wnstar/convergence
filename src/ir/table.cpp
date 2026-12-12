#include "convergence/ir/table.hpp"
#include <stdexcept>

namespace conv::ir {

[[nodiscard]] std::string Cell::to_string() const {
    if (auto* num = std::get_if<std::int64_t>(&this->value)) {
        // Int64
        return std::to_string(*num);
    } else if (auto* num = std::get_if<double>(&this->value)) {
        // Double
        // TODO: Preserve full precision
        return std::to_string(*num);
    } else if (auto* str = std::get_if<std::string>(&this->value)) {
        // String
        return *str;
    }

    throw std::invalid_argument("Cell value is not of a valid type");
}

} // namespace conv::ir
