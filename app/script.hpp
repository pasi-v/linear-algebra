#ifndef LA_CALC_SCRIPT_HPP
#define LA_CALC_SCRIPT_HPP

#include "value.hpp"

#include <istream>
#include <ostream>
#include <string>
#include <unordered_map>

/**
 * @brief Run every line of a script, stopping at the first error.
 *
 * The error is reported as `<name>:<line number>: error: <message>`. Unlike
 * at the prompt, going on would compute with stale or missing values.
 * @param in the script text.
 * @param name what to call the script in error messages.
 * @param symbols the mutable symbol table.
 * @param out output stream for results.
 * @param err error stream for diagnostics.
 * @return true if the script reached its end or a quit, false on an error.
 */
bool run_script(std::istream &in,
                const std::string &name,
                std::unordered_map<std::string, Value> &symbols,
                std::ostream &out,
                std::ostream &err);

/**
 * @brief Open the file at path and run it with run_script.
 * @return false if the file cannot be read or the script fails.
 */
bool run_script_file(const std::string &path,
                     std::unordered_map<std::string, Value> &symbols,
                     std::ostream &out,
                     std::ostream &err);

#endif
