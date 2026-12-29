#include "convergence/io/persistence.hpp"
#include "convergence/io/options.hpp"
#include "convergence/ir/table.hpp"
#include "utils.hpp"
#include <algorithm>
#include <array>
#include <cerrno>
#include <expected>
#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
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
    // Write to a different temp file in the same folder first for atomic writes
    auto tmp_path =
        filepath.parent_path() / (filepath.filename().string() + ".tmp-" + utils::unique_string());

    // If the temp file exist (exceedingly unlikely, but still), use a different name
    int attempt = 1;
    constexpr int max_attempts = 10;
    for (; attempt <= max_attempts; attempt++) {
        if (std::filesystem::exists(tmp_path)) {
            tmp_path = filepath.parent_path() /
                       (filepath.filename().string() + ".tmp-" + utils::unique_string());
        } else {
            break;
        }
    }
    if (attempt == max_attempts) {
        return std::unexpected{IOError{
            .message = std::format(
                "Couldn't find a unique name for a temporary file after {} attempts",
                attempt
            ),
            .filepath = filepath,
            .code = std::make_error_code(std::errc::file_exists),
        }};
    }

    // Open the temp file. Could still fail because of a data race
    errno = 0;
    auto tmp_file = std::ofstream{tmp_path};
    if (!tmp_file.is_open()) {
        return std::unexpected{IOError{
            .message = "Failed to open temporary file",
            .filepath = filepath,
            .code = {errno, std::generic_category()},
        }};
    }

    // Once the temp file is open, write the CSV table to it
    const auto result = write_csv(table, tmp_file, opt);
    if (!result) {
        return std::unexpected{IOError{
            .message = result.error().message,
            .filepath = filepath,
            .code = std::make_error_code(std::errc::io_error),
        }};
    }

    // Close the temp file
    errno = 0;
    tmp_file.close();
    if (tmp_file.fail()) {
        return std::unexpected{IOError{
            .message = "Failed to close temporary file",
            .filepath = filepath,
            .code = {errno, std::generic_category()},
        }};
    }

    // Rename the temp file into a real file
    std::error_code code{};
    std::filesystem::rename(tmp_path, filepath, code);
    if (code.value() != 0) {
        return std::unexpected{IOError{
            .message = "Failed to rename temporary file into desired file",
            .filepath = filepath,
            .code = code,
        }};
    }

    return {};
}

} // namespace conv::io
