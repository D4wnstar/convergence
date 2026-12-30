#include "CLI/CLI.hpp"
#include "args/setup.hpp"
#include "commands/commands.hpp"
#include <string>

namespace conv::cli {

void add_ode_subcommand(CLI::App& app, CLIArgs& cli_args) {
    auto* ode = app.add_subcommand("ode", "The ODE solver toolset");
    ode->require_subcommand(1);
    add_ode_solve_subcommand(ode, cli_args);
    add_ode_observed_order_subcommand(ode, cli_args);
}

void add_ode_solve_subcommand(CLI::App* ode, CLIArgs& cli_args) {
    auto* args = &cli_args.ode.solve;
    auto* solve = ode->add_subcommand("solve", "Solve an ODE numerically");

    solve->add_option("equation,-e,--equation", args->expr)->required();
    solve->add_option("-v,--variables", args->variables, "The list of variable names")->expected(2);
    auto* t_start_opt = solve->add_option("--t_start", args->t_start, "The initial time");
    auto* x_start_opt = solve->add_option("--x_start", args->x_start, "The initial position");
    solve->add_option("--t_end,--to", args->t_end, "The final time");
    solve->add_option("--from", args->from, "Shorthand for both --t_start and --x_start")
        ->excludes(t_start_opt, x_start_opt)
        ->expected(2);
    solve->add_option("--delta_t,--timestep", args->delta_t, "The timestep");
    solve->add_option("-m,--method,--with", args->method_name, "The timestepping method");
    solve
        ->add_option(
            "-o,--output",
            args->out_path,
            "The path to output the results to. The extension is used to auto-detect the file "
            "format. Use '-' for stdout"
        )
        ->required();

    solve->callback([args] { commands::ode_solve(*args); });
}

void add_ode_observed_order_subcommand(CLI::App* ode, CLIArgs& cli_args) {
    auto* args = &cli_args.ode.observed_order;
    auto* obs = ode->add_subcommand("observed-order", "Empirically estimate the order of a method");

    obs->add_option("method", args->method_name, "The timestepping method");

    obs->callback([args] { commands::ode_observed_order(*args); });
}

} // namespace conv::cli
