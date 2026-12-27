#include "CLI/CLI.hpp"
#include "args/setup.hpp"
#include "commands/commands.hpp"
#include "convergence/io/persistence.hpp"
#include "convergence/ode/euler.hpp"
#include "convergence/ode/experiments.hpp"
#include "convergence/ode/problem.hpp"
#include "convergence/ode/solver.hpp"
#include "parser.hpp"
#include <iostream>
#include <string>
#include <utility>

namespace conv::cli::commands {

namespace {

ode::Method* string_to_method(const std::string& name) {
    if (name == "euler") { return ode::euler; }
    throw CLI::ParseError{"No method called '" + name + "'", 1};
}

} // namespace

void ode_solve(const ODESolveArgs& args) {
    using namespace conv;

    ode::Method* method = string_to_method(args.method_name);
    double t_start = 0.0;
    double x_start = 0.0;
    if (!args.from.empty()) {
        t_start = args.from.at(0);
        x_start = args.from.at(1);
    } else {
        t_start = args.t_start;
        x_start = args.x_start;
    }

    const auto ctx = expr::Context::standard(args.variables);

    auto result = expr::parse(args.expr, ctx);
    if (!result) {
        const std::string msg = "Failed to parse expression '" + args.expr +
                                "'. Reason: " + result.error().what() + "\n";
        throw CLI::ParseError{msg, 1};
    }
    const auto ast = std::move(*result);

    const ode::Problem problem{t_start, x_start, ast.as_function<2>()};
    const ode::SolverOptions options{args.delta_t, args.t_end};
    const ode::Solver solver{problem, options, method};

    const auto results = solver.solve();

    if (args.out_path == "-") {
        // Print to stdout
        io::write_csv(results.to_table(), std::cout);
    } else {
        // Save to disk
        io::save_csv(results.to_table(), args.out_path);
        std::cout << "Results saved to " << args.out_path << "\n";
    }
}

void ode_observed_order(const ODEObservedOrderArgs& args) {
    conv::ode::Method* method = string_to_method(args.method_name);
    const double euler_order = conv::ode::observed_order_experiment(method);
    std::cout << "Observed order: " << euler_order << "\n";
}

} // namespace conv::cli::commands
