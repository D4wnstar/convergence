#include "convergence/io/persistence.hpp"
#include "convergence/io/options.hpp"
#include "convergence/ir/table.hpp"
#include <fstream>

namespace conv::io {

void save_csv(const conv::ir::Table& table, const std::string& filepath, const CSVOptions& opt) {
    std::ofstream file{filepath};

    // Write column headers
    for (auto& col : table.cols()) {
        file << col.get_label() << opt.separator;
    }
    file << "\n";

    // Write column data
    for (auto& row : table.rows()) {
        for (auto& cell : row) {
            file << cell.to_string() << opt.separator;
        }
        file << "\n";
    }

    file.close();
}

} // namespace conv::io
