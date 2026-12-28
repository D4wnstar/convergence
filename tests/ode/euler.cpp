#include "convergence/ode/euler.hpp"
#include "convergence/ode/problem.hpp"
#include "convergence/ode/solver.hpp"
#include "doctest.h"
#include <cmath>
#include <cstdlib>

namespace {

/**
 * Returns the final point error from solving dx/dt = -x with explicit Euler at the given timestep.
 * Initial value is x(0) = 1 and simulation goes until T = 1.0.
 */
double exponential_decay_error(double timestep) {
    using namespace conv::ode;

    const Derivative dx = [](double /*t*/, double x) { return -x; };
    const Problem problem{0.0, 1.0, dx};
    const SolverOptions opt{.timestep = timestep, .t_end = 1.0};
    const Solver solver{problem, opt, euler};

    const auto results = solver.solve();

    return std::abs(results->points.back() - std::exp(-1.0));
}

} // namespace

TEST_CASE("Euler has a correct implementation") {
    using namespace conv;
    const ode::Derivative f = [](double t, double /*x*/) { return t; };
    CHECK(ode::euler(1.0, 0.0, 1.0, f) == 1.0);
}

TEST_CASE("Euler is first-order accurate for exponential decay") {
    // For dx/dt = -x with x(0) = 1, the solution is x(t) = e^(-t)
    // Applying explicit Euler results in x_(n+1) = (1-dt)x_n, or
    // x_(n) = (1-dt)^n
    // where dt is the timestep.
    // After N timesteps, at time T = N * dt, the difference between
    // the final estimated point and the exact function is
    // E(dt) = |(1-dt)^N - e^(-T)| = T * e^(-T) / 2 * dt + O(dt^2)
    // The local error is O(dt^2) and the global error is O(dt).
    // Therefore, halving the timestep (as done above) should approximately
    // halve the global error.
    // If we set T = 1, then the global error is
    // E(dt) ~= e^(-1) / 2 * dt ~= 0.184 * dt
    // (neglecting the O(dt^2) term).

    constexpr double coarse_timestep = 1.0 / 32.0;
    constexpr double fine_timestep = coarse_timestep / 2.0;

    const double coarse_error = exponential_decay_error(coarse_timestep);
    const double fine_error = exponential_decay_error(fine_timestep);

    // Decreasing the timestep reduces the error
    CHECK(fine_error < coarse_error);

    // E(dt) approaches 0.184 * dt from above when T = 1
    CHECK(fine_error < 0.20 * fine_timestep);

    // The order should approximately be 1
    const double observer_order = std::log2(coarse_error / fine_error);
    CHECK(observer_order == doctest::Approx(1.0).epsilon(0.05));
}
