#include "parser.hpp"

#include <cctype>
#include <cstdlib>
#include <limits>
#include <stdexcept>

Parser::Parser(std::string input) : input_(std::move(input)), pos_(0) {}

std::string Parser::parse_identifier() {
    skip_ws();
    if (pos_ >= input_.size() ||
        !(std::isalpha(input_[pos_]) || input_[pos_] == '_')) {
        throw std::runtime_error("expected identifier");
    }
    std::size_t start = pos_;
    while (pos_ < input_.size() &&
           (std::isalnum(input_[pos_]) || input_[pos_] == '_')) {
        ++pos_;
    }
    return input_.substr(start, pos_ - start);
}

double Parser::parse_number() {
    skip_ws();
    const char *start = input_.c_str() + pos_;
    char *end = nullptr;
    double value = std::strtod(start, &end);
    if (end == start) {
        throw std::runtime_error("expected number");
    }
    pos_ = static_cast<std::size_t>(end - input_.c_str());
    return value;
}

std::size_t Parser::parse_unsigned() {
    skip_ws();
    const std::size_t start = pos_;
    while (pos_ < input_.size() &&
           std::isdigit(static_cast<unsigned char>(input_[pos_]))) {
        ++pos_;
    }
    // Reject "2.5", "1e3" and "12abc" here rather than leaving the tail
    // for the next parse call to trip over with a less helpful message.
    const bool followed_by_more =
        pos_ < input_.size() &&
        (input_[pos_] == '.' || input_[pos_] == '_' ||
         std::isalnum(static_cast<unsigned char>(input_[pos_])));
    if (pos_ == start || followed_by_more) {
        pos_ = start;
        throw std::runtime_error("expected non-negative integer");
    }

    constexpr std::size_t max = std::numeric_limits<std::size_t>::max();
    std::size_t value = 0;
    for (std::size_t i = start; i < pos_; ++i) {
        const auto digit = static_cast<std::size_t>(input_[i] - '0');
        if (value > (max - digit) / 10) {
            pos_ = start;
            throw std::runtime_error("integer is too large");
        }
        value = value * 10 + digit;
    }
    return value;
}

std::vector<double> Parser::parse_vector_literal() {
    const char close = open_literal("vector");
    std::vector<double> values;
    if (consume(close)) {
        return values;
    }
    values.push_back(parse_number());
    while (consume(',')) {
        values.push_back(parse_number());
    }
    expect(close, std::string("expected '") + close +
                      "' to end vector literal");
    return values;
}

std::vector<std::vector<double>> Parser::parse_matrix_literal() {
    const char close = open_literal("matrix");
    if (consume(close)) {
        throw std::runtime_error("matrix literal must contain rows");
    }
    std::vector<std::vector<double>> rows;
    rows.push_back(parse_vector_literal());
    if (rows.back().empty()) {
        throw std::runtime_error("matrix rows must not be empty");
    }
    while (consume(',')) {
        rows.push_back(parse_vector_literal());
        if (rows.back().empty()) {
            throw std::runtime_error("matrix rows must not be empty");
        }
    }
    expect(close, std::string("expected '") + close +
                      "' to end matrix literal");
    const std::size_t cols = rows.front().size();
    for (const auto &row : rows) {
        if (row.size() != cols) {
            throw std::runtime_error("all matrix rows must be same length");
        }
    }
    return rows;
}

bool Parser::consume(char c) {
    skip_ws();
    if (pos_ < input_.size() && input_[pos_] == c) {
        ++pos_;
        return true;
    }
    return false;
}

bool Parser::at_literal() { return peek('[') || peek('('); }

char Parser::open_literal(const std::string &what) {
    if (consume('[')) {
        return ']';
    }
    if (consume('(')) {
        return ')';
    }
    throw std::runtime_error("expected '[' or '(' to start " + what +
                             " literal");
}

bool Parser::peek(char c) {
    skip_ws();
    return pos_ < input_.size() && input_[pos_] == c;
}

void Parser::expect(char c, const std::string &msg) {
    if (!consume(c)) {
        throw std::runtime_error(msg);
    }
}

void Parser::expect_end() {
    skip_ws();
    if (pos_ != input_.size()) {
        throw std::runtime_error("unexpected trailing input");
    }
}

bool Parser::empty() {
    skip_ws();
    return pos_ >= input_.size();
}

void Parser::skip_ws() {
    while (pos_ < input_.size() &&
           std::isspace(static_cast<unsigned char>(input_[pos_]))) {
        ++pos_;
    }
}
