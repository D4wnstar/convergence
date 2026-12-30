#include "parser.hpp"
#include "doctest.h"
#include <numbers>
#include <string>
#include <vector>

using namespace conv;

namespace {

auto parse(const std::string& expr, const std::vector<std::string>& vars = {}) {
    const auto ctx = expr::Context::standard(vars);
    return expr::parse(expr, *ctx);
}

} // namespace

TEST_CASE("parser parses numbers") {
    CHECK(parse("1").has_value());
    CHECK(parse("1.2").has_value());
    CHECK(parse("1e3").has_value());
    CHECK(parse("1E3").has_value());
    CHECK(parse("1e+3").has_value());
    CHECK(parse("1e-3").has_value());
    CHECK(parse("1.2e3").has_value());
    CHECK(parse("1.2e+3").has_value());
    CHECK(parse("1.2e-3").has_value());
}

TEST_CASE("parser accepts only valid identifiers") {
    // Valid
    CHECK(parse("x", {"x"}).has_value());
    CHECK(parse("xyz", {"xyz"}).has_value());
    CHECK(parse("pi").has_value());
    CHECK(parse("sin(x)", {"x"}).has_value());
    CHECK(parse("x0", {"x0"}).has_value());
    CHECK(parse("x_0", {"x_0"}).has_value());
    CHECK(parse("x_y", {"x_y"}).has_value());
    // Invalid (can't start with digit or underscore)
    CHECK(!parse("_", {"_"}).has_value());
    CHECK(!parse("_x", {"_x"}).has_value());
    CHECK(!parse("1x", {"1x"}).has_value());
}

TEST_CASE("parser parses unary operators") {
    CHECK(parse("+1").has_value());
    CHECK(parse("-1").has_value());
    CHECK(parse("+x", {"x"}).has_value());
    CHECK(parse("-x", {"x"}).has_value());
}

TEST_CASE("parser parses add/sub") {
    CHECK(parse("1 + 2 - 3").has_value());
}

TEST_CASE("parser parses mul/div") {
    CHECK(parse("1 * 2 / 3").has_value());
}

TEST_CASE("parser parses power") {
    CHECK(parse("1^2").has_value());
}

TEST_CASE("parser has correct operator precedence") {
    // Power -> Mul/Div -> Sub/Add
    CHECK(parse("1+2-3*4/5^6")->eval() == doctest::Approx(2.999).epsilon(0.001));
}

TEST_CASE("parser respects parentheses") {
    CHECK(parse("2 * (3 + 3)")->eval() == doctest::Approx(12.0).epsilon(1e-9));
}

TEST_CASE("parser properly substitutes values in variables") {
    CHECK(parse("x", {"x"})->eval(1.0) == doctest::Approx(1.0).epsilon(1e-9));
    CHECK(parse("2 * x", {"x"})->eval(2.0) == doctest::Approx(4.0).epsilon(1e-9));
    CHECK(parse("x * x", {"x"})->eval(2.0) == doctest::Approx(4.0).epsilon(1e-9));
    CHECK(parse("x * y", {"x", "y"})->eval(2.0, 3.0) == doctest::Approx(6.0).epsilon(1e-9));
}

TEST_CASE("parser properly uses constants") {
    CHECK(parse("2 * pi")->eval() == doctest::Approx(2 * std::numbers::pi).epsilon(1e-9));
}

TEST_CASE("parser properly uses functions") {
    CHECK(parse("sin(0)")->eval() == 0.0);
    CHECK(parse("sin(x)", {"x"})->eval(std::numbers::pi / 2.0) == 1.0);
}

TEST_CASE("parser works properly on ambiguous cases") {
    // Power has precedence over unary operators: -x^2 = -(x^2)
    CHECK(parse("-x^2", {"x"})->eval(2.0) == doctest::Approx(-4.0).epsilon(1e-9));
    // Unary operators in the exponent do not require parentheses: x^-2 = x^(-2)
    CHECK(parse("x^-2", {"x"})->eval(2.0) == doctest::Approx(0.25).epsilon(1e-9));
    // Binary operators in the exponent do require parentheses: x^2*3 = (x^2)*3
    CHECK(parse("x^2*3", {"x"})->eval(2.0) == doctest::Approx(12.0).epsilon(1e-9));
    // Power in right-associative: x^2^3 = x^(2^3)
    CHECK(parse("x^2^3", {"x"})->eval(2.0) == doctest::Approx(256.0).epsilon(1e-9));
    // Whitespace is ignored outside of variable/constant/function names
    auto horrible = parse("  x   + 2 -   (  4 *5)    +   sin    ( x  /  2  )    ", {"x"});
    auto compact = parse("x+2-(4*5)+sin(x/2)", {"x"});
    // In theory these ^^^ should be bit-for-bit identical since the ASTs should be identical
    CHECK(horrible->eval(2.0) == compact->eval(2.0));
}

TEST_CASE("parser rejects split names and/or missing operators") {
    // Missing operators will cause an error
    CHECK(parse("x*y", {"x", "y"}).has_value());
    CHECK(!parse("x y", {"x", "y"}).has_value());
    // Splitting a number will cause an error
    CHECK(parse("1e3").has_value());
    CHECK(!parse("1 e3").has_value());
    CHECK(parse("1.2").has_value());
    CHECK(!parse("1 .2").has_value());
    // Likewise for names
    CHECK(parse("pi").has_value());
    CHECK(!parse("p i").has_value());
    CHECK(parse("sin(0)").has_value());
    CHECK(!parse("s in(0)").has_value());
}
