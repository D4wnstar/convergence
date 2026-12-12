#pragma once

#include "convergence/ode/problem.hpp"
#include "convergence/ode/solver.hpp"

namespace conv::ode {

struct ObservedOrderExperimentOptions {
    double timestep{1.0 / 32.0};
    double t_end{1.0};
    // The default initial value problem is exponential decay dx/dt = -x with IV x(0) = 1
    Problem problem{0.0, 1.0, [](double, double x) { return -x; }};
};

double observed_order_experiment(
    Method* method,
    const ObservedOrderExperimentOptions& opt = ObservedOrderExperimentOptions{}
);

} // namespace conv::ode
