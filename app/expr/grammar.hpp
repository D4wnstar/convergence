#pragma once

#include "ast.hpp"
#include "parser.hpp"
#include "utils.hpp"
#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <tao/pegtl/ascii.hpp>
#include <tao/pegtl/config.hpp>
#include <tao/pegtl/nothing.hpp>
#include <tao/pegtl/rules.hpp>
#include <utility>
#include <vector>

namespace conv::expr::grammar {

/*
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

namespace pegtl = TAO_PEGTL_NAMESPACE;

// NOLINTBEGIN(readability-identifier-naming): PEGTL convention is to use snake_case names
template <typename T>
struct token : pegtl::pad<T, pegtl::space, pegtl::space> {};

struct plus_sign : token<pegtl::one<'+'>> {};
struct minus_sign : token<pegtl::one<'-'>> {};
struct star_sign : token<pegtl::one<'*'>> {};
struct slash_sign : token<pegtl::one<'/'>> {};
struct caret_sign : token<pegtl::one<'^'>> {};
struct lparen : token<pegtl::one<'('>> {};
struct rparen : token<pegtl::one<')'>> {};
struct comma : token<pegtl::one<','>> {};

struct decimal : pegtl::seq<pegtl::one<'.'>, pegtl::plus<pegtl::digit>> {};
struct scientific
    : pegtl::
          seq<pegtl::one<'e', 'E'>, pegtl::opt<pegtl::one<'+', '-'>>, pegtl::plus<pegtl::digit>> {};
struct number : pegtl::seq<pegtl::plus<pegtl::digit>, pegtl::opt<decimal>, pegtl::opt<scientific>> {
}; // Creates Literal
struct identifier
    : pegtl::
          seq<pegtl::alpha, pegtl::star<pegtl::sor<pegtl::alpha, pegtl::digit, pegtl::one<'_'>>>> {
};
struct name : identifier {}; // Creates Literal or Variable
struct group;
struct expr;
struct call_head : pegtl::seq<identifier, lparen> {}; // Starts the arg count
struct fn_arg : pegtl::seq<expr> {};                  // Adds one arg
struct call : pegtl::seq<call_head, pegtl::opt<fn_arg, pegtl::star<comma, fn_arg>>, rparen> {
}; // Creates Call
struct number_token : token<number> {};
struct name_token : token<name> {};
struct primary : pegtl::sor<call, name_token, number_token, group> {};

struct power;
struct product;
struct pos_unary : pegtl::seq<plus_sign, power> {};  // Creates Unary(Pos)
struct neg_unary : pegtl::seq<minus_sign, power> {}; // Creates Unary(Neg)
struct atom : pegtl::sor<pos_unary, neg_unary, power> {};
struct add_tail : pegtl::seq<plus_sign, product> {};  // Creates Binary(Add)
struct sub_tail : pegtl::seq<minus_sign, product> {}; // Creates Binary(Sub)
struct mul_tail : pegtl::seq<star_sign, atom> {};     // Creates Binary(Mul)
struct div_tail : pegtl::seq<slash_sign, atom> {};    // Creates Binary(Div)
struct power_tail : pegtl::seq<caret_sign, atom> {};  // Creates Binary(Pow)

struct power : pegtl::seq<primary, pegtl::opt<power_tail>> {};
struct product : pegtl::seq<atom, pegtl::star<pegtl::sor<mul_tail, div_tail>>> {};
struct expr : pegtl::seq<product, pegtl::star<pegtl::sor<add_tail, sub_tail>>> {};
struct group : pegtl::seq<lparen, expr, rparen> {};
struct root : pegtl::must<token<expr>, pegtl::eof> {};

template <typename Rule>
struct actions : pegtl::nothing<Rule> {};
// NOLINTEND(readability-identifier-naming)

template <>
struct actions<number> {
    template <typename ActionInput>
    static void apply(const ActionInput& in, ParseState& state, const Context& /*ctx*/) {
        const double num = std::stod(in.string());
        state.add_node(Literal{num});
    }
};

template <>
struct actions<name> {
    template <typename ActionInput>
    static void apply(const ActionInput& in, ParseState& state, const Context& ctx) {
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

        throw std::runtime_error{"Variable or constant '" + name + "' is not known."};
    }
};

template <>
struct actions<call_head> {
    template <typename ActionInput>
    static void apply0(ParseState& state, const Context& /*ctx*/) {
        state.arg_count.push(0);
    }
};

template <>
struct actions<fn_arg> {
    template <typename ActionInput>
    static void apply0(ParseState& state, const Context& /*ctx*/) {
        state.arg_count.top() += 1;
    }
};

template <>
struct actions<call> {
    template <typename ActionInput>
    static void apply(const ActionInput& in, ParseState& state, const Context& ctx) {
        // Find function name by grabbing everything before the first "(" without whitespace
        const std::string fn_name = utils::trim(in.string().substr(0, in.string().find('(')));
        if (const auto* result = ctx.functions().find(fn_name)) {
            // Check that the number of args is right
            const auto fn = *result;
            const auto arg_count = state.arg_count.top();
            if (arg_count != fn.arity) {
                const auto argc = std::to_string(arg_count);
                const auto arity = std::to_string(fn.arity);
                throw std::runtime_error{
                    "Function '" + fn_name + "' received " + argc + " arguments; expected " + arity,
                };
            }
            state.arg_count.pop();

            // Add Call node and children
            const auto fn_idx = state.add_function(*result);
            auto children = std::vector<NodeIndex>{};
            for (std::size_t i = 0; i < fn.arity; i++) {
                children.push_back(state.idxs.top());
                state.idxs.pop();
            }
            std::ranges::reverse(children); // Children are popped in reverse order
            state.add_node(Call{.fn = fn_idx, .children = std::move(children)});
            return;
        }

        throw std::runtime_error{"Function '" + fn_name + "' is not known."};
    }
};

template <>
struct actions<pos_unary> {
    template <typename ActionInput>
    static void apply0(ParseState& state, const Context& /*ctx*/) {
        state.push_unary(UnaryOperation::Pos);
    }
};

template <>
struct actions<neg_unary> {
    template <typename ActionInput>
    static void apply0(ParseState& state, const Context& /*ctx*/) {
        state.push_unary(UnaryOperation::Neg);
    }
};

template <>
struct actions<add_tail> {
    template <typename ActionInput>
    static void apply0(ParseState& state, const Context& /*ctx*/) {
        state.push_binary(BinaryOperation::Add);
    }
};

template <>
struct actions<sub_tail> {
    template <typename ActionInput>
    static void apply0(ParseState& state, const Context& /*ctx*/) {
        state.push_binary(BinaryOperation::Sub);
    }
};

template <>
struct actions<mul_tail> {
    template <typename ActionInput>
    static void apply0(ParseState& state, const Context& /*ctx*/) {
        state.push_binary(BinaryOperation::Mul);
    }
};

template <>
struct actions<div_tail> {
    template <typename ActionInput>
    static void apply0(ParseState& state, const Context& /*ctx*/) {
        state.push_binary(BinaryOperation::Div);
    }
};

template <>
struct actions<power_tail> {
    template <typename ActionInput>
    static void apply0(ParseState& state, const Context& /*ctx*/) {
        state.push_binary(BinaryOperation::Pow);
    }
};

} // namespace conv::expr::grammar
