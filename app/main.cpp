#include "CLI/CLI.hpp"
#include "args/setup.hpp"
#include <string>

int main(int argc, char** argv) {
    auto app = CLI::App{"A command line interface for the Convergence library."};
    argv = app.ensure_utf8(argv);

    auto args = conv::cli::CLIArgs{};
    conv::cli::setup_cli(app, args);

    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& e) { return app.exit(e); }
}
