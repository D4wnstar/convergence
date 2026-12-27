#pragma once

#include "convergence/io/options.hpp"
#include "convergence/ir/table.hpp"
#include <ostream>
#include <string>

namespace conv::io {

void write_csv(const ir::Table& table, std::ostream& stream, const CSVOptions& opt = CSVOptions{});

void save_csv(
    const ir::Table& table,
    const std::string& filepath,
    const CSVOptions& opt = CSVOptions{}
);

} // namespace conv::io
