#include "CLI/CLI.hpp"
#include "args/setup.hpp"
#include "convergence/ode/euler.hpp"
#include "convergence/ode/experiments.hpp"
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    auto app = CLI::App{"A command line interface for the Convergence library."};
    argv = app.ensure_utf8(argv);

    auto args = conv::cli::CLIArgs{};
    conv::cli::setup_cli(app, args);

    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& e) { return app.exit(e); }

    // ---------- //

    const double euler_order = conv::ode::observed_order_experiment(conv::ode::euler);
    std::cout << "Explicit Euler observer order: " << euler_order << "\n";
}
