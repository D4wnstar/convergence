#include "CLI/CLI.hpp"
#include "args/setup.hpp"
#include "commands/commands.hpp"
#include "commands/errors.hpp"
#include "convergence/io/persistence.hpp"
#include "convergence/ode/euler.hpp"
#include "convergence/ode/experiments.hpp"
#include "convergence/ode/problem.hpp"
#include "convergence/ode/solver.hpp"
#include "parser.hpp"
#include <format>
#include <iostream>
#include <string>
#include <utility>

namespace conv::cli::commands {

namespace {

ode::Method* string_to_method(const std::string& name) {
    if (name == "euler") { return ode::euler; }
    throw conv::cli::CommandError{"No method called '" + name + "'"};
}

} // namespace

void ode_solve(const ODESolveArgs& args) {
    using namespace conv;

    const auto ctx = expr::Context::standard(args.variables);
    if (!ctx) {
        throw CLI::ParseError{std::format("Invalid variables. Reason: {}", ctx.error().message), 1};
    }

    auto ast = expr::parse(args.expr, *ctx);
    if (!ast) {
        const auto msg = std::format(
            "Failed to parse expression '{}'. Reason: {}",
            args.expr,
            ast.error().message
        );
        throw CLI::ParseError{msg, 1};
    }
    const auto f = std::move(*ast).into_function<2>();

    const auto method = string_to_method(args.method_name);
    const double t_start = args.from.empty() ? args.t_start : args.from.at(0);
    const double x_start = args.from.empty() ? args.x_start : args.from.at(1);

    const ode::Problem problem{t_start, x_start, f};
    const ode::SolverOptions options{.timestep = args.timestep, .t_end = args.t_end};
    const ode::Solver solver{problem, options, method};

    const auto results = solver.solve();
    if (!results) { throw cli::CommandError{"Solver failed. Reason: " + results.error().message}; }

    if (args.out_path == "-") {
        // Print to stdout
        const auto result = io::write_csv(results->to_table(), std::cout);
        if (!result) {
            throw cli::CommandError{"Writing results failed. Reason: " + result.error().message};
        }
    } else {
        // Save to disk
        const auto result = io::save_csv(results->to_table(), args.out_path);
        if (!result) {
            throw cli::CommandError{std::format(
                "Saving results to {} failed. Reason: {} (Error {}: {})",
                result.error().filepath.string(),
                result.error().message,
                result.error().code.value(),
                result.error().code.message()
            )};
        }
        std::cout << "Results saved to " << args.out_path << "\n";
    }
}

void ode_observed_order(const ODEObservedOrderArgs& args) {
    const auto method = string_to_method(args.method_name);
    const auto order = conv::ode::observed_order_experiment(method);
    if (!order) { throw cli::CommandError{"Solver failed. Reason: " + order.error().message}; }
    std::cout << "Observed order: " << *order << "\n";
}

} // namespace conv::cli::commands
