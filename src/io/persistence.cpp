#include "convergence/io/persistence.hpp"
#include "convergence/io/options.hpp"
#include "convergence/ir/table.hpp"
#include <cerrno>
#include <expected>
#include <filesystem>
#include <fstream>
#include <ios>
#include <ostream>
#include <ranges>
#include <system_error>

namespace conv::io {

std::expected<void, WriteError>
write_csv(const conv::ir::Table& table, std::ostream& stream, const CSVOptions& opt) {
    // Write header row
    for (const auto [i, col] : std::views::enumerate(table.cols())) {
        if (i > 0) { stream << opt.separator(); }
        stream << col.label();

        if (stream.fail()) {
            return std::unexpected{WriteError{.message = "Failed to write to stream"}};
        }
    }
    stream << "\n";

    // Write data rows
    for (const auto row : table.rows()) {
        for (const auto [i, cell] : std::views::enumerate(row)) {
            if (i > 0) { stream << opt.separator(); }
            stream << cell.to_string();

            if (stream.fail()) {
                return std::unexpected{WriteError{.message = "Failed to write to stream"}};
            }
        }
        stream << "\n";
    }

    return {};
}

std::expected<void, IOError> save_csv(
    const conv::ir::Table& table,
    const std::filesystem::path& filepath,
    const CSVOptions& opt
) {
    if (std::filesystem::is_directory(filepath)) {
        return std::unexpected{IOError{
            .message = "Filepath is already a directory",
            .filepath = filepath,
            .code = std::make_error_code(std::errc::is_a_directory),
        }};
    }

    errno = 0;
    std::ofstream file{filepath, std::ios::out | std::ios::binary};
    if (!file.is_open()) {
        return std::unexpected{IOError{
            .message = "Failed to open file",
            .filepath = filepath,
            .code = {errno, std::generic_category()},
        }};
    }

    const auto result = write_csv(table, file, opt);
    if (!result) {
        return std::unexpected{IOError{
            .message = result.error().message,
            .filepath = filepath,
            .code = std::make_error_code(std::errc::io_error),
        }};
    }

    errno = 0;
    file.close();
    if (file.fail()) {
        return std::unexpected{IOError{
            .message = "Failed to close file",
            .filepath = filepath,
            .code = {errno, std::generic_category()},
        }};
    }

    return {};
}

} // namespace conv::io
