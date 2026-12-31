#pragma once

#include "convergence/io/options.hpp"
#include "convergence/ir/table.hpp"
#include <expected>
#include <filesystem>
#include <ostream>
#include <string>
#include <system_error>

namespace conv::io {

enum class Formats { CSV };

struct IOError {
    std::string message;
    std::filesystem::path filepath;
    std::error_code code;
};

struct WriteError {
    std::string message;
};

std::expected<void, WriteError>
write_csv(const ir::Table& table, std::ostream& stream, const CSVOptions& opt = CSVOptions{});

std::expected<void, IOError> save_csv(
    const ir::Table& table,
    const std::filesystem::path& filepath,
    const CSVOptions& opt = CSVOptions{}
);

} // namespace conv::io
