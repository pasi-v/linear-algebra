#include "doctest/doctest.h"
#include "graph/graph.hpp"

TEST_CASE("Constructor") {
    SUBCASE("Constructor, and getters work as expected") {
        std::size_t n = 3;
        bool is_directed = false;
        graph::Graph g(n, is_directed);

        la::Matrix A = g.adjacency();

        CHECK_EQ(n, g.vertex_count());
        CHECK_EQ(is_directed, g.is_directed());
        CHECK_EQ(n, A.rows());
        CHECK_EQ(n, A.cols());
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
}
