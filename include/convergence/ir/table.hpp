#pragma once

#include "convergence/internal/errors.hpp"
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <functional>
#include <ranges>
#include <source_location>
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

using Cell = std::variant<std::int64_t, double, std::string>;

using CellRef = std::variant<
    std::reference_wrapper<const std::int64_t>,
    std::reference_wrapper<const double>,
    std::reference_wrapper<const std::string>>;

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

struct CellView {
    CellRef value;

    [[nodiscard]] std::string to_string() const;

    template <typename T>
    [[nodiscard]] const T& get() const {
        return std::get<std::reference_wrapper<const T>>(this->value).get();
    }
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
            [](const auto& cells) -> std::size_t { return cells.size(); },
            this->cells_
        );
    }

    [[nodiscard]] const ColumnStorage& cells() const {
        return this->cells_;
    }

    [[nodiscard]] CellView row(std::size_t index) const {
        return std::visit(
            [index](const auto& cells) { return CellView{std::cref(cells.at(index))}; },
            this->cells_
        );
    }

    std::expected<void, TypeError> push_back(Cell value);
};

class RowView;
class RowsView;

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
    std::expected<void, SizeError> try_add_column(std::string label, std::vector<T> data) {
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

    template <typename T>
    void add_column(std::string label, std::vector<T> data) {
        const auto result = this->try_add_column(std::move(label), std::move(data));
        if (!result) {
            conv::internal::panic(result.error().message, std::source_location::current());
        }
    }

    std::expected<void, std::variant<SizeError, TypeError>> try_add_row(std::vector<Cell> data);

    void add_row(std::vector<Cell> data) {
        const auto result = this->try_add_row(std::move(data));
        if (!result) {
            const auto msg = std::visit([](const auto& e) { return e.message; }, result.error());
            conv::internal::panic(msg, std::source_location::current());
        }
    }

    [[nodiscard]] const Column& col(std::size_t index) const {
        return this->columns_.at(index);
    }

    [[nodiscard]] const std::vector<Column>& cols() const {
        return this->columns_;
    }

    [[nodiscard]] RowView row(std::size_t index) const;

    [[nodiscard]] RowsView rows() const;
};

class RowView {
  private:
    // Small functor to access cells in std::ranges functions
    struct Accessor {
        const Table* table;
        std::size_t row;

        [[nodiscard]] CellView operator()(std::size_t col) const {
            return this->table->col(col).row(this->row);
        }
    };

    // Store a view on construction so that we can use it as an iterator later
    using View =
        std::ranges::transform_view<std::ranges::iota_view<std::size_t, std::size_t>, Accessor>;

    const Table* table_;
    std::size_t row_;
    View view_;

  public:
    RowView(const Table& table, std::size_t row)
        : table_{&table}, row_{row},
          view_{
              std::views::iota(std::size_t{0}, table.ncols()) |
                  std::views::transform(Accessor{.table = &table, .row = row}),
          } {}

    [[nodiscard]] std::size_t size() const {
        return this->table_->ncols();
    }

    [[nodiscard]] CellView col(std::size_t index) const {
        return this->table_->col(index).row(this->row_);
    }

    [[nodiscard]] auto begin() const {
        return this->view_.begin();
    }

    [[nodiscard]] auto end() const {
        return this->view_.end();
    }
};

class RowsView {
  private:
    // Small functor to access cells in std::ranges functions
    struct Accessor {
        const Table* table;

        [[nodiscard]] RowView operator()(std::size_t row) const {
            return this->table->row(row);
        }
    };

    // Store a view on construction so that we can use it as an iterator later
    using View =
        std::ranges::transform_view<std::ranges::iota_view<std::size_t, std::size_t>, Accessor>;

    const Table* table_;
    View view_;

  public:
    explicit RowsView(const Table& table)
        : table_{&table}, view_{
                              std::views::iota(std::size_t{0}, table.nrows()) |
                                  std::views::transform(Accessor{&table}),
                          } {}

    [[nodiscard]] std::size_t size() const {
        return this->table_->nrows();
    }

    [[nodiscard]] RowView at(std::size_t index) const {
        return this->table_->row(index);
    }

    [[nodiscard]] auto begin() const {
        return this->view_.begin();
    }

    [[nodiscard]] auto end() const {
        return this->view_.end();
    }
};

inline RowView Table::row(std::size_t index) const {
    return RowView{*this, index};
}

inline RowsView Table::rows() const {
    return RowsView{*this};
}

} // namespace conv::ir
