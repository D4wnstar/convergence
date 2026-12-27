#include "convergence/io/persistence.hpp"
#include "convergence/io/options.hpp"
#include "convergence/ir/table.hpp"
#include <cstddef>
#include <fstream>
#include <ostream>
#include <string>

namespace conv::io {

void write_csv(const conv::ir::Table& table, std::ostream& stream, const CSVOptions& opt) {
    // Write column headers
    const auto& cols = table.cols();
    for (std::size_t i = 0; i < cols.size(); i++) {
        if (i > 0) { stream << opt.separator; }
        stream << cols.at(i).label();
    }
    stream << "\n";

    // Write column data
    for (const auto& row : table.rows()) {
        for (std::size_t i = 0; i < row.size(); i++) {
            if (i > 0) { stream << opt.separator; }
            stream << row.at(i).to_string();
        }
        stream << "\n";
    }
}

void save_csv(const conv::ir::Table& table, const std::string& filepath, const CSVOptions& opt) {
    std::ofstream file{filepath};
    write_csv(table, file, opt);
    file.close();
}

} // namespace conv::io
