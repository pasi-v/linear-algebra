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

TEST_CASE("repeat runs its block the given number of times") {
    std::unordered_map<std::string, Value> symbols;
    REQUIRE(run_text("mat A = ((2, 0), (0, 3))\nvec x = (1, 1)\n", symbols).ok);

    SUBCASE("state carries over between iterations") {
        auto result = run_text("repeat 3\n"
                               "    # comments and blank lines are fine\n"
                               "\n"
                               "    x = mul A x\n"
                               "end\n"
                               "x\n",
                               symbols);
        CHECK(result.ok);
        CHECK(result.err.empty());
        CHECK(result.out == "[ 8, 27 ]\n");
    }

    SUBCASE("nested blocks multiply") {
        auto result = run_text("repeat 2\n"
                               "  repeat 2\n"
                               "    x = mul A x\n"
                               "  end\n"
                               "  x\n"
                               "end\n",
                               symbols);
        CHECK(result.ok);
        CHECK(result.out == "[ 4, 9 ]\n[ 16, 81 ]\n");
    }

    SUBCASE("zero times runs nothing") {
        auto result = run_text("repeat 0\nx\nend\n", symbols);
        CHECK(result.ok);
        CHECK(result.out.empty());
    }

    SUBCASE("quit inside a block ends the script") {
        auto result = run_text("repeat 3\nx\nquit\nend\nx\n", symbols);
        CHECK(result.ok);
        CHECK(result.out == "[ 1, 1 ]\n");
    }
}

TEST_CASE("errors in and around repeat blocks name the right line") {
    std::unordered_map<std::string, Value> symbols;

    SUBCASE("a failing line inside a block") {
        auto result = run_text("vec x = (1, 2)\n"
                               "repeat 3\n"
                               "x\n"
                               "x = mul B x\n"
                               "end\n"
                               "x\n",
                               symbols);
        CHECK_FALSE(result.ok);
        CHECK(result.out == "[ 1, 2 ]\n");
        CHECK(result.err == "test.la:4: error: unknown symbol: B\n");
    }

    SUBCASE("a missing end is reported at its repeat, before running") {
        auto result = run_text("vec x = (1, 2)\nrepeat 2\nx\n", symbols);
        CHECK_FALSE(result.ok);
        CHECK(result.out.empty());
        CHECK(result.err ==
              "test.la:2: error: repeat without a matching end\n");
    }

    SUBCASE("a stray end") {
        auto result = run_text("\nend\n", symbols);
        CHECK_FALSE(result.ok);
        CHECK(result.err ==
              "test.la:2: error: end without a matching repeat\n");
    }

    SUBCASE("malformed counts and trailing input") {
        for (const std::string text :
             {"repeat\nend\n", "repeat -1\nend\n", "repeat 2.5\nend\n",
              "repeat n\nend\n", "repeat 2 3\nend\n"}) {
            CAPTURE(text);
            auto result = run_text(text, symbols);
            CHECK_FALSE(result.ok);
            CHECK(contains(result.err, "test.la:1: error: repeat: "));
        }
        auto result = run_text("repeat 2\nend 2\n", symbols);
        CHECK_FALSE(result.ok);
        CHECK(contains(result.err, "test.la:2: error: end: "));
    }
}

TEST_CASE("repeat and end are reserved, but only as whole words") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(contains(run_text("vec end = (1, 2)\n", symbols).err,
                   "end is a command and cannot be a name"));
    CHECK(contains(run_text("vec x = (1, 2)\nrepeat = x\n", symbols).err,
                   "repeat is a command and cannot be a name"));

    auto result = run_text("vec endpoint = (1, 2)\n"
                           "repeated = endpoint\n"
                           "repeated\n"
                           "endpoint\n",
                           symbols);
    CHECK(result.ok);
    CHECK(result.out == "[ 1, 2 ]\n[ 1, 2 ]\n");
}

TEST_CASE("the prompt continues after errors and marks block lines") {
    std::unordered_map<std::string, Value> symbols;
    std::istringstream in("oops\n"
                          "vec x = (1, 2)\n"
                          "repeat 2\n"
                          "x\n"
                          "end\n"
                          "repeat 5\n"
                          "x = mul B x\n"
                          "end\n"
                          "quit\n"
                          "x\n");
    std::ostringstream out;
    std::ostringstream err;
    run_prompt(in, symbols, out, err);
    CHECK(out.str() == "> > > ... ... [ 1, 2 ]\n[ 1, 2 ]\n> ... ... > ");
    // The failing block is abandoned: one error, not five.
    CHECK(err.str() == "error: unknown command or name: oops\n"
                       "error: unknown symbol: B\n");
}
