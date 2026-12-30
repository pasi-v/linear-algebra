#include "script.hpp"

#include "evaluator.hpp"

#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <system_error>

bool run_script(std::istream &in,
                const std::string &name,
                std::unordered_map<std::string, Value> &symbols,
                std::ostream &out,
                std::ostream &err) {
    std::size_t line_number = 0;
    for (std::string line; std::getline(in, line);) {
        ++line_number;
        try {
            if (!evaluate_line(line, symbols, out)) {
                return true;
            }
        } catch (const std::exception &e) {
            // Results so far come before the error when both share a terminal.
            out.flush();
            err << name << ":" << line_number << ": error: " << e.what()
                << "\n";
            return false;
        }
    }
    return true;
}

bool run_script_file(const std::string &path,
                     std::unordered_map<std::string, Value> &symbols,
                     std::ostream &out,
                     std::ostream &err) {
    // Opening a directory can succeed and then read as an empty script.
    std::error_code ec;
    if (std::filesystem::is_directory(path, ec)) {
        err << path << ": error: is a directory\n";
        return false;
    }
    std::ifstream file(path);
    if (!file) {
        err << path << ": error: cannot open file\n";
        return false;
    }
    return run_script(file, path, symbols, out, err);
}
