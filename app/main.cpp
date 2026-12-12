#include "convergence/io/persistence.hpp"
#include "convergence/ode/euler.hpp"
#include "convergence/ode/problem.hpp"
#include "convergence/ode/solver.hpp"
#include <iostream>

int main() {
    const auto dahlquist = [](double, double x) { return -2.0 * x; };
    const double x_0 = 4.0;
    const double t_0 = 0.0;
    const double t_end = 5.0;
    const double delta_t = 0.1;

    using namespace conv;

    const ode::Problem problem{t_0, x_0, dahlquist};
    const ode::SolverOptions options{delta_t, t_end};
    const ode::Solver solver{problem, options, ode::euler};

    const auto results = solver.solve();

    io::save_csv(results.to_table(), "test.csv");

    std::cout << "x values:\n";
    for (double x : results.points) {
        std::cout << x << ", ";
    }
    std::cout << "\n";
}
