#include "doctest/doctest.h"

#include "helpers.hpp"

TEST_CASE("assignment stores a command's result instead of printing it") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat A = ((0, 1, 1, 1), (1, 0, 1, 1), (1, 1, 0, 1), "
                   "(1, 1, 1, 0))",
                   symbols)
              .err.empty());
    CHECK(run_line("vec x = [4, 2, 1, 1]", symbols).err.empty());

    SUBCASE("matrix times vector stores a vector") {
        auto result = run_line("b = mul A x", symbols);
        CHECK(result.err.empty());
        CHECK(result.out.empty());

        REQUIRE(symbols.count("b") == 1);
        CHECK(symbols.at("b").is_vector());
        CHECK(run_line("print b", symbols).out == "[ 4, 6, 7, 7 ]\n");
    }

    SUBCASE("matrix times matrix stores a matrix") {
        CHECK(run_line("mat B = [[1, 2], [3, 4]]", symbols).err.empty());

        CHECK(run_line("C = mul B B", symbols).err.empty());
        REQUIRE(symbols.count("C") == 1);
        CHECK(symbols.at("C").is_matrix());
        CHECK(run_line("print C", symbols).out ==
              "[ [ 7, 10 ]\n[ 15, 22 ] ]\n");
    }

    SUBCASE("rref and inv store matrices") {
        CHECK(run_line("mat M = [[2, 1], [1, 1]]", symbols).err.empty());

        CHECK(run_line("R = rref M", symbols).err.empty());
        CHECK(run_line("print R", symbols).out == "[ [ 1, 0 ]\n[ 0, 1 ] ]\n");

        CHECK(run_line("Minv = inv M", symbols).err.empty());
        CHECK(run_line("print Minv", symbols).out ==
              "[ [ 1, -1 ]\n[ -1, 2 ] ]\n");
    }

    SUBCASE("a stored result works as an operand") {
        CHECK(run_line("b = mul A x", symbols).err.empty());

        CHECK(run_line("dot b x", symbols).out == "42\n");
    }

    SUBCASE("whitespace around '=' is optional") {
        CHECK(run_line("b=mul A x", symbols).err.empty());
        CHECK(run_line("print b", symbols).out == "[ 4, 6, 7, 7 ]\n");
    }
}

TEST_CASE("assignment chains: walks of length k in a graph") {
    std::unordered_map<std::string, Value> symbols;
    // Path 0 - 1 - 2
    CHECK(run_line("graph g 3", symbols).err.empty());
    CHECK(run_line("edge g 0 1", symbols).err.empty());
    CHECK(run_line("edge g 1 2", symbols).err.empty());

    CHECK(run_line("A = adj g", symbols).err.empty());
    CHECK(run_line("A2 = mul A A", symbols).err.empty());
    CHECK(run_line("A3 = mul A2 A", symbols).err.empty());

    // (A^3)_ij counts the walks of length 3 from i to j
    CHECK(run_line("print A3", symbols).out ==
          "[ [ 0, 2, 0 ]\n[ 2, 0, 2 ]\n[ 0, 2, 0 ] ]\n");
}

TEST_CASE("assignment can overwrite an operand of its own right-hand side") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat A = [[1, 1], [0, 1]]", symbols).err.empty());

    CHECK(run_line("A = mul A A", symbols).err.empty());
    CHECK(run_line("print A", symbols).out == "[ [ 1, 2 ]\n[ 0, 1 ] ]\n");
}

TEST_CASE("a failed right-hand side stores nothing") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat A = [[1, 2], [3, 4]]", symbols).err.empty());
    CHECK(run_line("vec b = [1, 1]", symbols).err.empty());
    CHECK(run_line("vec z = [1, 2, 3]", symbols).err.empty());

    SUBCASE("an existing target keeps its old value") {
        auto result = run_line("b = mul A z", symbols);
        CHECK(result.out.empty());
        CHECK(contains(result.err, "must match"));

        CHECK(run_line("print b", symbols).out == "[ 1, 1 ]\n");
    }

    SUBCASE("a new target is not created") {
        CHECK_FALSE(run_line("c = mul A z", symbols).err.empty());
        CHECK(symbols.count("c") == 0);
    }

    SUBCASE("a singular matrix has no inverse to store") {
        CHECK(run_line("mat S = [[1, 2], [2, 4]]", symbols).err.empty());

        auto result = run_line("Sinv = inv S", symbols);
        CHECK(contains(result.err, "inv: S is not invertible"));
        CHECK(symbols.count("Sinv") == 0);
    }
}

TEST_CASE("assigning a name copies its value") {
    std::unordered_map<std::string, Value> symbols;

    SUBCASE("vector") {
        CHECK(run_line("vec x = [1, 2, 3]", symbols).err.empty());

        CHECK(run_line("y = x", symbols).err.empty());
        CHECK(run_line("print y", symbols).out == "[ 1, 2, 3 ]\n");
    }

    SUBCASE("a copied graph is independent of the original") {
        CHECK(run_line("graph g 2", symbols).err.empty());

        CHECK(run_line("h = g", symbols).err.empty());
        CHECK(run_line("edge h 0 1", symbols).err.empty());

        CHECK(run_line("print g", symbols).out ==
              "undirected graph, 2 vertices\n[ [ 0, 0 ]\n[ 0, 0 ] ]\n");
        CHECK(run_line("print h", symbols).out ==
              "undirected graph, 2 vertices\n[ [ 0, 1 ]\n[ 1, 0 ] ]\n");
    }

    SUBCASE("rejects an unknown name") {
        CHECK(contains(run_line("y = q", symbols).err,
                       "unknown command or name: q"));
        CHECK(symbols.count("y") == 0);
    }
}

TEST_CASE("assignment rejects commands that produce no storable value") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat A = [[1, 0], [0, 1]]", symbols).err.empty());
    CHECK(run_line("vec x = [1, 2]", symbols).err.empty());

    SUBCASE("numbers") {
        auto result = run_line("d = det A", symbols);
        CHECK(result.out.empty());
        CHECK(contains(result.err, "det produces a number"));

        CHECK(contains(run_line("s = dot x x", symbols).err,
                       "dot produces a number"));
        CHECK(symbols.count("d") == 0);
        CHECK(symbols.count("s") == 0);
    }

    SUBCASE("solution sets") {
        CHECK(contains(run_line("t = solve A x", symbols).err,
                       "solve produces a solution set"));
        CHECK(symbols.count("t") == 0);
    }

    SUBCASE("reports and definitions") {
        CHECK(contains(run_line("u = lin_indep x", symbols).err,
                       "lin_indep produces no value to store"));
        CHECK(contains(run_line("u = print x", symbols).err,
                       "print produces no value to store"));
        CHECK(contains(run_line("u = vec y = [1]", symbols).err,
                       "vec produces no value to store"));
        CHECK(symbols.count("u") == 0);
        CHECK(symbols.count("y") == 0);
    }
}

TEST_CASE("assignment rejects malformed right-hand sides") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat A = [[1, 0], [0, 1]]", symbols).err.empty());

    SUBCASE("a literal needs vec or mat") {
        CHECK(contains(run_line("x = (1, 2, 3)", symbols).err,
                       "use vec or mat to define a literal"));
        CHECK(symbols.count("x") == 0);
    }

    SUBCASE("an unknown command") {
        CHECK(contains(run_line("b = foo A A", symbols).err,
                       "unknown command or name: foo"));
    }

    SUBCASE("nothing after '='") {
        CHECK_FALSE(run_line("b =", symbols).err.empty());
        CHECK(symbols.count("b") == 0);
    }
}

TEST_CASE("command names cannot be variable names") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat A = [[1, 0], [0, 1]]", symbols).err.empty());

    CHECK(contains(run_line("mul = mul A A", symbols).err,
                   "mul is a command and cannot be a name"));
    CHECK(contains(run_line("vec = (1, 2)", symbols).err,
                   "vec is a command and cannot be a name"));
    CHECK(contains(run_line("vec det = (1, 2)", symbols).err,
                   "det is a command and cannot be a name"));
    CHECK(contains(run_line("mat inv = [[1]]", symbols).err,
                   "inv is a command and cannot be a name"));
    CHECK(contains(run_line("graph edge 2", symbols).err,
                   "edge is a command and cannot be a name"));
    CHECK(contains(run_line("digraph adj = A", symbols).err,
                   "adj is a command and cannot be a name"));

    for (const char *name : {"mul", "vec", "det", "inv", "edge", "adj"}) {
        CHECK(symbols.count(name) == 0);
    }
}

TEST_CASE("assignment copies only a bare name") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat A = [[1, 0], [0, 1]]", symbols).err.empty());
    CHECK(run_line("vec x = [1, 2]", symbols).err.empty());

    auto result = run_line("b = A x", symbols);
    CHECK(contains(result.err, "A is a matrix, not a command"));
    CHECK(symbols.count("b") == 0);
}
