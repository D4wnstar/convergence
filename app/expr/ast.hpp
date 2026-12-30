#pragma once

#include "convergence/internal/errors.hpp"
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <memory>
#include <source_location>
#include <span>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace conv::expr {

using Value = double;
using Slot = std::size_t;
using NodeIndex = std::size_t;
using FunctionIndex = std::size_t;
using NativeFn = std::function<Value(std::span<const Value>)>;

enum class UnaryOperation { Pos, Neg };
enum class BinaryOperation { Add, Sub, Mul, Div, Pow };

struct Literal {
    Value value;
};

struct Variable {
    Slot slot;
};

struct Call {
    FunctionIndex fn;
    std::vector<NodeIndex> children;
};

struct Unary {
    UnaryOperation op;
    NodeIndex child;
};

struct Binary {
    BinaryOperation op;
    NodeIndex left;
    NodeIndex right;
};

using Node = std::variant<Literal, Variable, Call, Unary, Binary>;

struct NamedFunction {
    std::string name;
    std::uint32_t arity;
    NativeFn call;
};

namespace ast_details {

template <std::size_t>
using Arg = double;

template <typename Sequence>
struct FunctionType;

template <std::size_t... I>
struct FunctionType<std::index_sequence<I...>> {
    using Type = std::function<double(Arg<I>...)>;
};

} // namespace ast_details

template <std::size_t N>
using Function = ast_details::FunctionType<std::make_index_sequence<N>>::Type;

struct ArgCountError {
    std::string message;
};

class AST {
  private:
    std::vector<Node> nodes_;
    std::vector<NamedFunction> functions_;
    NodeIndex root_;
    Slot variable_count_;

    [[nodiscard]] Value eval(std::span<const Value> args, NodeIndex idx) const;

  public:
    AST(std::vector<Node> nodes,
        std::vector<NamedFunction> functions,
        NodeIndex root,
        Slot variable_count)
        : nodes_{std::move(nodes)}, functions_{std::move(functions)}, root_{root},
          variable_count_{variable_count} {}

    [[nodiscard]] const Node& node_at(NodeIndex idx) const {
        return this->nodes_.at(idx);
    }

    [[nodiscard]] const NamedFunction& function_at(FunctionIndex idx) const {
        return this->functions_.at(idx);
    }

    [[nodiscard]] NodeIndex root() const {
        return this->root_;
    }

    [[nodiscard]] Slot variable_count() const {
        return this->variable_count_;
    }

    [[nodiscard]] Value eval(std::span<const Value> args) const {
        return this->eval(args, this->root());
    };

    template <typename... Args>
        requires(std::constructible_from<Value, Args> && ...)
    [[nodiscard]] Value eval(Args&&... args) const {
        std::array<Value, sizeof...(Args)> input = {std::forward<Args>(args)...};
        return this->eval(input);
    };

    [[nodiscard]] std::expected<Value, ArgCountError> try_eval(std::span<const Value> args) const {
        if (args.size() != this->variable_count()) {
            return std::unexpected{ArgCountError{
                "This expression expects " + std::to_string(this->variable_count()) +
                    " arguments, but " + std::to_string(args.size()) + " were given",
            }};
        }

        return this->eval(args);
    }

    template <typename... Args>
        requires(std::constructible_from<Value, Args> && ...)
    [[nodiscard]] std::expected<Value, ArgCountError> try_eval(Args&&... args) const {

        if (sizeof...(Args) != this->variable_count()) {
            return std::unexpected{ArgCountError{
                "This expression expects " + std::to_string(this->variable_count()) +
                    " arguments, but " + std::to_string(sizeof...(Args)) + " were given",
            }};
        }

        return this->eval(std::forward<Args>(args)...);
    };

    template <std::size_t N>
    [[nodiscard]] std::expected<Function<N>, ArgCountError> try_as_function() const& {
        if (N != this->variable_count()) {
            return std::unexpected{ArgCountError{
                "This expression's number of variables (" + std::to_string(this->variable_count()) +
                    ") does not match the requested number of function arguments (" +
                    std::to_string(N) + ")",
            }};
        }

        return Function<N>{[this](auto... args) { return this->eval(args...); }};
    }

    template <std::size_t N>
    [[nodiscard]] Function<N> as_function() const& {
        const auto result = this->try_as_function<N>();
        if (!result) {
            conv::internal::panic(result.error().message, std::source_location::current());
        }
        return *result;
    };

    template <std::size_t N>
    [[nodiscard]] std::expected<Function<N>, ArgCountError> try_into_function() && {
        if (N != this->variable_count()) {
            return std::unexpected{ArgCountError{
                "This expression's number of variables (" + std::to_string(this->variable_count()) +
                    ") does not match the requested number of function arguments (" +
                    std::to_string(N) + ")",
            }};
        }

        return Function<N>{
            [ast = std::make_shared<const AST>(std::move(*this))](auto... args) {
                return ast->eval(args...);
            },
        };
    }

    template <std::size_t N>
    [[nodiscard]] Function<N> into_function() && {
        const auto result = std::move(*this).try_into_function<N>();
        if (!result) {
            conv::internal::panic(result.error().message, std::source_location::current());
        }
        return *result;
    };
};

} // namespace conv::expr
