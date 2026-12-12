#include "graph/graph.hpp"
#include "la/matrix.hpp"

namespace graph {
Graph::Graph(std::size_t n, bool directed) {
    A_ = la::Matrix(n, n);
    directed_ = directed;
}

std::size_t Graph::vertex_count() const {
    return A_.cols();
}

bool Graph::is_directed() const {
    return directed_;
}
}
