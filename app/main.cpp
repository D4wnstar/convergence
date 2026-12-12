#include "convergence/io/persistence.hpp"
#include "convergence/ode/euler.hpp"
#include "convergence/ode/problem.hpp"
#include "convergence/ode/solver.hpp"
#include <iostream>
#include <string>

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

    const std::string path = "test.csv";
    io::save_csv(results.to_table(), path);
    std::cout << "Results saved to " << path << "\n";
}
