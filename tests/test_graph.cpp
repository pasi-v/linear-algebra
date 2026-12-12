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
