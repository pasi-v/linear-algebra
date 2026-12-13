#ifndef GRAPH_GRAPH_HPP
#define GRAPH_GRAPH_HPP

#include <cstddef>

#include "la/matrix.hpp"
#include "utils/utils.hpp"

namespace graph {

class Graph {
  public:
    /**
     * @brief Constuct an empy Graph
     * @param n the number of nodes (vertices)
     * @param directed true if directed, false if undirected
     */
    explicit Graph(std::size_t n, bool directed)
        : A_(la::Matrix(n, n)), directed_(directed) {};

    explicit Graph(int n, bool directed)
        : Graph(utils::check_nonnegative(n, "vertex count"), directed) {}

    /**
     * @brief Construct a Graph from matrix
     * @param adjacency matrix describing the graph connections: 1 in (i, j)
     * tells there is an edge between vertices i and j (from i to j if
     * directed)
     * @param directed true if directed, false if undirected
     * @throws std::invalid_argument for a non-square matrix, entries other
     * than 0/1, or an undirected graph built from an asymmetric matrix
     */
    explicit Graph(const la::Matrix &adjacency, bool directed);

    /**
     * @brief Add an edge from u to v, allowed to be same vertex
     * @param u starting vertex of the edge
     * @param v end vertex of the edge
     * @throws std::out_of_range if v or u are >= the
     * size of the graph
     *
     * Sets both entries ((u, v) and (v, u)) if undirected
     */
    void add_edge(std::size_t u, std::size_t v);

    /**
     * @brief Does the graph have an edge from u to v
     * @param u starting vertex
     * @param v end vertex
     * @return true if there is an edge from u to v, false otherwise
     * @throws std::out_of_range if v or u are >= the
     * size of the graph
     */
    bool has_edge(std::size_t u, std::size_t v) const;

    /**
     * @return how many vertices the graph has
     */
    std::size_t vertex_count() const { return A_.cols(); };

    /**
     * @return true if the graph is directed, false otherwise
     */
    bool is_directed() const { return directed_; };

    /**
     * @return the graph as an adjacency matrix
     */
    const la::Matrix &adjacency() const { return A_; };

  private:
    la::Matrix A_;
    bool directed_;
};
} // namespace graph

#endif // GRAPH_GRAPH_HPP
