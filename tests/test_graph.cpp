#include "doctest/doctest.h"
#include "graph/graph.hpp"

TEST_CASE("Constructor") {
    using graph::Graph;

    SUBCASE("Constructor, and getters work as expected") {
        std::size_t n = 3;
        bool is_directed = false;
        Graph g(n, is_directed);

        la::Matrix A = g.adjacency();

        CHECK_EQ(n, g.vertex_count());
        CHECK_EQ(is_directed, g.is_directed());
        CHECK_EQ(n, A.rows());
        CHECK_EQ(n, A.cols());
    }

    SUBCASE("Empty graph has no edges") {
        std::size_t n = 2;
        Graph g(2, false);

        for (size_t u = 0; u < n; u++) {
            for (size_t v = 0; v < n; v++) {
                CHECK_FALSE(g.has_edge(u, v));
            }
        }
    }

    SUBCASE("Negative n throws") {
        CHECK_THROWS_AS(Graph g(-1, false), std::invalid_argument);
    }

    SUBCASE("Zero-size graph does not throw") {
        CHECK_NOTHROW(Graph g(0, false));
    }
}

TEST_CASE("Adjacency matrix constructor") {
    using graph::Graph;
    using la::Matrix;

    SUBCASE("Happy path") {
        Matrix A(3, 3, {0, 1, 1, 1, 0, 1, 1, 1, 0});
        bool directed = false;

        Graph g(A, directed);

        CHECK_EQ(3, g.vertex_count());
        CHECK_EQ(directed, g.is_directed());
        CHECK_EQ(A, g.adjacency());
    }

    SUBCASE("Non-square adjacency matrix throws") {
        Matrix A(2, 3, {0, 1, 1, 1, 0, 1});
        bool directed = false;

        CHECK_THROWS_AS(Graph g(A, directed), std::invalid_argument);
    }

    SUBCASE("Entries other than 0/1 throws") {
        Matrix A(3, 3, {0, 1, 1, 1, 0, 2, 1, 1, 0});
        bool directed = false;

        CHECK_THROWS_AS(Graph g(A, directed), std::invalid_argument);
    }

    SUBCASE("Asymmetric matrix for undirected graph") {
        Matrix A(2, 2, {0, 1, 0, 0});
        CHECK_THROWS_AS(Graph(A, false), std::invalid_argument);
    }

    SUBCASE("Zero-size matrix does not throw") {
        Matrix A(0, 0);
        CHECK_NOTHROW(Graph(A, false));
    }
}

TEST_CASE("add/has_edge") {
    using graph::Graph;

    SUBCASE("Add edge that did not exist to undirectional graph") {
        Graph g(2, false);
        std::size_t u = 0;
        std::size_t v = 1;
        CHECK_FALSE(g.has_edge(u, v)); // redundant but being explicit

        g.add_edge(u, v);

        CHECK(g.has_edge(u, v));
        CHECK(g.has_edge(v, u));
    }

    SUBCASE("Adding an edge that does exist does nothing") {
        Graph g(2, false);
        std::size_t u = 0;
        std::size_t v = 1;
        g.add_edge(u, v);

        // Add again
        g.add_edge(u, v);

        CHECK(g.has_edge(u, v));
        CHECK(g.has_edge(v, u));
    }

    SUBCASE("Add edge to directional graph does not add the opposite edge") {
        Graph g(2, true);
        std::size_t u = 0;
        std::size_t v = 1;
        CHECK_FALSE(g.has_edge(u, v)); // redundant but being explicit

        g.add_edge(u, v);

        CHECK(g.has_edge(u, v));
        CHECK_FALSE(g.has_edge(v, u));
    }

    SUBCASE("Add edge throws if u is >= size of graph") {
        Graph g(2, true);
        CHECK_THROWS_AS(g.add_edge(2, 1), std::out_of_range);
    }

    SUBCASE("Add edge throws if v is >= size of graph") {
        Graph g(2, true);
        CHECK_THROWS_AS(g.add_edge(1, 2), std::out_of_range);
    }

    SUBCASE("has_edge throws if u is >= size of graph") {
        Graph g(2, true);
        CHECK_THROWS_AS(g.has_edge(2, 1), std::out_of_range);
    }

    SUBCASE("has_edge throws if v is >= size of graph") {
        Graph g(2, true);
        CHECK_THROWS_AS(g.has_edge(1, 2), std::out_of_range);
    }
}
