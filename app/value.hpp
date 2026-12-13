#ifndef LA_CALC_VALUE_HPP
#define LA_CALC_VALUE_HPP

#include "graph/graph.hpp"
#include "la/matrix.hpp"
#include "la/vector.hpp"

#include <variant>

/**
 * @brief Typed value stored in the REPL symbol table.
 *
 * Holds exactly one of a vector, a matrix or a graph. The accessors throw
 * std::bad_variant_access if asked for a payload the value does not hold, so
 * check with is_vector() / is_matrix() / is_graph() first.
 */
struct Value {
    std::variant<la::Vector, la::Matrix, graph::Graph> payload;

    bool is_vector() const {
        return std::holds_alternative<la::Vector>(payload);
    }
    bool is_matrix() const {
        return std::holds_alternative<la::Matrix>(payload);
    }
    bool is_graph() const {
        return std::holds_alternative<graph::Graph>(payload);
    }

    const la::Vector &as_vector() const {
        return std::get<la::Vector>(payload);
    }
    const la::Matrix &as_matrix() const {
        return std::get<la::Matrix>(payload);
    }
    const graph::Graph &as_graph() const {
        return std::get<graph::Graph>(payload);
    }
    graph::Graph &as_graph() { return std::get<graph::Graph>(payload); }
};

#endif
