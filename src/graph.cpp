#include "graph/graph.hpp"
#include "la/matrix.hpp"
#include "la/matrix_transforms.hpp"
#include <stdexcept>

namespace graph {
Graph::Graph(const la::Matrix &adjacency, bool directed) {
    // Check adjacency matrix
    if (adjacency.cols() != adjacency.rows()) {
        throw std::invalid_argument("adjacency must be a square matrix");
    }

    for (std::size_t i = 0; i < adjacency.rows(); i++) {
        for (std::size_t j = 0; j < adjacency.cols(); j++) {
            double entry = adjacency.at(i, j);
            // I'm allowing comparison of doubles like this here because
            // 1 and 0 are exact.
            if (entry != 0.0 && entry != 1.0) {
                throw std::invalid_argument("adjacency entries must be 0/1");
            }
        }
    }

    if (!directed && !la::is_symmetric(adjacency)) {
        throw std::invalid_argument("undirected matrix must be symmetric");
    }

    A_ = adjacency;
    directed_ = directed;
}

bool Graph::has_edge(std::size_t u, std::size_t v) const {
    // I'm allowing comparison of doubles like this here because
    // 1 and 0 are exact.
    return A_.at(u, v) != 0;
}

void Graph::add_edge(std::size_t u, std::size_t v) {
    A_.at(u, v) = 1;

    if (!directed_) {
        A_.at(v, u) = 1;
    }
}
} // namespace graph
