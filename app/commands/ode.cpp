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
#include <algorithm>
#include <cassert>
#include <cctype>
#include <filesystem>
#include <format>
#include <iostream>
#include <string>
#include <string_view>
#include <utility>

namespace conv::cli::commands {

using namespace conv;

namespace {

ode::Method* string_to_method(const std::string& name) {
    if (name == "euler") { return ode::euler; }
    throw cli::CommandError{"No method called '" + name + "'"};
}

void validate_path(const std::filesystem::path& path) {
    if (std::filesystem::is_directory(path)) {
        throw cli::CommandError{"Output path already exists and is a directory"};
    }

    // Trailing slash means path is dir
    if (!path.has_filename()) { throw cli::CommandError{"Output path cannot be a directory"}; }

    // All parent folders must exist or path must be at the root
    auto parent = path;
    while (parent.has_parent_path() && parent != "/") {
        parent = parent.parent_path();
        if (!std::filesystem::exists(parent)) {
            throw cli::CommandError{
                std::format("Parent folder '{}' does not exist", parent.string())
            };
        }
    }
}

void to_lower(std::string& s) {
    std::ranges::transform(s, s.begin(), [](const char c) {
        return static_cast<char>(std::tolower(c));
    });
}

io::Formats ext_to_format(std::string_view ext) {
    if (ext == ".csv") { return io::Formats::CSV; }
    throw cli::CommandError{std::format("Extension '{}' is not supported", ext)};
}

io::Formats name_to_format(std::string_view name) {
    if (name == "csv") { return io::Formats::CSV; }
    throw cli::CommandError{std::format("Format '{}' is not supported", name)};
}

void save_csv(const ode::SimulationResults& results, const std::filesystem::path& path) {
    const auto result = io::save_csv(results.to_table(), path);
    if (!result) {
        throw cli::CommandError{std::format(
            "Saving results to {} failed. Reason: {} (Error {}: {})",
            result.error().filepath.string(),
            result.error().message,
            result.error().code.value(),
            result.error().code.message()
        )};
    }
}

} // namespace

void ode_solve(const ODESolveArgs& args) {
    validate_path(args.out_path);

    const auto ctx = expr::Context::standard(args.variables);
    if (!ctx) {
        throw CLI::ParseError{std::format("Invalid variables. Reason: {}", ctx.error().message), 1};
    }

    auto ast = expr::parse(args.expr, *ctx);
    if (!ast) {
        const auto msg = std::format(
            "Parsing expression '{}' failed. Reason: {}",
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
        return;
    }

    // Save to disk
    io::Formats format{};
    if (args.format.empty()) {
        // Autodetect format from extension
        auto extension = args.out_path.extension().string(); // Includes leading dot
        to_lower(extension);
        format = ext_to_format(extension);
    } else {
        // Use user-given format
        std::string name = args.format;
        to_lower(name);
        format = name_to_format(name);
    }

    switch (format) { // NOLINT remove when there is more than one case
    case io::Formats::CSV: save_csv(*results, args.out_path); break;
    }

    std::cout << "Results saved to " << args.out_path << "\n";
}

void ode_observed_order(const ODEObservedOrderArgs& args) {
    const auto method = string_to_method(args.method_name);
    const auto order = conv::ode::observed_order_experiment(method);
    if (!order) { throw cli::CommandError{"Solver failed. Reason: " + order.error().message}; }
    std::cout << "Observed order: " << *order << "\n";
}

} // namespace conv::cli::commands
