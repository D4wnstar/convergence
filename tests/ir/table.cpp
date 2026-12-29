#include "convergence/ir/table.hpp"
#include "doctest.h"
#include <cstdint>
#include <ranges>
#include <string>

using namespace conv::ir;

TEST_CASE("table can have a column added to it") {
    auto table = Table{};
    const auto result = table.add_column<double>("one", {1.0, 2.0, 3.0});

    // | one |
    // | --- |
    // | 1.0 |
    // | 2.0 |
    // | 3.0 |

    CHECK(result.has_value());
    CHECK_EQ(table.ncols(), 1);
    CHECK_EQ(table.cols().size(), 1);
    CHECK_EQ(table.ncols(), table.cols().size());
    CHECK_EQ(table.nrows(), 3);
    CHECK_EQ(table.rows().size(), 3);
    CHECK_EQ(table.nrows(), table.rows().size());
    CHECK_EQ(table.col(0).row(0).get<double>(), 1.0);
    CHECK_EQ(table.col(0).row(1).get<double>(), 2.0);
    CHECK_EQ(table.col(0).row(2).get<double>(), 3.0);
    CHECK_EQ(table.col(0).label(), "one");
    CHECK_EQ(table.col(0).nrows(), 3);
}

TEST_CASE("table can have columns of different types") {
    auto table = Table{};
    const auto result1 = table.add_column<std::int64_t>("int64", {1, 2, 3});
    const auto result2 = table.add_column<double>("double", {1.0, 2.0, 3.0});
    const auto result3 = table.add_column<std::string>("string", {"one", "two", "three"});

    // | int64 | double | string |
    // | ----- | ------ | ------ |
    // | 1     | 1.0    | one    |
    // | 2     | 2.0    | two    |
    // | 3     | 3.0    | three  |

    CHECK(result1.has_value());
    CHECK(result2.has_value());
    CHECK(result3.has_value());
    CHECK_EQ(table.ncols(), 3);
    CHECK_EQ(table.nrows(), 3);
    CHECK_EQ(table.col(0).row(0).get<std::int64_t>(), 1);
    CHECK_EQ(table.col(1).row(0).get<double>(), 1.0);
    CHECK_EQ(table.col(2).row(0).get<std::string>(), "one");
}

TEST_CASE("table cannot have columns of different size") {
    auto table = Table{};
    const auto result1 = table.add_column<double>("one", {1.0, 2.0, 3.0});
    const auto result2 = table.add_column<double>("two", {4.0, 5.0}); // Bad size

    // Intended result:
    //
    // | one |
    // | --- |
    // | 1   |
    // | 2   |
    // | 3   |

    CHECK(result1.has_value());
    CHECK(!result2);
}

TEST_CASE("table can have a row added to it") {
    auto table = Table{};
    (void)table.add_column<std::int64_t>("int64", {1, 2, 3});               // NOLINT
    (void)table.add_column<double>("double", {1.0, 2.0, 3.0});              // NOLINT
    (void)table.add_column<std::string>("string", {"one", "two", "three"}); // NOLINT

    const auto result1 = table.add_row({4, 4.0, "four"});
    const auto result2 = table.add_row({5, 5.0});        // Bad size
    const auto result3 = table.add_row({5.0, "six", 6}); // Bad types

    // Intended result:
    //
    // | int64 | double | string |
    // | ----- | ------ | ------ |
    // | 1     | 1.0    | one    |
    // | 2     | 2.0    | two    |
    // | 3     | 3.0    | three  |
    // | 4     | 4.0    | four   |

    CHECK(result1.has_value());
    CHECK(!result2);
    CHECK(!result3);
    CHECK_EQ(table.ncols(), 3);
    CHECK_EQ(table.nrows(), 4);
    CHECK_EQ(table.col(0).row(3).get<std::int64_t>(), 4);
    CHECK_EQ(table.col(1).row(3).get<double>(), 4.0);
    CHECK_EQ(table.col(2).row(3).get<std::string>(), "four");
}

TEST_CASE("table can be accessed by rows") {
    auto table = Table{};
    (void)table.add_column<std::int64_t>("things", {1, 2, 3, 4, 5, 6, 7, 8, 9, 10}); // NOLINT

    // | things |
    // | ------ |
    // | 1      |
    // | 2      |
    // | 3      |
    // | 4      |
    // | 5      |
    // | 6      |
    // | 7      |
    // | 8      |
    // | 9      |
    // | 10     |

    // Access from table
    CHECK_EQ(table.row(0).col(0).get<std::int64_t>(), 1);
    CHECK_EQ(table.row(1).col(0).get<std::int64_t>(), 2);
    CHECK_EQ(table.row(2).col(0).get<std::int64_t>(), 3);

    // Access from RowsView is equivalent
    for (const auto [i, row] : std::views::enumerate(table.rows())) {
        CHECK_EQ(row.col(0).get<std::int64_t>(), i + 1);
        CHECK_EQ(row.col(0).get<std::int64_t>(), table.row(i).col(0).get<std::int64_t>());
    }
}
