#include <stdexcept>
#include <string>

namespace conv::cli {

struct CommandError : public std::runtime_error {
    explicit CommandError(const std::string& msg) : std::runtime_error{msg} {}
};

} // namespace conv::cli
