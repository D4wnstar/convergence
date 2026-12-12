#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace conv::ir {

using ColumnStorage =
    std::variant<std::vector<std::int64_t>, std::vector<double>, std::vector<std::string>>;

struct Cell {
    std::variant<std::int64_t, double, std::string> value;

    [[nodiscard]] std::string to_string() const;
};

class Column {
  private:
    std::string label;
    ColumnStorage cells;

  public:
    template <typename T>
    Column(std::string label, std::vector<T> values)
        : label{std::move(label)}, cells{std::move(values)} {}

    [[nodiscard]] inline std::string get_label() const {
        return this->label;
    }

    [[nodiscard]] inline std::size_t nrows() const {
        return std::visit(
            [](const auto& vector) -> std::size_t { return vector.size(); },
            this->cells
        );
    }

    [[nodiscard]] inline Cell at(std::size_t index) const {
        return std::visit(
            [index](const auto& vector) { return Cell{vector.at(index)}; },
            this->cells
        );
    }
};

class Table {
  private:
    std::vector<Column> columns;

  public:
    Table() : columns{std::vector<Column>{}} {}

    [[nodiscard]] inline std::size_t ncols() const {
        return this->columns.size();
    }

    [[nodiscard]] inline std::size_t nrows() const {
        // All columns must have the same length, so we use the first column's length
        return this->ncols() == 0 ? 0 : this->col(0).nrows();
    }

    template <typename T>
    inline void add_column(const std::string& label, const std::vector<T>& data) {
        this->columns.emplace_back(label, data);
    }

    [[nodiscard]] inline const Column& col(std::size_t index) const {
        return this->columns.at(index);
    }

    [[nodiscard]] inline const std::vector<Column>& cols() const {
        return this->columns;
    }

    [[nodiscard]] inline const std::vector<Cell> row(std::size_t index) const {
        std::vector<Cell> row{};
        for (auto& col : this->columns) {
            row.push_back(col.at(index));
        }
        return row;
    }

    [[nodiscard]] inline const std::vector<std::vector<Cell>> rows() const {
        std::vector<std::vector<Cell>> rows{};
        for (std::size_t i = 0; i < this->nrows(); i++) {
            rows.push_back(this->row(i));
        }
        return rows;
    }
};

} // namespace conv::ir
