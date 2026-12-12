#include "convergence/ode/euler.hpp"
#include "convergence/ode/problem.hpp"
#include "doctest.h"

TEST_CASE("euler has a correct implementation") {
    using namespace conv;
    ode::Derivative* f = [](double t, double /*x*/) { return t; };
    CHECK(ode::euler(1.0, 0.0, 1.0, f) == 1.0);
}
