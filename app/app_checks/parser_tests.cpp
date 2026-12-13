#include "doctest/doctest.h"

#include "parser.hpp"

#include <stdexcept>

TEST_CASE("parse_identifier consumes valid tokens") {
    Parser p("alpha_1 rest");
    CHECK(p.parse_identifier() == "alpha_1");
}

TEST_CASE("parse_number handles integers and floats") {
    Parser p("3.14 2");
    CHECK(p.parse_number() == doctest::Approx(3.14));
    CHECK(p.parse_number() == doctest::Approx(2.0));
}

TEST_CASE("parse_vector_literal parses bracketed lists") {
    Parser p("[1, 2, 3]");
    auto v = p.parse_vector_literal();
    REQUIRE(v.size() == 3);
    CHECK(v[0] == doctest::Approx(1.0));
    CHECK(v[1] == doctest::Approx(2.0));
    CHECK(v[2] == doctest::Approx(3.0));
}

TEST_CASE("parse_matrix_literal parses rows") {
    Parser p("[[1,2],[3,4]]");
    auto m = p.parse_matrix_literal();
    REQUIRE(m.size() == 2);
    REQUIRE(m[0].size() == 2);
    REQUIRE(m[1].size() == 2);
    CHECK(m[0][0] == doctest::Approx(1.0));
    CHECK(m[1][1] == doctest::Approx(4.0));
}

TEST_CASE("parse_unsigned parses non-negative integers") {
    Parser p("0 42");
    CHECK(p.parse_unsigned() == 0);
    CHECK(p.parse_unsigned() == 42);
}

TEST_CASE("parse_unsigned rejects what is not a non-negative integer") {
    CHECK_THROWS_AS(Parser("-1").parse_unsigned(), std::runtime_error);
    CHECK_THROWS_AS(Parser("2.5").parse_unsigned(), std::runtime_error);
    CHECK_THROWS_AS(Parser("1e3").parse_unsigned(), std::runtime_error);
    CHECK_THROWS_AS(Parser("abc").parse_unsigned(), std::runtime_error);
    CHECK_THROWS_AS(Parser("").parse_unsigned(), std::runtime_error);
    CHECK_THROWS_AS(Parser("99999999999999999999999").parse_unsigned(),
                    std::runtime_error);
}

TEST_CASE("peek looks at the next character without consuming it") {
    Parser p("  [1]");
    CHECK(p.peek('['));
    CHECK_FALSE(p.peek(']'));
    CHECK(p.consume('['));
}
