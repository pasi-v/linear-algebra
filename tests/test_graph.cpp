#include "doctest/doctest.h"
#include "graph/graph.hpp"

TEST_CASE("Constructor") {
    SUBCASE("Constructor, vertex_count and is_directed work as expected") {
        std::size_t n = 3;
        bool is_directed = false;
        graph::Graph g(n, is_directed);

        CHECK_EQ(n, g.vertex_count());
        CHECK_EQ(is_directed, g.is_directed());
    }
}
