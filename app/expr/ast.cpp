#include "ast.hpp"
#include "convergence/internal/errors.hpp"
#include <cmath>
#include <source_location>
#include <span>
#include <string>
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
    if (const auto* lit = std::get_if<Literal>(&node)) { return lit->value; }
    if (const auto* var = std::get_if<Variable>(&node)) { return args[var->slot]; } // NOLINT
    if (const auto* call = std::get_if<Call>(&node)) {
        std::vector<Value> evaled_children{};
        evaled_children.reserve(call->children.size());
        for (const auto child : call->children) {
            evaled_children.push_back(this->eval(args, child));
        }
        return this->function_at(call->fn).call(evaled_children);
    }
    if (const auto* unary = std::get_if<Unary>(&node)) {
        const Value evaled_child = this->eval(args, unary->child);
        switch (unary->op) {
        case UnaryOperation::Pos: return evaled_child;
        case UnaryOperation::Neg: return -evaled_child;
        }
    }
    if (const auto* binary = std::get_if<Binary>(&node)) {
        const Value left = this->eval(args, binary->left);
        const Value right = this->eval(args, binary->right);
        switch (binary->op) {
        case BinaryOperation::Add: return left + right;
        case BinaryOperation::Sub: return left - right;
        case BinaryOperation::Mul: return left * right;
        case BinaryOperation::Div: return left / right;
        case BinaryOperation::Pow: return std::pow(left, right);
        }
    }
    conv::internal::panic("Unhandled AST node type", std::source_location::current());
}

} // namespace conv::expr
