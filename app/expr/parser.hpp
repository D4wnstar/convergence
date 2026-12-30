#pragma once

#include "ast.hpp"
#include "convergence/internal/errors.hpp"
#include <algorithm>
#include <cstdint>
#include <expected>
#include <iterator>
#include <optional>
#include <ranges>
#include <source_location>
#include <stack>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace conv::expr {

struct DuplicateNameError {
    std::string message;

    DuplicateNameError(std::string name, std::string role)
        : message{
              "Duplicate name found: '" + std::move(name) + "' is already a '" + std::move(role) +
                  "'",
          } {}

    DuplicateNameError(std::string name, std::string role1, std::string role2)
        : message{
              "Duplicate name found: '" + std::move(name) + "' cannot simultaneously be a '" +
                  std::move(role1) + "' and a '" + std::move(role2) + "'",
          } {}
};

struct ParseError {
    std::string message;
};

class VariableRegistry {
  private:
    std::unordered_map<std::string, Slot> variables_;

  public:
    VariableRegistry() = default;

    static std::expected<VariableRegistry, DuplicateNameError>
    from(std::vector<std::string> variables) {
        VariableRegistry reg{};
        for (auto&& name : variables) {
            const auto result = reg.add(std::move(name));
            if (!result) { return std::unexpected{result.error()}; }
        }
        return reg;
    }

    std::expected<Slot, DuplicateNameError> add(std::string name) {
        if (this->variables_.contains(name)) {
            return std::unexpected{DuplicateNameError{name, "variable"}};
        }
        const Slot slot = this->variables_.size();
        this->variables_.emplace(std::move(name), slot);
        return slot;
    }

    [[nodiscard]] std::optional<Slot> find_slot_for(const std::string& name) const {
        const auto maybe = this->variables_.find(name);
        if (maybe == this->variables_.end()) { return std::nullopt; }
        return maybe->second;
    }

    [[nodiscard]] Slot size() const {
        return this->variables_.size();
    }

    [[nodiscard]] auto names() const {
        return std::ranges::views::keys(this->variables_);
    }
};

class ConstantRegistry {
  private:
    std::unordered_map<std::string, Value> constants_;

  public:
    [[nodiscard]] static ConstantRegistry standard();

    std::expected<void, DuplicateNameError> add(std::string name, Value value) {
        if (this->constants_.contains(name)) {
            return std::unexpected{DuplicateNameError{name, "constant"}};
        }
        this->constants_.emplace(std::move(name), value);
        return std::expected<void, DuplicateNameError>{};
    }

    [[nodiscard]] std::optional<Value> find(const std::string& name) const {
        const auto maybe = this->constants_.find(name);
        if (maybe == this->constants_.end()) { return std::nullopt; }
        return maybe->second;
    }

    [[nodiscard]] auto names() const {
        return std::ranges::views::keys(this->constants_);
    }
};

class FunctionRegistry {
  private:
    std::unordered_map<std::string, NamedFunction> functions_;

  public:
    [[nodiscard]] static FunctionRegistry standard();

    std::expected<void, DuplicateNameError>
    add(std::string name, std::uint32_t arity, NativeFn fn) {
        if (this->functions_.contains(name)) {
            return std::unexpected{DuplicateNameError{name, "function"}};
        }
        auto f = NamedFunction{.name = name, .arity = arity, .call = std::move(fn)};
        this->functions_.emplace(std::move(name), std::move(f));
        return std::expected<void, DuplicateNameError>{};
    }

    [[nodiscard]] const NamedFunction* find(const std::string& name) const {
        const auto maybe = this->functions_.find(name);
        if (maybe == this->functions_.end()) { return nullptr; }
        return &maybe->second;
    }

    [[nodiscard]] auto names() const {
        return std::ranges::views::keys(this->functions_);
    }
};

class Context {
  private:
    VariableRegistry variables_;
    ConstantRegistry constants_;
    FunctionRegistry functions_;

    Context(VariableRegistry vars, ConstantRegistry consts, FunctionRegistry fns)
        : variables_{std::move(vars)}, constants_{std::move(consts)}, functions_{std::move(fns)} {}

  public:
    static std::expected<Context, DuplicateNameError>
    from(VariableRegistry vars, ConstantRegistry consts, FunctionRegistry fns);

    static std::expected<Context, DuplicateNameError> standard(std::vector<std::string> variables) {
        const auto var_reg = VariableRegistry::from(std::move(variables));
        if (!var_reg) { return std::unexpected{var_reg.error()}; }
        return Context::from(*var_reg, ConstantRegistry::standard(), FunctionRegistry::standard());
    }

    [[nodiscard]] const VariableRegistry& variables() const {
        return this->variables_;
    }

    [[nodiscard]] const ConstantRegistry& constants() const {
        return this->constants_;
    }

    [[nodiscard]] const FunctionRegistry& functions() const {
        return this->functions_;
    }
};

struct ParseState {
    std::stack<NodeIndex> idxs;
    std::vector<Node> nodes;
    std::vector<NamedFunction> functions;
    std::stack<std::uint32_t> arg_count;

    NodeIndex add_node(Node node) {
        this->nodes.push_back(std::move(node));
        const NodeIndex idx = this->nodes.size() - 1;
        this->idxs.push(idx);
        return idx;
    }

    NodeIndex pop() {
        if (this->idxs.empty()) {
            conv::internal::panic("Tried to pop empty node stack", std::source_location::current());
        }
        const NodeIndex idx = this->idxs.top();
        this->idxs.pop();
        return idx;
    }

    NodeIndex push_unary(UnaryOperation op) {
        const NodeIndex child = this->idxs.top();

        // A unary on a literal is just an identity or a sign change
        // In this case, avoid adding an unnecessary node and simply return
        // the index to the existing Literal with its sign updated
        if (auto* lit = std::get_if<Literal>(&this->nodes.at(child))) {
            switch (op) {
            case UnaryOperation::Pos: return child;
            case UnaryOperation::Neg: {
                lit->value = -lit->value;
                return child;
            }
            }
        }

        this->pop();
        return this->add_node(Unary{.op = op, .child = child});
    }

    NodeIndex push_binary(BinaryOperation op) {
        const NodeIndex right = this->pop();
        const NodeIndex left = this->pop();
        return this->add_node(Binary{.op = op, .left = left, .right = right});
    }

    FunctionIndex add_function(NamedFunction fn) {
        // If the function already exists, reuse index
        if (const auto it = std::ranges::find(this->functions, fn.name, &NamedFunction::name);
            it != this->functions.end()) {
            return std::distance(this->functions.begin(), it);
        }

        // Else add it
        this->functions.push_back(std::move(fn));
        return this->functions.size() - 1;
    }
};

std::expected<AST, ParseError> parse(const std::string& expr, const Context& ctx);

} // namespace conv::expr
