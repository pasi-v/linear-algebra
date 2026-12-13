#ifndef LA_CALC_PARSER_HPP
#define LA_CALC_PARSER_HPP

#include <cstddef>
#include <string>
#include <vector>

/** @brief Minimal parser for the REPL command language. */
class Parser {
  public:
    /**
     * @brief Construct a parser over a single input line.
     * @param input the line to parse.
     */
    explicit Parser(std::string input);

    /**
     * @brief Parse an identifier token ([A-Za-z_][A-Za-z0-9_]*).
     * @return the identifier.
     * @throws std::runtime_error if no identifier is present.
     */
    std::string parse_identifier();
    /**
     * @brief Parse a floating-point number.
     * @return the parsed value.
     * @throws std::runtime_error if no number is present.
     */
    double parse_number();
    /**
     * @brief Parse a non-negative integer, such as a count or an index.
     * @return the parsed value.
     * @throws std::runtime_error if no non-negative integer is present (a
     * sign, decimal point or exponent is rejected), or it does not fit in
     * std::size_t.
     */
    std::size_t parse_unsigned();

    /**
     * @brief Parse a vector literal like [1, 2, 3] or (1, 2, 3).
     * @return the parsed elements.
     * @throws std::runtime_error if the literal is malformed, including a
     * closing bracket that does not match the opening one.
     */
    std::vector<double> parse_vector_literal();
    /**
     * @brief Parse a matrix literal like [[1,2],[3,4]] or ((1,2),(3,4)).
     *
     * Each bracket pair is matched on its own, so [(1,2),(3,4)] is accepted.
     *
     * @return the parsed rows.
     * @throws std::runtime_error if the literal is malformed.
     */
    std::vector<std::vector<double>> parse_matrix_literal();
    /**
     * @brief Check whether a vector or matrix literal follows, skipping
     * leading whitespace but consuming nothing else.
     * @return true if the next character is '[' or '(', false otherwise.
     */
    bool at_literal();

    /**
     * @brief Consume a character if present, skipping leading whitespace.
     * @param c the character to consume.
     * @return true if the character was consumed, false otherwise.
     */
    bool consume(char c);
    /**
     * @brief Check whether the next character is c, skipping leading
     * whitespace but consuming nothing else.
     * @param c the character to look for.
     * @return true if the next character is c, false otherwise.
     */
    bool peek(char c);
    /**
     * @brief Require a character, or throw with the provided message.
     * @param c the character to require.
     * @param msg the error message if the character is missing.
     * @throws std::runtime_error if the character is missing.
     */
    void expect(char c, const std::string &msg);
    /**
     * @brief Require end-of-input after skipping whitespace.
     * @throws std::runtime_error if non-whitespace input remains.
     */
    void expect_end();
    /**
     * @brief Check whether the remaining input is empty (after whitespace).
     * @return true if no input remains, false otherwise.
     */
    bool empty();

  private:
    /** @brief Advance past whitespace. */
    void skip_ws();
    /**
     * @brief Consume the '[' or '(' that opens a literal.
     * @param what the kind of literal, for the error message.
     * @return the closing character that matches it: ']' or ')'.
     * @throws std::runtime_error if neither opening character is present.
     */
    char open_literal(const std::string &what);

    std::string input_;
    std::size_t pos_;
};

#endif
