#include "convergence/ode/euler.hpp"
#include "doctest.h"

TEST_CASE("euler has a correct implementation") {
    Derivative* f = [](double t, double /*x*/) { return t; };
    CHECK(euler(1.0, 0.0, 1.0, f) == 1.0);
}
