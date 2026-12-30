#include "doctest/doctest.h"

#include "helpers.hpp"
#include "script.hpp"

#include <sstream>
#include <string>
#include <unordered_map>

namespace {
struct ScriptResult {
    bool ok;
    std::string out;
    std::string err;
};

ScriptResult run_text(const std::string &text,
                      std::unordered_map<std::string, Value> &symbols) {
    std::istringstream in(text);
    std::ostringstream out;
    std::ostringstream err;
    bool ok = run_script(in, "test.la", symbols, out, err);
    return {ok, out.str(), err.str()};
}
} // namespace

TEST_CASE("a script runs all its lines with shared symbols") {
    std::unordered_map<std::string, Value> symbols;
    auto result = run_text("# scale a vector\n"
                           "mat A = ((2, 0), (0, 4))\n"
                           "\n"
                           "vec x = (1, 1)\n"
                           "x = mul A x\n"
                           "x",
                           symbols);
    CHECK(result.ok);
    CHECK(result.err.empty());
    CHECK(result.out == "[ 2, 4 ]\n");
}

TEST_CASE("a script stops at its first error") {
    std::unordered_map<std::string, Value> symbols;
    // Comments and blank lines count towards the reported line number.
    auto result = run_text("# comment\n"
                           "\n"
                           "vec x = (1, 2)\n"
                           "x\n"
                           "x = mul B x\n"
                           "vec y = (3, 4)\n"
                           "y\n",
                           symbols);
    CHECK_FALSE(result.ok);
    CHECK(result.out == "[ 1, 2 ]\n");
    CHECK(result.err == "test.la:5: error: unknown symbol: B\n");
    CHECK(symbols.count("y") == 0);
}

TEST_CASE("quit ends a script successfully") {
    std::unordered_map<std::string, Value> symbols;
    auto result = run_text("quit\nnonsense\n", symbols);
    CHECK(result.ok);
    CHECK(result.out.empty());
    CHECK(result.err.empty());
}

TEST_CASE("a script file that cannot be read is an error") {
    std::unordered_map<std::string, Value> symbols;
    std::ostringstream out;
    std::ostringstream err;

    SUBCASE("missing file") {
        CHECK_FALSE(run_script_file("no/such/file.la", symbols, out, err));
        CHECK(err.str() == "no/such/file.la: error: cannot open file\n");
    }

    SUBCASE("directory") {
        CHECK_FALSE(run_script_file(".", symbols, out, err));
        CHECK(err.str() == ".: error: is a directory\n");
    }
}
