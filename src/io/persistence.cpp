#include "convergence/io/persistence.hpp"
#include "convergence/io/options.hpp"
#include "convergence/ir/table.hpp"
#include <cstddef>
#include <fstream>
#include <string>

namespace conv::io {

void save_csv(const conv::ir::Table& table, const std::string& filepath, const CSVOptions& opt) {
    std::ofstream file{filepath};

    // Write column headers
    const auto& cols = table.cols();
    for (std::size_t i = 0; i < cols.size(); i++) {
        if (i > 0) {
            file << opt.separator;
        }
        file << cols.at(i).get_label();
    }
    file << "\n";

    // Write column data
    for (const auto& row : table.rows()) {
        for (std::size_t i = 0; i < row.size(); i++) {
            if (i > 0) {
                file << opt.separator;
            }
            file << row.at(i).to_string();
        }
        file << "\n";
    }

    file.close();
}

} // namespace conv::io
