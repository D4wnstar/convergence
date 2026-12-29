#include "convergence/io/persistence.hpp"
#include "convergence/io/options.hpp"
#include "convergence/ir/table.hpp"
#include <algorithm>
#include <array>
#include <cerrno>
#include <expected>
#include <filesystem>
#include <fstream>
#include <ios>
#include <ostream>
#include <ranges>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace conv::io {

namespace {

std::string escape_csv_string(std::string_view str, char separator) {
    const bool needs_escaping =
        str.contains(separator) || str.contains('\n') || str.contains('\r') || str.contains('"');

    if (!needs_escaping) { return std::string{str}; }

    std::string new_str{};
    // Reserve bytes for old str + 2 wrapping quotes + any doubled quote
    new_str.reserve(str.size() + 2 + std::ranges::count(str, '"'));

    new_str.push_back('"'); // Quote at the start
    for (const auto c : str) {
        new_str.push_back(c);
        if (c == '"') { new_str.push_back(c); } // Double all quotes
    }
    new_str.push_back('"'); // Quote at the end

    return new_str;
}

} // namespace

std::expected<void, WriteError>
write_csv(const conv::ir::Table& table, std::ostream& stream, const CSVOptions& opt) {
    // Write header row
    for (const auto [i, col] : std::views::enumerate(table.cols())) {
        if (i > 0) { stream << opt.separator(); }
        stream << escape_csv_string(col.label(), opt.separator());

        if (stream.fail()) {
            return std::unexpected{WriteError{.message = "Failed to write to stream"}};
        }
    }
    stream << "\n";

    // Write data rows
    for (const auto row : table.rows()) {
        for (const auto [i, cell] : std::views::enumerate(row)) {
            if (i > 0) { stream << opt.separator(); }
            stream << escape_csv_string(cell.to_string(), opt.separator());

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
