#include "convergence/io/persistence.hpp"
#include "convergence/ode/euler.hpp"
#include "convergence/ode/experiments.hpp"
#include "convergence/ode/problem.hpp"
#include "convergence/ode/solver.hpp"
#include "parser.hpp"
#include <cmath>
#include <iostream>
#include <numbers>
#include <span>
#include <string>
#include <utility>

int main() {
    using namespace conv;

    const std::string expr = "-2 * x";
    auto const_reg = expr::ConstantRegistry{};
    auto fn_reg = expr::FunctionRegistry{};
    const_reg.add("pi", std::numbers::pi);                                          // NOLINT
    fn_reg.add("sin", 1, [](std::span<const double> x) { return std::sin(x[0]); }); // NOLINT
    const auto ctx = expr::Context{expr::VariableRegistry{{"t", "x"}}, const_reg, fn_reg};

    auto result = expr::parse(expr, ctx);
    if (!result) { std::cout << "Failed to parse. Error: " << result.error().what() << "\n"; }
    const auto ast = std::move(*result);
    std::cout << "Using " << ast.variable_count() << " variables\n";

    const double x = 1.0;
    std::cout << "Evaluting with x = " << x << " gives: " << ast.eval(0.0, x) << "\n";

    const auto dahlquist = ast.as_function<2>();
    const double x_0 = 4.0;
    const double t_0 = 0.0;
    const double t_end = 5.0;
    const double delta_t = 0.1;

    const ode::Problem problem{t_0, x_0, dahlquist};
    const ode::SolverOptions options{delta_t, t_end};
    const ode::Solver solver{problem, options, ode::euler};

    const auto results = solver.solve();

    const std::string path = "test.csv";
    io::save_csv(results.to_table(), path);
    std::cout << "Results saved to " << path << "\n";

    const double euler_order = ode::observed_order_experiment(ode::euler);
    std::cout << "Explicit Euler observer order: " << euler_order << "\n";
}
