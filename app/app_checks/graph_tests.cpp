#include "doctest/doctest.h"

#include "helpers.hpp"

TEST_CASE("graph and digraph create empty graphs") {
    std::unordered_map<std::string, Value> symbols;

    SUBCASE("undirected") {
        CHECK(run_line("graph g 3", symbols).err.empty());

        auto result = run_line("print g", symbols);
        CHECK(result.err.empty());
        CHECK(result.out == "undirected graph, 3 vertices\n"
                            "[ [ 0, 0, 0 ]\n[ 0, 0, 0 ]\n[ 0, 0, 0 ] ]\n");
    }

    SUBCASE("directed") {
        CHECK(run_line("digraph d 2", symbols).err.empty());

        auto result = run_line("print d", symbols);
        CHECK(result.err.empty());
        CHECK(result.out == "directed graph, 2 vertices\n"
                            "[ [ 0, 0 ]\n[ 0, 0 ] ]\n");
    }

    SUBCASE("one vertex is singular") {
        CHECK(run_line("graph g 1", symbols).err.empty());
        CHECK(contains(run_line("print g", symbols).out, "1 vertex\n"));
    }

    SUBCASE("zero vertices is allowed") {
        CHECK(run_line("graph g 0", symbols).err.empty());
        CHECK(contains(run_line("print g", symbols).out, "0 vertices"));
    }

    SUBCASE("rejects a negative vertex count") {
        auto result = run_line("graph g -1", symbols);
        CHECK(contains(result.err, "non-negative integer"));
        CHECK(symbols.count("g") == 0);
    }

    SUBCASE("rejects a fractional vertex count") {
        auto result = run_line("graph g 2.5", symbols);
        CHECK(contains(result.err, "non-negative integer"));
        CHECK(symbols.count("g") == 0);
    }

    SUBCASE("rejects a vertex count over the limit") {
        auto result = run_line("graph g 1001", symbols);
        CHECK(contains(result.err, "at most 1000 vertices"));
        CHECK(symbols.count("g") == 0);
    }
}

TEST_CASE("graph and digraph build from an adjacency matrix") {
    std::unordered_map<std::string, Value> symbols;

    SUBCASE("from a matrix literal") {
        CHECK(run_line("graph g = [[0, 1], [1, 0]]", symbols).err.empty());

        auto result = run_line("print g", symbols);
        CHECK(result.out == "undirected graph, 2 vertices\n"
                            "[ [ 0, 1 ]\n[ 1, 0 ] ]\n");
    }

    SUBCASE("from a named matrix") {
        CHECK(run_line("mat A = [[0, 1], [0, 0]]", symbols).err.empty());
        CHECK(run_line("digraph d = A", symbols).err.empty());

        auto result = run_line("print d", symbols);
        CHECK(result.out == "directed graph, 2 vertices\n"
                            "[ [ 0, 1 ]\n[ 0, 0 ] ]\n");
    }

    SUBCASE("undirected graph rejects an asymmetric matrix") {
        auto result = run_line("graph g = [[0, 1], [0, 0]]", symbols);
        CHECK(contains(result.err, "symmetric"));
        CHECK(symbols.count("g") == 0);
    }

    SUBCASE("rejects entries other than 0 and 1") {
        auto result = run_line("digraph d = [[0, 2], [0, 0]]", symbols);
        CHECK(contains(result.err, "0/1"));
    }

    SUBCASE("rejects a non-square matrix") {
        auto result = run_line("digraph d = [[0, 1, 0], [0, 0, 1]]", symbols);
        CHECK(contains(result.err, "square"));
    }

    SUBCASE("rejects an unknown matrix name") {
        auto result = run_line("graph g = A", symbols);
        CHECK(contains(result.err, "unknown symbol: A"));
    }

    SUBCASE("rejects a name that is not a matrix") {
        CHECK(run_line("vec v = [0, 1]", symbols).err.empty());

        auto result = run_line("graph g = v", symbols);
        CHECK(contains(result.err, "graph: v must be a matrix"));
    }
}

TEST_CASE("graph accepts an adjacency matrix in parentheses") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("graph g = ((0, 1), (1, 0))", symbols).err.empty());

    CHECK(run_line("print g", symbols).out ==
          "undirected graph, 2 vertices\n"
          "[ [ 0, 1 ]\n[ 1, 0 ] ]\n");
}

TEST_CASE("edge adds edges to a graph in place") {
    std::unordered_map<std::string, Value> symbols;

    SUBCASE("undirected edge sets both entries") {
        CHECK(run_line("graph g 3", symbols).err.empty());
        CHECK(run_line("edge g 0 1", symbols).err.empty());

        CHECK(run_line("print g", symbols).out ==
              "undirected graph, 3 vertices\n"
              "[ [ 0, 1, 0 ]\n[ 1, 0, 0 ]\n[ 0, 0, 0 ] ]\n");
    }

    SUBCASE("directed edge sets one entry") {
        CHECK(run_line("digraph d 3", symbols).err.empty());
        CHECK(run_line("edge d 0 1", symbols).err.empty());

        CHECK(run_line("print d", symbols).out ==
              "directed graph, 3 vertices\n"
              "[ [ 0, 1, 0 ]\n[ 0, 0, 0 ]\n[ 0, 0, 0 ] ]\n");
    }

    SUBCASE("rejects a vertex out of range") {
        CHECK(run_line("graph g 3", symbols).err.empty());

        CHECK(contains(run_line("edge g 0 3", symbols).err,
                       "edge: vertices of g are 0 to 2"));
        CHECK(contains(run_line("edge g 3 0", symbols).err,
                       "edge: vertices of g are 0 to 2"));
    }

    SUBCASE("rejects an edge in a graph with no vertices") {
        CHECK(run_line("graph g 0", symbols).err.empty());

        CHECK(contains(run_line("edge g 0 0", symbols).err,
                       "edge: g has no vertices"));
    }

    SUBCASE("rejects a name that is not a graph") {
        CHECK(run_line("mat A = [[0, 1], [1, 0]]", symbols).err.empty());

        CHECK(contains(run_line("edge A 0 1", symbols).err,
                       "edge: A must be a graph"));
    }

    SUBCASE("rejects an unknown graph") {
        CHECK(contains(run_line("edge g 0 1", symbols).err,
                       "unknown symbol: g"));
    }
}

TEST_CASE("adj gives the adjacency matrix as a matrix value") {
    std::unordered_map<std::string, Value> symbols;
    // Path 0 - 1 - 2
    CHECK(run_line("graph g 3", symbols).err.empty());
    CHECK(run_line("edge g 0 1", symbols).err.empty());
    CHECK(run_line("edge g 1 2", symbols).err.empty());

    SUBCASE("prints the matrix") {
        auto result = run_line("adj g", symbols);
        CHECK(result.err.empty());
        CHECK(result.out == "[ [ 0, 1, 0 ]\n[ 1, 0, 1 ]\n[ 0, 1, 0 ] ]\n");
    }

    SUBCASE("the stored matrix works with matrix commands") {
        CHECK(run_line("A = adj g", symbols).err.empty());

        // (A^2)_ij counts the walks of length 2 from i to j
        auto result = run_line("mul A A", symbols);
        CHECK(result.err.empty());
        CHECK(result.out == "[ [ 1, 0, 1 ]\n[ 0, 2, 0 ]\n[ 1, 0, 1 ] ]\n");
    }

    SUBCASE("the matrix is a copy that later edges do not change") {
        CHECK(run_line("A = adj g", symbols).err.empty());
        CHECK(run_line("edge g 0 2", symbols).err.empty());

        CHECK(run_line("print A", symbols).out ==
              "[ [ 0, 1, 0 ]\n[ 1, 0, 1 ]\n[ 0, 1, 0 ] ]\n");
    }

    SUBCASE("rejects a name that is not a graph") {
        CHECK(run_line("mat M = [[0, 1], [1, 0]]", symbols).err.empty());

        CHECK(contains(run_line("A = adj M", symbols).err,
                       "adj: M must be a graph"));
        CHECK(symbols.count("A") == 0);
    }

    SUBCASE("rejects an unknown graph") {
        CHECK(contains(run_line("A = adj h", symbols).err,
                       "unknown symbol: h"));
    }

    SUBCASE("the old target-first form points to assignment") {
        CHECK(contains(run_line("adj A g", symbols).err,
                       "to store it, use <name> = adj <graph>"));
        CHECK(symbols.count("A") == 0);
    }
}

TEST_CASE("matrix commands reject a graph") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("graph g 2", symbols).err.empty());

    CHECK(contains(run_line("det g", symbols).err, "det expects a matrix"));
    CHECK(contains(run_line("mul g g", symbols).err, "must be a matrix"));

    CHECK(run_line("mat A = [[1, 2], [3, 4]]", symbols).err.empty());
    CHECK(contains(run_line("mul A g", symbols).err,
                   "mul: g must be a matrix or a vector"));
}

TEST_CASE("print ends matrix output with a newline") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat M = [[1, 2], [3, 4]]", symbols).err.empty());

    CHECK(run_line("print M", symbols).out == "[ [ 1, 2 ]\n[ 3, 4 ] ]\n");
}
