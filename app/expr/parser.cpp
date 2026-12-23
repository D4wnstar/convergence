#include "parser.hpp"
#include "ast.hpp"
#include "grammar.hpp"
#include <algorithm>
#include <expected>
#include <iostream>
#include <ranges>
#include <string>
#include <string_view>
#include <tao/pegtl/config.hpp>
#include <tao/pegtl/parse.hpp>
#include <tao/pegtl/parse_error.hpp>
#include <tao/pegtl/text_view_input.hpp>
#include <unordered_map>
#include <utility>
#include <variant>

namespace conv::expr {

Context::Context(VariableRegistry vars, ConstantRegistry consts, FunctionRegistry fns)
    : variables_{std::move(vars)}, constants_{std::move(consts)}, functions_{std::move(fns)} {
    std::unordered_map<std::string_view, std::string_view> seen{};

    auto add_names = [&seen](const auto& names, std::string_view role) {
        for (const auto& name : names) {
            auto result = seen.emplace(name, role);
            if (!result.second) {
                throw DuplicateNameError{
                    name,
                    std::string{result.first->second},
                    std::string{role},
                };
            }
        }
    };

    add_names(this->variables_.names(), "variable");
    add_names(this->constants_.names(), "constant");
    add_names(this->functions_.names(), "function");
}

std::expected<AST, ParseError> parse(const std::string& expr, const Context& ctx) {
    auto input = tao::pegtl::text_view_input<>{expr};
    auto state = ParseState{};

    try {
        const bool result = tao::pegtl::parse<grammar::root, grammar::actions>(input, state, ctx);
        if (!result) { return std::unexpected{ParseError{"Invalid expression"}}; }
    } catch (const ParseError& error) { return std::unexpected{ParseError{error.what()}}; }

    std::cout << "Nodes:\n";

    for (auto [idx, node] : std::views::enumerate(state.nodes)) {
        if (auto* lit = std::get_if<Literal>(&node)) {
            std::cout << "- (" << idx << ") Literal: " << lit->value << "\n";
        } else if (auto* var = std::get_if<Variable>(&node)) {
            std::cout << "- (" << idx << ") Variable: " << var->slot << "\n";
        } else if (auto* call = std::get_if<Call>(&node)) {
            std::cout << "- (" << idx << ") Call: " << call->fn << "; Children: [";
            std::ranges::for_each(call->children, [](NodeIndex idx) { std::cout << idx << ", "; });
            std::cout << "]\n";
        } else if (auto* unary = std::get_if<Unary>(&node)) {
            std::cout << "- (" << idx << ") Unary: ";
            switch (unary->op) {
            case UnaryOperation::Pos: std::cout << "Pos"; break;
            case UnaryOperation::Neg: std::cout << "Neg"; break;
            }
            std::cout << "; Child: " << unary->child << "\n";
        } else if (auto* binary = std::get_if<Binary>(&node)) {
            std::cout << "- (" << idx << ") Binary: ";
            switch (binary->op) {
            case BinaryOperation::Add: std::cout << "Add"; break;
            case BinaryOperation::Sub: std::cout << "Sub"; break;
            case BinaryOperation::Mul: std::cout << "Mul"; break;
            case BinaryOperation::Div: std::cout << "Div"; break;
            case BinaryOperation::Pow: std::cout << "Pow"; break;
            }
            std::cout << "; Children: [" << binary->left << ", " << binary->right << "]\n";
        }
    }

    if (state.idxs.size() != 1) {
        return std::unexpected{ParseError{
            "Parsing did not result in a single root. Number of final nodes: " +
            std::to_string(state.idxs.size())
        }};
    }

    return AST{
        std::move(state.nodes),
        std::move(state.functions),
        state.idxs.top(),
        ctx.variables().size()
    };
}

} // namespace conv::expr
