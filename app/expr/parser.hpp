#pragma once

#include "ast.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <expected>
#include <iterator>
#include <optional>
#include <ranges>
#include <stack>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

namespace conv::expr {

struct DuplicateNameError : public std::runtime_error {
    DuplicateNameError(std::string name, std::string role)
        : std::runtime_error{
              "Duplicate name found: '" + std::move(name) + "' is already a '" + std::move(role) +
              "'"
          } {}

    DuplicateNameError(std::string name, std::string role1, std::string role2)
        : std::runtime_error{
              "Duplicate name found: '" + std::move(name) + "' cannot simultaneously be a '" +
              std::move(role1) + "' and a '" + std::move(role2) + "'"
          } {}
};

struct ParseError : public std::runtime_error {
    ParseError(const std::string& message) : std::runtime_error{message} {}
};

class VariableRegistry {
  private:
    std::unordered_map<std::string, Slot> variables;

  public:
    VariableRegistry() : variables{{}} {}
    VariableRegistry(std::vector<std::string> variables) : variables({}) {
        for (auto&& name : variables) {
            auto result = this->add(std::move(name));
            if (!result) { throw std::move(result).error(); }
        }
    }

    std::expected<Slot, DuplicateNameError> add(std::string name) {
        if (this->variables.contains(name)) {
            return std::unexpected{DuplicateNameError{name, "variable"}};
        }
        Slot slot = this->variables.size();
        this->variables.emplace(std::move(name), slot);
        return slot;
    };

    [[nodiscard]] std::optional<Slot> find_slot_for(const std::string& name) const {
        auto maybe = this->variables.find(name);
        if (maybe == this->variables.end()) { return std::nullopt; }
        return maybe->second;
    }

    [[nodiscard]] Slot size() const {
        return this->variables.size();
    }

    [[nodiscard]] auto names() const {
        return std::ranges::views::keys(this->variables);
    }
};

class ConstantRegistry {
  private:
    std::unordered_map<std::string, Value> constants;

  public:
    [[nodiscard]] static ConstantRegistry standard();

    std::expected<void, DuplicateNameError> add(std::string name, Value value) {
        if (this->constants.contains(name)) {
            return std::unexpected{DuplicateNameError{name, "constant"}};
        }
        this->constants.emplace(std::move(name), value);
        return std::expected<void, DuplicateNameError>{};
    }

    [[nodiscard]] std::optional<Value> find(const std::string& name) const {
        auto maybe = this->constants.find(name);
        if (maybe == this->constants.end()) { return std::nullopt; }
        return maybe->second;
    }

    [[nodiscard]] auto names() const {
        return std::ranges::views::keys(this->constants);
    }
};

class FunctionRegistry {
  private:
    std::unordered_map<std::string, NamedFunction> functions;

  public:
    [[nodiscard]] static FunctionRegistry standard();

    std::expected<void, DuplicateNameError>
    add(std::string name, std::uint32_t arity, NativeFn fn) {
        if (this->functions.contains(name)) {
            return std::unexpected{DuplicateNameError{name, "function"}};
        }
        auto f = NamedFunction{.name = name, .arity = arity, .call = std::move(fn)};
        this->functions.emplace(std::move(name), std::move(f));
        return std::expected<void, DuplicateNameError>{};
    }

    [[nodiscard]] const NamedFunction* find(const std::string& name) const {
        auto maybe = this->functions.find(name);
        if (maybe == this->functions.end()) { return nullptr; }
        return &maybe->second;
    }

    [[nodiscard]] auto names() const {
        return std::ranges::views::keys(this->functions);
    }
};

class Context {
  private:
    VariableRegistry variables_;
    ConstantRegistry constants_;
    FunctionRegistry functions_;

  public:
    Context(VariableRegistry vars, ConstantRegistry consts, FunctionRegistry fns);

    [[nodiscard]] static Context standard(std::vector<std::string> variables) {
        return Context{
            VariableRegistry{std::move(variables)},
            ConstantRegistry::standard(),
            FunctionRegistry::standard()
        };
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
        NodeIndex idx = this->nodes.size() - 1;
        this->idxs.push(idx);
        return idx;
    }

    NodeIndex pop() {
        if (this->idxs.empty()) { throw ParseError{"Tried to pop empty node stack"}; }
        NodeIndex idx = this->idxs.top();
        this->idxs.pop();
        return idx;
    }

    NodeIndex push_unary(UnaryOperation op) {
        NodeIndex child = this->idxs.top();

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
        NodeIndex right = this->pop();
        NodeIndex left = this->pop();
        return this->add_node(Binary{.op = op, .left = left, .right = right});
    }

    FunctionIndex add_function(NamedFunction fn) {
        // If the function already exists, reuse index
        if (auto it = std::ranges::find(this->functions, fn.name, &NamedFunction::name);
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
