#pragma once

#include "convergence/ode/problem.hpp"
#include "convergence/ode/solver.hpp"
#include <cmath>
#include <functional>

namespace conv::ode {

using Solution = std::function<double(double)>;

struct ObservedOrderExperimentOptions {
    double timestep{1.0 / 32.0};
    double t_end{1.0};
    // The default initial value problem is exponential decay: dx/dt = -x with IV x(0) = 1
    Problem problem{0.0, 1.0, [](double /*t*/, double x) { return -x; }};
    // The default solution is that of the exponential decay: x = e^(-t)
    Solution solution{[](double t) { return std::exp(-t); }};
};

double observed_order_experiment(
    Method* method,
    const ObservedOrderExperimentOptions& opt = ObservedOrderExperimentOptions{}
);

} // namespace conv::ode
