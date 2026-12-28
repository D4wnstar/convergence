#include "convergence/ir/table.hpp"
#include "doctest.h"
#include <cstdint>
#include <string>

using namespace conv::ir;

TEST_CASE("table can have a column added to it") {
    auto table = Table{};
    const auto result = table.add_column<double>("one", {1.0, 2.0, 3.0});

    CHECK(result.has_value());
    CHECK_EQ(table.ncols(), 1);
    CHECK_EQ(table.cols().size(), 1);
    CHECK_EQ(table.ncols(), table.cols().size());
    CHECK_EQ(table.nrows(), 3);
    CHECK_EQ(table.rows().size(), 3);
    CHECK_EQ(table.nrows(), table.rows().size());
    CHECK_EQ(std::get<double>(table.col(0).at(0).value), 1.0);
    CHECK_EQ(std::get<double>(table.col(0).at(1).value), 2.0);
    CHECK_EQ(std::get<double>(table.col(0).at(2).value), 3.0);
    CHECK_EQ(table.col(0).label(), "one");
    CHECK_EQ(table.col(0).nrows(), 3);
}

TEST_CASE("table can have columns of different types") {
    auto table = Table{};
    const auto result1 = table.add_column<std::int64_t>("int64", {1, 2, 3});
    const auto result2 = table.add_column<double>("double", {1.0, 2.0, 3.0});
    const auto result3 = table.add_column<std::string>("string", {"one", "two", "three"});

    CHECK(result1.has_value());
    CHECK(result2.has_value());
    CHECK(result3.has_value());
    CHECK_EQ(table.ncols(), 3);
    CHECK_EQ(table.nrows(), 3);
    CHECK_EQ(std::get<std::int64_t>(table.col(0).at(0).value), 1);
    CHECK_EQ(std::get<double>(table.col(1).at(0).value), 1.0);
    CHECK_EQ(std::get<std::string>(table.col(2).at(0).value), "one");
}

TEST_CASE("table cannot have columns of different size") {
    auto table = Table{};
    const auto result1 = table.add_column<double>("one", {1.0, 2.0, 3.0});
    const auto result2 = table.add_column<double>("two", {4.0, 5.0}); // Bad size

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

    CHECK(result1.has_value());
    CHECK(!result2);
    CHECK(!result3);
    CHECK_EQ(table.ncols(), 3);
    CHECK_EQ(table.nrows(), 4);
    CHECK_EQ(std::get<std::int64_t>(table.col(0).at(3).value), 4);
    CHECK_EQ(std::get<double>(table.col(1).at(3).value), 4.0);
    CHECK_EQ(std::get<std::string>(table.col(2).at(3).value), "four");
}
