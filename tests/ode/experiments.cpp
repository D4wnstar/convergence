#include "convergence/ode/experiments.hpp"
#include "convergence/ode/euler.hpp"
#include "doctest.h"

TEST_CASE("Observed order experiment correctly identifies explicit Euler as first order") {
    using namespace conv::ode;

    CHECK(observed_order_experiment(euler) == doctest::Approx(1.0).epsilon(0.05));
}
