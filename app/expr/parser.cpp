#include "parser.hpp"
#include "ast.hpp"
#include "grammar.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <exception>
#include <expected>
#include <iostream>
#include <numbers>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tao/pegtl/config.hpp>
#include <tao/pegtl/parse.hpp>
#include <tao/pegtl/parse_error.hpp>
#include <tao/pegtl/parse_error_base.hpp>
#include <tao/pegtl/text_view_input.hpp>
#include <unordered_map>
#include <utility>
#include <variant>

namespace conv::expr {

ConstantRegistry ConstantRegistry::standard() {
    ConstantRegistry registry{};

    auto add = [&registry](std::string name, Value value) {
        if (!registry.add(std::move(name), value)) {
            throw std::logic_error{"Duplicate standard constant"};
        }
    };

    add("pi", std::numbers::pi);
    add("e", std::numbers::e);
    add("golden_ratio", std::numbers::phi);

    return registry;
}

FunctionRegistry FunctionRegistry::standard() {
    using UnaryMathFunction = Value(Value);
    using BinaryMathFunction = Value(Value, Value);

    FunctionRegistry registry{};

    auto add_unary = [&registry](std::string name, UnaryMathFunction fn) {
        auto result = registry.add(std::move(name), 1, [fn](std::span<const Value> args) {
            return fn(args[0]); // NOLINT
        });
        if (!result) { throw std::logic_error{"Duplicate standard function"}; }
    };

    auto add_binary = [&registry](std::string name, BinaryMathFunction fn) {
        auto result = registry.add(std::move(name), 2, [fn](std::span<const Value> args) {
            return fn(args[0], args[1]); // NOLINT
        });
        if (!result) { throw std::logic_error{"Duplicate standard function"}; }
    };

    add_unary("sin", std::sin);
    add_unary("cos", std::cos);
    add_unary("tan", std::tan);
    add_unary("arcsin", std::asin);
    add_unary("arccos", std::acos);
    add_unary("arctan", std::atan);
    add_unary("sinh", std::sinh);
    add_unary("cosh", std::cosh);
    add_unary("tanh", std::tanh);
    add_unary("arcsinh", std::asinh);
    add_unary("arccosh", std::acosh);
    add_unary("arctanh", std::atanh);

    add_unary("exp", std::exp);
    add_unary("ln", std::log);
    add_unary("log2", std::log2);
    add_unary("log10", std::log10);

    add_unary("sqrt", std::sqrt);
    add_unary("cbrt", std::cbrt);
    add_unary("abs", std::fabs);
    add_unary("floor", std::floor);
    add_unary("ceil", std::ceil);
    add_unary("round", std::round);
    add_unary("trunc", std::trunc);

    add_unary("erf", std::erf);
    add_unary("erfc", std::erfc);
    add_unary("tgamma", std::tgamma);
    add_unary("lgamma", std::lgamma);

    add_binary("min", std::fmin);
    add_binary("max", std::fmax);

    return registry;
}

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

namespace {

// DEBUG: Dump tree
// NOLINTNEXTLINE
void dump_ast(const ParseState& state) {
    auto stack_copy = state.idxs;
    std::cout << "Remaining parse stack size: " << stack_copy.size() << "\n";
    std::cout << "Stack (top-to-bottom):\n";
    while (!stack_copy.empty()) {
        std::cout << "- " + std::to_string(stack_copy.top()) << "\n";
        stack_copy.pop();
    }

    std::cout << "Nodes:\n";
    for (auto [idx, node] : std::views::enumerate(state.nodes)) {
        std::cout << "- (" << idx << ") ";
        std::string msg;
        if (const auto* lit = std::get_if<Literal>(&node)) {
            msg = "Literal " + std::to_string(lit->value);
        }
        if (const auto* var = std::get_if<Variable>(&node)) {
            msg = "Variable " + std::to_string(var->slot);
        } // NOLINT
        if (const auto* call = std::get_if<Call>(&node)) {
            msg = "Function " + std::to_string(call->fn) + " [";
            for (auto c : call->children) {
                msg += std::to_string(c) + ", ";
            }
            msg += ']';
        }
        if (const auto* unary = std::get_if<Unary>(&node)) {
            msg = "Unary(";
            switch (unary->op) {
            case UnaryOperation::Pos: msg += "Pos"; break;
            case UnaryOperation::Neg: msg += "Neg"; break;
            }
            msg += ") " + std::to_string(unary->child);
        }
        if (const auto* binary = std::get_if<Binary>(&node)) {
            msg = "Binary(";
            switch (binary->op) {
            case BinaryOperation::Add: msg += "Add"; break;
            case BinaryOperation::Sub: msg += "Sub"; break;
            case BinaryOperation::Mul: msg += "Mul"; break;
            case BinaryOperation::Div: msg += "Div"; break;
            case BinaryOperation::Pow: msg += "Pow"; break;
            }
            msg +=
                ") [" + std::to_string(binary->left) + ", " + std::to_string(binary->right) + "]";
        }
        std::cout << msg << "\n";
    }
}

} // namespace

std::expected<AST, ParseError> parse(const std::string& expr, const Context& ctx) {
    using Input = tao::pegtl::text_view_input<>;
    auto input = Input{expr};
    auto state = ParseState{};

    try {
        const bool result = tao::pegtl::parse<grammar::root, grammar::actions>(input, state, ctx);
        if (!result) { return std::unexpected{ParseError{"Invalid expression"}}; }
    } catch (const ParseError& error) {
        return std::unexpected{ParseError{error.what()}};
    } catch (const Input::parse_error_t& error) {
        const auto& pos = error.position_object();
        const auto pad = std::string(std::max(std::size_t{0}, pos.column - 1), ' ');
        std::string msg = std::string{error.message()} + "\n" + expr + "\n" + pad + '^';
        return std::unexpected{ParseError{msg}};
    } catch (const tao::pegtl::parse_error_base& error) {
        return std::unexpected{ParseError{error.what()}};
    } catch (const std::exception& error) { return std::unexpected{ParseError{error.what()}}; }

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
