#include "CLI/CLI.hpp"
#include "args/setup.hpp"
#include "convergence/io/persistence.hpp"
#include "convergence/ode/euler.hpp"
#include "convergence/ode/experiments.hpp"
#include "convergence/ode/problem.hpp"
#include "convergence/ode/solver.hpp"
#include "parser.hpp"
#include <iostream>
#include <string>
#include <utility>

int main(int argc, char** argv) {
    auto app = CLI::App{"A command line interface for the Convergence library."};
    argv = app.ensure_utf8(argv);

    auto args = conv::cli::CLIArgs{};
    conv::cli::setup_cli(app, args);

    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& e) { return app.exit(e); }

    // ---------- //

    conv::ode::Method* method = nullptr;
    if (args.ode.solve.method_name == "euler") {
        method = conv::ode::euler;
    } else {
        return app.exit(
            CLI::ParseError{"No method called '" + args.ode.solve.method_name + "'", 1}
        );
    }

    double t_start = 0.0;
    double x_start = 0.0;
    if (!args.ode.solve.from.empty()) {
        t_start = args.ode.solve.from.at(0);
        x_start = args.ode.solve.from.at(1);
    } else {
        t_start = args.ode.solve.t_start;
        x_start = args.ode.solve.x_start;
    }

    // ---------- //

    using namespace conv;
    const auto ctx = expr::Context::standard(std::move(args.ode.solve.variables));

    auto result = expr::parse(args.ode.solve.expr, ctx);
    if (!result) {
        std::cout << "Failed to parse expression '" << args.ode.solve.expr
                  << "'. Error: " << result.error().what() << "\n";
        return 1;
    }
    const auto ast = std::move(*result);

    const ode::Problem problem{t_start, x_start, ast.as_function<2>()};
    const ode::SolverOptions options{args.ode.solve.delta_t, args.ode.solve.t_end};
    const ode::Solver solver{problem, options, method};

    const auto results = solver.solve();

    io::save_csv(results.to_table(), args.ode.solve.out_path);
    std::cout << "Results saved to " << args.ode.solve.out_path << "\n";

    // ---------- //

    const double euler_order = ode::observed_order_experiment(ode::euler);
    std::cout << "Explicit Euler observer order: " << euler_order << "\n";
}
