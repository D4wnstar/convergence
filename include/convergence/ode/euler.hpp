#pragma once
#include "convergence/ode/problem.hpp"

namespace conv::ode {

// x_{n+1} = x_n + Delta t * f(t_n)
double euler(double t_n, double x_n, double delta_t, const Derivative& f);

} // namespace conv::ode
