#pragma once

#include "ast.hpp"
#include "parser.hpp"
#include "utils.hpp"
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <string>
#include <tao/pegtl/ascii.hpp>
#include <tao/pegtl/config.hpp>
#include <tao/pegtl/nothing.hpp>
#include <tao/pegtl/rules.hpp>
#include <utility>
#include <vector>

namespace conv::expr::grammar {

/*
Example inputs:
2*x^2 + 3.2*(x + 2) - (4e-2*pi + sin(-x)^3)
2*x - (1 + x)
x^2 * (x+1)
(x + 1)^2
2^(x + 1)
-2 * x
-x * 2
-sin(x) * 2
2 * -x
x * -2

Grammar:
space        ::= ' ' / '\t' / '\n' ...
plus         ::= space* '+' space*
minus        ::= space* '-' space*
star         ::= space* '*' space*
slash        ::= space* '/' space*
caret        ::= space* '^' space*
lparen       ::= space* '(' space*
rparen       ::= space* ')' space*
comma        ::= space* ',' space*
sign         ::= space* ('+' / '-') space*
alpha        ::= 'a' / 'b' / ... / 'z' / 'A' / 'B' / ... / 'Z'
digit        ::= '0' / '1' / ... / '9'

decimal      ::= '.' digit+
scientific   ::= ('e' / 'E') sign? digit+
number       ::= digit+ decimal? scientific?
identifier   ::= alpha (alpha / digit / '_')*
name         ::= identifier
call         ::= identifier lparen (expr (comma expr)*)? rparen
primary      ::= call / name / number / group
number_token ::= space* number space*
name_token   ::= space* name space*

pos_unary    ::= plus power
minus_unary  ::= minus power
atom         ::= pos_unary / neg_unary / power
add_tail     ::= plus product
sub_tail     ::= minus product
mul_tail     ::= star atom
div_tail     ::= slash atom
power_tail   ::= caret atom

power        ::= primary (caret atom)?
product      ::= atom (mul_tail / div_tail)*
expr         ::= product (add_tail / sub_tail)*
group        ::= lparen expr rparen
root         ::= space* expr space* eof

Whitespace ignored everywhere except within number and identifier
*/

using namespace TAO_PEGTL_NAMESPACE;

template <typename T>
struct token : pad<T, space, space> {};

struct plus_sign : token<one<'+'>> {};
struct minus_sign : token<one<'-'>> {};
struct star_sign : token<one<'*'>> {};
struct slash_sign : token<one<'/'>> {};
struct caret_sign : token<one<'^'>> {};
struct lparen : token<one<'('>> {};
struct rparen : token<one<')'>> {};
struct comma : token<one<','>> {};

struct decimal : seq<one<'.'>, plus<digit>> {};
struct scientific : seq<one<'e', 'E'>, opt<one<'+', '-'>>, plus<digit>> {};
struct number : seq<plus<digit>, opt<decimal>, opt<scientific>> {}; // Creates Literal
struct indentifier : seq<alpha, star<sor<alpha, digit, one<'_'>>>> {};
struct name : identifier {}; // Creates Literal or Variable
struct group;
struct expr;
struct call_head : seq<identifier, lparen> {};                             // Starts the arg count
struct fn_arg : seq<expr> {};                                              // Adds one arg
struct call : seq<call_head, opt<fn_arg, star<comma, fn_arg>>, rparen> {}; // Creates Call
struct number_token : token<number> {};
struct name_token : token<name> {};
struct primary : sor<call, name_token, number_token, group> {};

struct power;
struct product;
struct pos_unary : seq<plus_sign, power> {};  // Creates Unary(Pos)
struct neg_unary : seq<minus_sign, power> {}; // Creates Unary(Neg)
struct atom : sor<pos_unary, neg_unary, power> {};
struct add_tail : seq<plus_sign, product> {};  // Creates Binary(Add)
struct sub_tail : seq<minus_sign, product> {}; // Creates Binary(Sub)
struct mul_tail : seq<star_sign, atom> {};     // Creates Binary(Mul)
struct div_tail : seq<slash_sign, atom> {};    // Creates Binary(Div)
struct power_tail : seq<caret_sign, atom> {};  // Creates Binary(Pow)

struct power : seq<primary, opt<power_tail>> {};
struct product : seq<atom, star<sor<mul_tail, div_tail>>> {};
struct expr : seq<product, star<sor<add_tail, sub_tail>>> {};
struct group : seq<lparen, expr, rparen> {};
struct root : must<token<expr>, eof> {};

template <typename Rule>
struct actions : nothing<Rule> {};

template <>
struct actions<number> {
    template <typename ActionInput>
    static void apply(const ActionInput& in, ParseState& state, const Context& ctx) {
        std::cout << "Running action for rule 'number' with input: '" << in.string() << "'\n";
        double num = std::stod(in.string());
        state.add_node(Literal{num});
    }
};

template <>
struct actions<name> {
    template <typename ActionInput>
    static void apply(const ActionInput& in, ParseState& state, const Context& ctx) {
        std::cout << "Running action for rule 'name' with input: '" << in.string() << "'\n";

        const std::string name{in.string()};

        // Check if it's a variable
        if (auto result = ctx.variables().find_slot_for(name)) {
            state.add_node(Variable{*result});
            return;
        }

        // Check if it's a constant
        if (auto result = ctx.constants().find(name)) {
            state.add_node(Literal{result.value()});
            return;
        }

        throw ParseError{
            "Name '" + name + "' is neither a variable nor a constant.",
        };
    }
};

template <>
struct actions<call_head> {
    template <typename ActionInput>
    static void apply(const ActionInput& in, ParseState& state, const Context& /*ctx*/) {
        std::cout << "Running action for rule 'call_head' with input: '" << in.string() << "'\n";
        state.arg_count.push(0);
    }
};

template <>
struct actions<fn_arg> {
    template <typename ActionInput>
    static void apply(const ActionInput& in, ParseState& state, const Context& /*ctx*/) {
        std::cout << "Running action for rule 'fn_arg' with input: '" << in.string() << "'\n";
        state.arg_count.top() += 1;
    }
};

template <>
struct actions<call> {
    template <typename ActionInput>
    static bool apply(const ActionInput& in, ParseState& state, const Context& ctx) {
        // Find function name by grabbing everything before the first "(" without whitespace
        const std::string fn_name = utils::trim(in.string().substr(0, in.string().find("(")));
        std::cout << "Running action for rule 'call' with input: '" << in.string()
                  << "' and function name '" << fn_name << "'\n";

        if (const auto* result = ctx.functions().find(fn_name)) {
            // Check that the number of args is right
            auto fn = *result;
            auto arg_count = state.arg_count.top();
            if (arg_count != fn.arity) {
                auto argc = std::to_string(arg_count);
                auto arity = std::to_string(fn.arity);
                throw ParseError{
                    "Function '" + fn_name + "' received " + argc + " arguments; expected " + arity,
                };
            }
            state.arg_count.pop();

            // Add Call node and children
            auto fn_idx = state.add_function(*result);
            auto children = std::vector<NodeIndex>{};
            for (std::size_t i = 0; i < fn.arity; i++) {
                children.push_back(state.idxs.top());
                state.idxs.pop();
            }
            std::ranges::reverse(children); // Children are popped in reverse order
            state.add_node(Call{.fn = fn_idx, .children = std::move(children)});
            return true;
        }

        return false; // Function not found, may be a value instead: roll back
    }
};

template <>
struct actions<pos_unary> {
    template <typename ActionInput>
    static void apply(const ActionInput& in, ParseState& state, const Context& ctx) {
        std::cout << "Running action for rule 'pos_unary' with input: '" << in.string() << "'\n";
        state.push_unary(UnaryOperation::Pos);
    }
};

template <>
struct actions<neg_unary> {
    template <typename ActionInput>
    static void apply(const ActionInput& in, ParseState& state, const Context& ctx) {
        std::cout << "Running action for rule 'neg_unary' with input: '" << in.string() << "'\n";
        state.push_unary(UnaryOperation::Neg);
    }
};

template <>
struct actions<add_tail> {
    template <typename ActionInput>
    static void apply(const ActionInput& in, ParseState& state, const Context& ctx) {
        std::cout << "Running action for rule 'add_tail' with input: '" << in.string() << "'\n";
        state.push_binary(BinaryOperation::Add);
    }
};

template <>
struct actions<sub_tail> {
    template <typename ActionInput>
    static void apply(const ActionInput& in, ParseState& state, const Context& ctx) {
        std::cout << "Running action for rule 'sub_tail' with input: '" << in.string() << "'\n";
        state.push_binary(BinaryOperation::Sub);
    }
};

template <>
struct actions<mul_tail> {
    template <typename ActionInput>
    static void apply(const ActionInput& in, ParseState& state, const Context& ctx) {
        std::cout << "Running action for rule 'mul_tail' with input: '" << in.string() << "'\n";
        state.push_binary(BinaryOperation::Mul);
    }
};

template <>
struct actions<div_tail> {
    template <typename ActionInput>
    static void apply(const ActionInput& in, ParseState& state, const Context& ctx) {
        std::cout << "Running action for rule 'div_tail' with input: '" << in.string() << "'\n";
        state.push_binary(BinaryOperation::Div);
    }
};

template <>
struct actions<power_tail> {
    template <typename ActionInput>
    static void apply(const ActionInput& in, ParseState& state, const Context& ctx) {
        std::cout << "Running action for rule 'power_tail' with input: '" << in.string() << "'\n";
        state.push_binary(BinaryOperation::Pow);
    }
};

} // namespace conv::expr::grammar
