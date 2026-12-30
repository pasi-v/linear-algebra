#include "script.hpp"

#include "evaluator.hpp"
#include "parser.hpp"

#include <cctype>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <system_error>
#include <utility>
#include <vector>

namespace {
using Symbols = std::unordered_map<std::string, Value>;

// An error together with the line it belongs to. Inside a repeat block that
// is not the line read last.
class LineError : public std::runtime_error {
  public:
    LineError(std::size_t line_number, const std::string &message)
        : std::runtime_error(message), line_number_(line_number) {}
    std::size_t line_number() const { return line_number_; }

  private:
    std::size_t line_number_;
};

// One line, or a whole `repeat <n> ... end` block with its nested blocks.
struct Statement {
    std::size_t line_number;
    std::string text;
    std::optional<std::size_t> repeat_count; // set only for a repeat block
    std::vector<Statement> body;
};

// Where lines come from. Prompts are written only if prompts is set.
struct Source {
    std::istream &in;
    std::ostream *prompts;
    std::size_t line_number = 0;
};

// Whether the line is the command `word`. `word = ...` is not: that is an
// assignment, left for the evaluator to refuse.
bool is_command(const std::string &line, const std::string &word) {
    std::size_t start = 0;
    while (start < line.size() &&
           std::isspace(static_cast<unsigned char>(line[start]))) {
        ++start;
    }
    if (line.compare(start, word.size(), word) != 0) {
        return false;
    }
    Parser p(line);
    return p.parse_identifier() == word && !p.peek('=');
}

std::size_t parse_repeat_count(const std::string &line) {
    Parser p(line);
    p.parse_identifier(); // repeat
    const std::size_t count = p.parse_unsigned();
    p.expect_end();
    return count;
}

// Read the next statement, or nothing at the end of the input. A block is
// read up to its matching end before any of it runs.
std::optional<Statement> read_statement(Source &source, bool in_block) {
    if (source.prompts) {
        *source.prompts << (in_block ? "... " : "> ") << std::flush;
    }
    std::string line;
    if (!std::getline(source.in, line)) {
        return std::nullopt;
    }
    ++source.line_number;

    Statement statement{source.line_number, line, std::nullopt, {}};
    if (!is_command(line, "repeat")) {
        return statement;
    }
    try {
        statement.repeat_count = parse_repeat_count(line);
    } catch (const std::exception &e) {
        throw LineError(statement.line_number,
                        std::string("repeat: ") + e.what());
    }
    while (std::optional<Statement> next = read_statement(source, true)) {
        if (is_command(next->text, "end")) {
            try {
                Parser p(next->text);
                p.parse_identifier(); // end
                p.expect_end();
            } catch (const std::exception &e) {
                throw LineError(next->line_number,
                                std::string("end: ") + e.what());
            }
            return statement;
        }
        statement.body.push_back(std::move(*next));
    }
    throw LineError(statement.line_number, "repeat without a matching end");
}

// Returns false on quit, like evaluate_line.
bool run_statement(const Statement &statement,
                   Symbols &symbols,
                   std::ostream &out) {
    if (!statement.repeat_count) {
        try {
            return evaluate_line(statement.text, symbols, out);
        } catch (const std::exception &e) {
            throw LineError(statement.line_number, e.what());
        }
    }
    for (std::size_t i = 0; i < *statement.repeat_count; ++i) {
        for (const Statement &inner : statement.body) {
            if (!run_statement(inner, symbols, out)) {
                return false;
            }
        }
    }
    return true;
}
} // namespace

bool run_script(std::istream &in,
                const std::string &name,
                std::unordered_map<std::string, Value> &symbols,
                std::ostream &out,
                std::ostream &err) {
    Source source{in, nullptr};
    try {
        while (auto statement = read_statement(source, false)) {
            if (!run_statement(*statement, symbols, out)) {
                break;
            }
        }
        return true;
    } catch (const LineError &e) {
        // Results so far come before the error when both share a terminal.
        out.flush();
        err << name << ":" << e.line_number() << ": error: " << e.what()
            << "\n";
        return false;
    }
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

void run_prompt(std::istream &in,
                std::unordered_map<std::string, Value> &symbols,
                std::ostream &out,
                std::ostream &err) {
    Source source{in, &out};
    for (;;) {
        try {
            auto statement = read_statement(source, false);
            if (!statement || !run_statement(*statement, symbols, out)) {
                return;
            }
        } catch (const LineError &e) {
            out.flush();
            err << "error: " << e.what() << "\n";
        }
    }
}
