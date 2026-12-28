#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace conv::ir {

struct SizeError {
    std::string message;
};

struct TypeError {
    std::string message;
};

using ColumnStorage =
    std::variant<std::vector<std::int64_t>, std::vector<double>, std::vector<std::string>>;

using CellValue = std::variant<std::int64_t, double, std::string>;

namespace internal {

// Helper functions to turn a type into a string
// Inteded for error messages

constexpr std::string_view type_name(std::int64_t /*unused*/) {
    return "int64";
}

constexpr std::string_view type_name(double /*unused*/) {
    return "double";
}

constexpr std::string_view type_name(const std::string& /*unused*/) {
    return "string";
}

} // namespace internal

struct Cell {
    CellValue value;

    [[nodiscard]] std::string to_string() const;
};

class Column {
  private:
    std::string label_;
    ColumnStorage cells_;

  public:
    template <typename T>
    Column(std::string label, std::vector<T> values)
        : label_{std::move(label)}, cells_{std::move(values)} {}

    [[nodiscard]] std::string label() const {
        return this->label_;
    }

    [[nodiscard]] std::size_t nrows() const {
        return std::visit(
            [](const auto& vector) -> std::size_t { return vector.size(); },
            this->cells_
        );
    }

    [[nodiscard]] const ColumnStorage& cells() const {
        return this->cells_;
    }

    [[nodiscard]] Cell at(std::size_t index) const {
        return std::visit(
            [index](const auto& vector) { return Cell{vector.at(index)}; },
            this->cells_
        );
    }

    std::expected<void, TypeError> push_back(CellValue value);
};

class Table {
  private:
    std::vector<Column> columns_;

  public:
    [[nodiscard]] std::size_t ncols() const {
        return this->columns_.size();
    }

    [[nodiscard]] std::size_t nrows() const {
        // All columns must have the same length, so we use the first column's length
        return this->ncols() == 0 ? 0 : this->col(0).nrows();
    }

    template <typename T>
    std::expected<void, SizeError> add_column(std::string label, std::vector<T> data) {
        // Validate size
        if (this->ncols() > 0 && data.size() != this->nrows()) {
            const auto message = std::format(
                "Mismatched column size, table has {}, but got {}",
                this->nrows(),
                data.size()
            );
            return std::unexpected{SizeError{message}};
        }

        this->columns_.emplace_back(std::move(label), std::move(data));
        return {};
    }

    std::expected<void, std::variant<SizeError, TypeError>> add_row(std::vector<CellValue> data);

    [[nodiscard]] const Column& col(std::size_t index) const {
        return this->columns_.at(index);
    }

    [[nodiscard]] const std::vector<Column>& cols() const {
        return this->columns_;
    }

    [[nodiscard]] std::vector<Cell> row(std::size_t index) const {
        std::vector<Cell> row{};
        row.reserve(this->columns_.size());
        for (const auto& col : this->columns_) {
            row.push_back(col.at(index));
        }
        return row;
    }

    [[nodiscard]] std::vector<std::vector<Cell>> rows() const {
        std::vector<std::vector<Cell>> rows{};
        rows.reserve(this->nrows());
        for (std::size_t i = 0; i < this->nrows(); i++) {
            rows.push_back(this->row(i));
        }
        return rows;
    }
};

} // namespace conv::ir
