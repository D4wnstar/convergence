#pragma once

#include "CLI/CLI.hpp"
#include <filesystem>
#include <string>
#include <vector>

namespace conv::cli {

struct ODESolveArgs {
    std::string expr;
    std::vector<std::string> variables{"t", "x"};
    double t_start = 0.0;
    double x_start = 0.0;
    double t_end = 1.0;
    double timestep = 0.1;
    std::vector<double> from;
    std::string method_name{"euler"};
    std::string format;
    std::filesystem::path out_path;
};

struct ODEObservedOrderArgs {
    std::string method_name{"euler"};
};

struct ODEArgs {
    ODESolveArgs solve;
    ODEObservedOrderArgs observed_order;
};

struct CLIArgs {
    ODEArgs ode;
};

void add_ode_subcommand(CLI::App& app, CLIArgs& cli_args);

void add_ode_solve_subcommand(CLI::App* ode, CLIArgs& cli_args);
void add_ode_observed_order_subcommand(CLI::App* ode, CLIArgs& cli_args);

inline void setup_cli(CLI::App& app, CLIArgs& args) {
    app.require_subcommand(1);
    add_ode_subcommand(app, args);
}

} // namespace conv::cli
