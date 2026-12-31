#include "CLI/CLI.hpp"
#include "args/setup.hpp"
#include "commands/commands.hpp"
#include <format>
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

    solve
        ->add_option(
            "equation,-e,--equation",
            args->expr,
            "The equation to solve. If the equation begins with a minus sign, you need to pass it "
            "after -e or --equation"
        )
        ->required();
    solve->add_option("-v,--variables", args->variables)
        ->description(
            std::format(
                "The variable names of the independent and dependent variables, in that order "
                "(default: {} {})",
                args->variables.at(0),
                args->variables.at(1)
            )
        )
        ->expected(2);
    auto* t_start_opt =
        solve->add_option("--t_start", args->t_start)
            ->description(std::format("The initial time (default: {})", args->t_start));
    auto* x_start_opt =
        solve->add_option("--x_start", args->x_start)
            ->description(std::format("The initial position (default: {})", args->x_start));
    solve->add_option("--t_end,--to", args->t_end)
        ->description(std::format("The final time (default: {})", args->t_end));
    solve->add_option("--from", args->from, "Shorthand for both --t_start and --x_start")
        ->excludes(t_start_opt, x_start_opt)
        ->expected(2);
    solve->add_option("--timestep,--every", args->timestep)
        ->description(std::format("The timestep (default: {})", args->timestep));
    solve->add_option("-m,--method,--with", args->method_name)
        ->description(std::format("The timestepping method (default: {})", args->method_name));
    solve->add_option(
        "-f,--format",
        args->format,
        "The format of the output file (default: chosen from the output file's extension)"
    );
    solve
        ->add_option(
            "-o,--output",
            args->out_path,
            "The path to output the results to. Use '-' for stdout"
        )
        ->required();

    solve->callback([args] { commands::ode_solve(*args); });
}

void add_ode_observed_order_subcommand(CLI::App* ode, CLIArgs& cli_args) {
    auto* args = &cli_args.ode.observed_order;
    auto* obs = ode->add_subcommand("observed-order", "Empirically estimate the order of a method");

    obs->add_option("method", args->method_name, "The timestepping method")->required();

    obs->callback([args] { commands::ode_observed_order(*args); });
}

} // namespace conv::cli
