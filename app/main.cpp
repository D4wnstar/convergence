#include "CLI/CLI.hpp"
#include "args/setup.hpp"
#include "commands/errors.hpp"
#include <iostream>
#include <optional>

int main(int argc, char** argv) {
    // CLI::App construction is fallible and may throw
    auto maybe_app = std::optional<CLI::App>{};
    try {
        maybe_app.emplace("A command line interface for the Convergence library.");
    } catch (const CLI::Error& error) {
        std::cerr << "Failed to initialize CLI app. Error: " << error.what() << "\n";
        return error.get_exit_code();
    }
    CLI::App& app = *maybe_app;

    argv = app.ensure_utf8(argv);

    auto args = conv::cli::CLIArgs{};
    conv::cli::setup_cli(app, args);

    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& e) {
        return app.exit(e);
    } catch (const conv::cli::CommandError& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }

    return 0;
}
