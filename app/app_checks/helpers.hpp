#ifndef LA_CALC_APP_CHECKS_HELPERS_HPP
#define LA_CALC_APP_CHECKS_HELPERS_HPP

#include "evaluator.hpp"

#include <exception>
#include <sstream>
#include <string>
#include <unordered_map>

struct EvalResult {
    bool keep_running;
    std::string out;
    std::string err;
};

inline EvalResult run_line(const std::string &line,
                           std::unordered_map<std::string, Value> &symbols) {
    std::ostringstream out;
    std::ostringstream err;
    bool keep_running = true;
    try {
        keep_running = evaluate_line(line, symbols, out);
    } catch (const std::exception &e) {
        err << "error: " << e.what() << "\n";
    }
    return {keep_running, out.str(), err.str()};
}

inline bool contains(const std::string &a, const std::string &b) {
    return a.find(b) != std::string::npos;
}

#endif
