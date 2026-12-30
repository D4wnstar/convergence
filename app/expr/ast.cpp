#include "ast.hpp"
#include "convergence/internal/errors.hpp"
#include <cmath>
#include <source_location>
#include <span>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace conv::expr {

Value AST::eval(std::span<const Value> args, NodeIndex idx) const {
    if (args.size() != this->variable_count()) {
        conv::internal::panic(
            "This expression expects " + std::to_string(this->variable_count()) +
                " arguments, but " + std::to_string(args.size()) + " were given",
            std::source_location::current()
        );
    }

    const Node& node = this->node_at(idx);

    return std::visit(
        [this, &args](const auto& node) {
            using T = std::remove_cvref_t<decltype(node)>;

            if constexpr (std::is_same_v<T, Literal>) {
                return node.value;
            } else if constexpr (std::is_same_v<T, Variable>) {
                return args[node.slot]; // NOLINT .at on std::span is C++26
            } else if constexpr (std::is_same_v<T, Call>) {
                std::vector<Value> evaled_children{};
                evaled_children.reserve(node.children.size());
                for (const auto child : node.children) {
                    evaled_children.push_back(this->eval(args, child));
                }
                return this->function_at(node.fn).call(evaled_children);
            } else if constexpr (std::is_same_v<T, Unary>) {
                const Value evaled_child = this->eval(args, node.child);
                switch (node.op) {
                case UnaryOperation::Pos: return evaled_child;
                case UnaryOperation::Neg: return -evaled_child;
                }
            } else if constexpr (std::is_same_v<T, Binary>) {
                const Value left = this->eval(args, node.left);
                const Value right = this->eval(args, node.right);
                switch (node.op) {
                case BinaryOperation::Add: return left + right;
                case BinaryOperation::Sub: return left - right;
                case BinaryOperation::Mul: return left * right;
                case BinaryOperation::Div: return left / right;
                case BinaryOperation::Pow: return std::pow(left, right);
                }
            }

            std::unreachable();
        },
        node
    );
}

} // namespace conv::expr
