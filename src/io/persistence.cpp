#include "convergence/io/persistence.hpp"
#include "convergence/io/options.hpp"
#include "convergence/ir/table.hpp"
#include <cerrno>
#include <cstddef>
#include <expected>
#include <filesystem>
#include <fstream>
#include <ios>
#include <ostream>
#include <system_error>

namespace conv::io {

std::expected<void, WriteError>
write_csv(const conv::ir::Table& table, std::ostream& stream, const CSVOptions& opt) {
    // Write column headers
    const auto& cols = table.cols();
    for (std::size_t i = 0; i < cols.size(); i++) {
        if (i > 0) { stream << opt.separator; }
        stream << cols.at(i).label();

        if (stream.fail()) {
            return std::unexpected{WriteError{.message = "Failed to write to stream"}};
        }
    }
    stream << "\n";

    // Write column data
    for (const auto& row : table.rows()) {
        for (std::size_t i = 0; i < row.size(); i++) {
            if (i > 0) { stream << opt.separator; }
            stream << row.at(i).to_string();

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
