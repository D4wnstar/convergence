#include "convergence/ir/table.hpp"
#include <cstdint>
#include <expected>
#include <format>
#include <ranges>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>

namespace conv::ir {

[[nodiscard]] std::string CellView::to_string() const {
    return std::visit(
        [](const auto& ref) {
            const auto& value = ref.get();
            using T = std::remove_cvref_t<decltype(value)>;

            if constexpr (std::is_same_v<T, std::int64_t>) {
                return std::to_string(value);
            } else if constexpr (std::is_same_v<T, double>) {
                return std::format("{}", value);
            } else if constexpr (std::is_same_v<T, std::string>) {
                return value;
            }
        },
        this->value
    );
}

std::expected<void, TypeError> Column::push_back(Cell value) {
    return std::visit(
        [this](auto& cells, const auto& value) -> std::expected<void, TypeError> {
            using Vec = std::remove_cvref_t<decltype(cells)>;
            using Inner = Vec::value_type;
            using New = std::remove_cvref_t<decltype(value)>;

            if constexpr (std::is_same_v<Inner, New>) {
                cells.push_back(value);
                return {};
            } else {
                const auto msg = std::format(
                    "Failed to add new value {} to column {}, expected '{}', got '{}'",
                    value,
                    this->label(),
                    internal::type_name(std::type_identity_t<Inner>{}),
                    internal::type_name(std::type_identity_t<New>{})
                );
                return std::unexpected{TypeError{msg}};
            }
        },
        this->cells_,
        value
    );
}

std::expected<void, std::variant<SizeError, TypeError>> Table::try_add_row(std::vector<Cell> data) {
    // Validate size
    if (data.size() != this->ncols()) {
        const auto message = std::format(
            "Mismatched row size, table has {}, but got {}",
            this->ncols(),
            data.size()
        );
        return std::unexpected{SizeError{message}};
    }

    // Check that all types match their corresponding column
    for (auto [col, value] : std::views::zip(this->columns_, data)) {
        const auto same_type = std::visit(
            [&col](const auto& cells, const auto& value) -> std::expected<void, TypeError> {
                using Vec = std::remove_cvref_t<decltype(cells)>;
                using Inner = Vec::value_type;
                using New = std::remove_cvref_t<decltype(value)>;

                if constexpr (std::is_same_v<Inner, New>) { return {}; }

                const auto msg = std::format(
                    "Failed to add new value {} to column {}, expected '{}', got '{}'",
                    value,
                    col.label(),
                    internal::type_name(std::type_identity_t<Inner>{}),
                    internal::type_name(std::type_identity_t<New>{})
                );
                return std::unexpected{TypeError{msg}};
            },
            col.cells(),
            value
        );

        if (!same_type) { return same_type; }
    }

    // Insert the values
    for (auto [col, value] : std::views::zip(this->columns_, data)) {
        const auto result = col.push_back(value);
        if (!result) { return result; }
    }

    return {};
}

} // namespace conv::ir
