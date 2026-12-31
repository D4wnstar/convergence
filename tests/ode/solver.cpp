#include "convergence/ode/solver.hpp"
#include "convergence/ode/euler.hpp"
#include "convergence/ode/problem.hpp"
#include "doctest.h"
#include <cstddef>
#include <expected>
#include <limits>
#include <ranges>
#include <vector>

namespace {

using namespace conv::ode;

auto solve_with(double t_start, double x_start, double t_end, double timestep)
    -> std::expected<SimulationResults, SolverError> {
    const Problem problem{t_start, x_start, [](double /*t*/, double /*x*/) { return 1.0; }};
    const SolverOptions options{.timestep = timestep, .t_end = t_end};
    const Solver solver{problem, options, euler};
    return solver.solve();
}

void check_values(const std::vector<double>& actual, const std::vector<double>& expected) {
    REQUIRE(actual.size() == expected.size());
    for (auto [act, exp] : std::views::zip(actual, expected)) {
        CHECK(act == doctest::Approx(exp).epsilon(1e-12));
    }
}

} // namespace

TEST_CASE("solver integrates a constant derivative") {
    const auto result = solve_with(0.0, 0.0, 1.0, 0.25);

    REQUIRE(result.has_value());
    check_values(result->times, {0.0, 0.25, 0.5, 0.75, 1.0});
    check_values(result->points, {0.0, 0.25, 0.5, 0.75, 1.0});
}

TEST_CASE("solver takes a shorter final step when the interval is not a multiple of the timestep") {
    const auto result = solve_with(0.0, 0.0, 1.0, 0.3);

    REQUIRE(result.has_value());
    check_values(result->times, {0.0, 0.3, 0.6, 0.9, 1.0});
    check_values(result->points, {0.0, 0.3, 0.6, 0.9, 1.0});
}

TEST_CASE("solver supports negative timesteps") {
    const auto result = solve_with(1.0, 1.0, 0.0, -0.25);

    REQUIRE(result.has_value());
    check_values(result->times, {1.0, 0.75, 0.5, 0.25, 0.0});
    check_values(result->points, {1.0, 0.75, 0.5, 0.25, 0.0});
}

TEST_CASE("solver returns only the initial point for a zero-length interval") {
    const auto result = solve_with(0.5, 2.0, 0.5, 0.1);

    REQUIRE(result.has_value());
    check_values(result->times, {0.5});
    check_values(result->points, {2.0});
}

TEST_CASE("solver rejects invalid timesteps") {
    const auto zero = solve_with(0.0, 0.0, 1.0, 0.0);
    REQUIRE(!zero);
    CHECK(zero.error().code == SolverError::Code::InvalidTimestep);

    const auto nan = solve_with(0.0, 0.0, 1.0, std::numeric_limits<double>::quiet_NaN());
    REQUIRE(!nan);
    CHECK(nan.error().code == SolverError::Code::InvalidTimestep);

    const auto infinity = solve_with(0.0, 0.0, 1.0, std::numeric_limits<double>::infinity());
    REQUIRE(!infinity);
    CHECK(infinity.error().code == SolverError::Code::InvalidTimestep);
}

TEST_CASE("solver rejects non-finite initial conditions") {
    const auto bad_t_start = solve_with(std::numeric_limits<double>::quiet_NaN(), 0.0, 1.0, 0.1);
    REQUIRE(!bad_t_start);
    CHECK(bad_t_start.error().code == SolverError::Code::InvalidTStart);

    const auto bad_x_start = solve_with(0.0, std::numeric_limits<double>::infinity(), 1.0, 0.1);
    REQUIRE(!bad_x_start);
    CHECK(bad_x_start.error().code == SolverError::Code::InvalidXStart);

    const auto bad_t_end = solve_with(0.0, 0.0, std::numeric_limits<double>::quiet_NaN(), 0.1);
    REQUIRE(!bad_t_end);
    CHECK(bad_t_end.error().code == SolverError::Code::InvalidTEnd);
}

TEST_CASE("solver rejects a final time in the opposite direction of the timestep") {
    const auto forward = solve_with(1.0, 0.0, 0.0, 0.1);
    REQUIRE(!forward);
    CHECK(forward.error().code == SolverError::Code::InvalidTEnd);

    const auto backward = solve_with(0.0, 0.0, 1.0, -0.1);
    REQUIRE(!backward);
    CHECK(backward.error().code == SolverError::Code::InvalidTEnd);
}

TEST_CASE("simulation results convert to a table") {
    const SimulationResults results{
        .times = {0.0, 0.5, 1.0},
        .points = {1.0, 1.5, 2.0},
    };

    const auto table = results.to_table();

    CHECK(table.ncols() == 2);
    CHECK(table.nrows() == 3);
    CHECK(table.col(0).label() == "times");
    CHECK(table.col(1).label() == "points");
    for (std::size_t i = 0; i < results.times.size(); ++i) {
        CHECK(table.col(0).row(i).get<double>() == results.times.at(i));
        CHECK(table.col(1).row(i).get<double>() == results.points.at(i));
    }
}

TEST_CASE("empty simulation results convert to an empty table") {
    const SimulationResults results{};
    const auto table = results.to_table();

    CHECK(table.ncols() == 2);
    CHECK(table.nrows() == 0);
    CHECK(table.col(0).label() == "times");
    CHECK(table.col(1).label() == "points");
}
