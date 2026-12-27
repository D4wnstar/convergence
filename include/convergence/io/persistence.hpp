#pragma once

#include "convergence/io/options.hpp"
#include "convergence/ir/table.hpp"
#include <string>

namespace conv::io {

void save_csv(
    const ir::Table& table,
    const std::string& filepath,
    const CSVOptions& opt = CSVOptions{}
);

} // namespace conv::io
