#include "graph/graph.hpp"
#include "la/matrix.hpp"

namespace graph {
Graph::Graph(const la::Matrix &adjacency, bool directed) {
    // Check adjacency matrix
    if (adjacency.cols() != adjacency.rows()) {
        throw std::invalid_argument("adjacency must be a square matrix");
    }

    for (std::size_t i = 0; i <= adjacency.rows() - 1; i++) {
        for (std::size_t j = 0; j <= adjacency.cols() - 1; j++) {
            double entry = adjacency.at(i, j);
            if (entry != 0.0 && entry != 1.0) {
                throw std::invalid_argument("adjacency entries must be 0/1");
            }
        }
    }

    A_ = adjacency;
    directed_ = directed;
}
} // namespace graph
