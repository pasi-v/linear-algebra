#ifndef LA_CALC_EVALUATOR_HPP
#define LA_CALC_EVALUATOR_HPP

#include "value.hpp"

#include <ostream>
#include <string>
#include <unordered_map>

/**
 * @brief Evaluate a single line, letting errors propagate as exceptions.
 * @param line the input line to evaluate.
 * @param symbols the mutable symbol table.
 * @param out output stream for results.
 * @return false to signal exit, true to continue.
 * @throws std::exception (a subclass) if the line is invalid or fails.
 */
bool evaluate_line(const std::string &line,
                   std::unordered_map<std::string, Value> &symbols,
                   std::ostream &out);

/**
 * @brief Execute a single REPL line, reporting any error to err.
 * @param line the input line to execute.
 * @param symbols the mutable symbol table.
 * @param out output stream for results.
 * @param err error stream for diagnostics.
 * @return false to signal exit, true to continue.
 */
bool execute_line(const std::string &line,
                  std::unordered_map<std::string, Value> &symbols,
                  std::ostream &out,
                  std::ostream &err);

#endif
