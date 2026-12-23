#include "convergence/ode/euler.hpp"
#include "convergence/ode/problem.hpp"

namespace conv::ode {

double euler(double t_n, double x_n, double delta_t, const Derivative& f) {
    return x_n + delta_t * f(t_n, x_n);
}

} // namespace conv::ode
