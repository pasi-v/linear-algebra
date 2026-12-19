#include "evaluator.hpp"

#include "la/linear_system.hpp"
#include "la/matrix_algorithms.hpp"
#include "la/matrix_linear_systems.hpp"
#include "parser.hpp"
#include "la/vector_algorithms.hpp"

#include <cctype>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
la::Vector make_vector(const std::vector<double> &values) {
    la::Vector v(values.size());
    for (std::size_t i = 0; i < values.size(); ++i) {
        v[i] = values[i];
    }
    return v;
}

la::Matrix make_matrix(const std::vector<std::vector<double>> &rows) {
    if (rows.empty()) {
        throw std::runtime_error("matrix must have at least one row");
    }
    const std::size_t row_count = rows.size();
    const std::size_t col_count = rows.front().size();
    la::Matrix m(row_count, col_count);
    for (std::size_t r = 0; r < row_count; ++r) {
        for (std::size_t c = 0; c < col_count; ++c) {
            m(r, c) = rows[r][c];
        }
    }
    return m;
}

std::string trim(std::string s) {
    auto not_space = [](unsigned char ch) { return !std::isspace(ch); };
    while (!s.empty() && !not_space(static_cast<unsigned char>(s.front()))) {
        s.erase(s.begin());
    }
    while (!s.empty() && !not_space(static_cast<unsigned char>(s.back()))) {
        s.pop_back();
    }
    return s;
}

void print_help(std::ostream &out) {
    out << "Commands:\n"
        << "  vec <name> = (1, 2, 3)\n"
        << "  mat <name> = ((1,2),(3,4))\n"
        << "  (square brackets work too: [1, 2, 3], [[1,2],[3,4]])\n"
        << "  dot <vecA> <vecB>\n"
        << "  det <mat>\n"
        << "  mul <M1> <M2>\n"
        << "  mul <M> <x>              matrix times column vector\n"
        << "  rref <mat>\n"
        << "  inv <mat>\n"
        << "  in_span <b> <x1> <x2> ... <xn>\n"
        << "  in_span <b> <A>\n"
        << "  lin_indep <v1> <v2> ... <vn>\n"
        << "  lin_indep <M1> <M2> ... <Mn>\n"
        << "  solve <A> <b>\n"
        << "  print <name>\n"
        << "\nGraph commands:\n"
        << "  graph <name> <n>         undirected graph with n vertices\n"
        << "  digraph <name> <n>       directed graph with n vertices\n"
        << "  graph <name> = <M>       from adjacency matrix M\n"
        << "  digraph <name> = <M>     (M a ((...)) literal or a matrix)\n"
        << "  edge <graph> <u> <v>     add an edge (u to v if directed)\n"
        << "  adj <name> <graph>       store adjacency matrix as <name>\n"
        << "\nOther:\n"
        << "  help\n"
        << "  quit | exit\n";
}

void set_symbol(std::unordered_map<std::string, Value> &symbols,
                std::string name,
                Value value) {
    symbols.erase(name);
    symbols.emplace(std::move(name), std::move(value));
}

void handle_help(Parser &p, std::ostream &out) {
    p.expect_end();
    print_help(out);
}

void handle_vec(Parser &p, std::unordered_map<std::string, Value> &symbols) {
    std::string name = p.parse_identifier();
    p.expect('=', "expected '=' after vector name");
    auto values = p.parse_vector_literal();
    p.expect_end();
    Value v{make_vector(values)};
    set_symbol(symbols, std::move(name), std::move(v));
}

void handle_mat(Parser &p, std::unordered_map<std::string, Value> &symbols) {
    std::string name = p.parse_identifier();
    p.expect('=', "expected '=' after matrix name");
    auto rows = p.parse_matrix_literal();
    p.expect_end();
    Value m{make_matrix(rows)};
    set_symbol(symbols, std::move(name), std::move(m));
}

void handle_dot(Parser &p,
                std::unordered_map<std::string, Value> &symbols,
                std::ostream &out) {
    std::string a = p.parse_identifier();
    std::string b = p.parse_identifier();
    p.expect_end();
    if (!symbols.count(a) || !symbols.count(b)) {
        throw std::runtime_error("unknown symbol");
    }
    const Value &va = symbols.at(a);
    const Value &vb = symbols.at(b);
    if (!va.is_vector() || !vb.is_vector()) {
        throw std::runtime_error("dot expects two vectors");
    }
    out << dot(va.as_vector(), vb.as_vector()) << "\n";
}

void handle_det(Parser &p,
                std::unordered_map<std::string, Value> &symbols,
                std::ostream &out) {
    std::string name = p.parse_identifier();
    p.expect_end();
    if (!symbols.count(name)) {
        throw std::runtime_error("unknown symbol");
    }
    const Value &v = symbols.at(name);
    if (!v.is_matrix()) {
        throw std::runtime_error("det expects a matrix");
    }
    out << la::determinant(v.as_matrix()) << "\n";
}

void handle_mul(Parser &p,
                std::unordered_map<std::string, Value> &symbols,
                std::ostream &out) {
    std::string A = p.parse_identifier();
    std::string B = p.parse_identifier();
    p.expect_end();
    if (!symbols.count(A) || !symbols.count(B)) {
        throw std::runtime_error("unknown symbol");
    }
    const Value &vA = symbols.at(A);
    if (!vA.is_matrix()) {
        throw std::runtime_error("mul: " + A + " must be a matrix");
    }
    // A vector on the right is a column vector: A x, as in the textbooks.
    // The library owns that convention (Matrix * Vector -> Vector), so it
    // is dispatched to as-is rather than reshaped into an n x 1 matrix here.
    const Value &vB = symbols.at(B);
    if (vB.is_matrix()) {
        out << vA.as_matrix() * vB.as_matrix() << "\n";
    } else if (vB.is_vector()) {
        out << vA.as_matrix() * vB.as_vector() << "\n";
    } else {
        throw std::runtime_error("mul: " + B +
                                 " must be a matrix or a vector");
    }
}

void handle_rref(Parser &p,
                 std::unordered_map<std::string, Value> &symbols,
                 std::ostream &out) {
    std::string name = p.parse_identifier();
    p.expect_end();
    if (!symbols.count(name)) {
        throw std::runtime_error("unknown symbol");
    }
    const Value &v = symbols.at(name);
    if (!v.is_matrix()) {
        throw std::runtime_error("rref expects a matrix");
    }
    out << la::rref(v.as_matrix()).R << "\n";
}

void handle_inv(Parser &p,
                std::unordered_map<std::string, Value> &symbols,
                std::ostream &out) {
    std::string name = p.parse_identifier();
    p.expect_end();
    if (!symbols.count(name)) {
        throw std::runtime_error("unknown symbol");
    }
    const Value &v = symbols.at(name);
    if (!v.is_matrix()) {
        throw std::runtime_error("inv expects a matrix");
    }
    la::Matrix result;
    if (la::inverse(v.as_matrix(), result)) {
        out << result << "\n";
    } else {
        out << "matrix is not invertible\n";
    }
}

void handle_print(Parser &p,
                  std::unordered_map<std::string, Value> &symbols,
                  std::ostream &out) {
    std::string name = p.parse_identifier();
    p.expect_end();
    if (!symbols.count(name)) {
        throw std::runtime_error("unknown symbol");
    }
    const Value &v = symbols.at(name);
    if (v.is_vector()) {
        out << v.as_vector() << "\n";
    } else if (v.is_matrix()) {
        out << v.as_matrix() << "\n";
    } else {
        const graph::Graph &g = v.as_graph();
        const std::size_t n = g.vertex_count();
        out << (g.is_directed() ? "directed" : "undirected") << " graph, " << n
            << (n == 1 ? " vertex" : " vertices") << "\n"
            << g.adjacency() << "\n";
    }
}

void handle_in_span(Parser &p,
                    std::unordered_map<std::string, Value> &symbols,
                    std::ostream &out) {
    // Parse the target vector b
    std::string b_name = p.parse_identifier();

    // Parse the spanning vectors x1, x2, ..., xn
    std::vector<std::string> spanning_names;
    while (!p.empty()) {
        spanning_names.push_back(p.parse_identifier());
    }

    if (spanning_names.empty()) {
        throw std::runtime_error("in_span expects at least one spanning vector or a matrix");
    }

    // Verify b exists and is a vector
    if (!symbols.count(b_name)) {
        throw std::runtime_error("unknown symbol: " + b_name);
    }
    const Value &b_val = symbols.at(b_name);
    if (!b_val.is_vector()) {
        throw std::runtime_error("in_span: " + b_name + " must be a vector");
    }

    // Dispatch on the type of the first spanning argument
    const std::string &first = spanning_names.front();
    if (!symbols.count(first)) {
        throw std::runtime_error("unknown symbol: " + first);
    }

    if (symbols.at(first).is_matrix()) {
        // Matrix form: in_span <b> <A>
        if (spanning_names.size() > 1) {
            throw std::runtime_error("in_span: cannot mix matrix and vector arguments");
        }
        bool result =
            la::is_in_span(symbols.at(first).as_matrix(), b_val.as_vector());
        out << (result ? "true" : "false") << "\n";
        return;
    }

    // Vector form: in_span <b> <v1> <v2> ... <vn>
    std::vector<la::Vector> spanning_vectors;
    spanning_vectors.reserve(spanning_names.size());
    for (const auto &name : spanning_names) {
        if (!symbols.count(name)) {
            throw std::runtime_error("unknown symbol: " + name);
        }
        const Value &v = symbols.at(name);
        if (!v.is_vector()) {
            throw std::runtime_error("in_span: cannot mix matrix and vector arguments");
        }
        spanning_vectors.push_back(v.as_vector());
    }

    bool result = la::is_in_span(spanning_vectors, b_val.as_vector());
    out << (result ? "true" : "false") << "\n";
}

void handle_lin_indep(Parser &p,
                      std::unordered_map<std::string, Value> &symbols,
                      std::ostream &out) {
    // Collect all argument names, then dispatch on the kind of the first.
    std::vector<std::string> names;
    while (!p.empty()) {
        names.push_back(p.parse_identifier());
    }

    if (names.empty()) {
        throw std::runtime_error(
            "lin_indep expects at least one vector or matrix");
    }

    const std::string &first = names.front();
    if (!symbols.count(first)) {
        throw std::runtime_error("unknown symbol: " + first);
    }

    if (symbols.at(first).is_matrix()) {
        // Matrix form: lin_indep <M1> <M2> ... <Mn>
        std::vector<la::Matrix> matrices;
        for (const auto &name : names) {
            if (!symbols.count(name)) {
                throw std::runtime_error("unknown symbol: " + name);
            }
            const Value &v = symbols.at(name);
            if (!v.is_matrix()) {
                throw std::runtime_error(
                    "lin_indep: cannot mix matrix and vector arguments");
            }
            matrices.push_back(v.as_matrix());
        }
        bool result = la::are_linearly_independent(matrices);
        out << (result ? "true" : "false") << "\n";
        return;
    }

    // Vector form: lin_indep <v1> <v2> ... <vn>
    std::vector<la::Vector> vectors;
    for (const auto &name : names) {
        if (!symbols.count(name)) {
            throw std::runtime_error("unknown symbol: " + name);
        }
        const Value &v = symbols.at(name);
        if (!v.is_vector()) {
            throw std::runtime_error("lin_indep: " + name + " must be a vector");
        }
        vectors.push_back(v.as_vector());
    }

    bool result = la::are_linearly_independent(vectors);
    out << (result ? "true" : "false") << "\n";
}

void handle_solve(Parser &p,
                  std::unordered_map<std::string, Value> &symbols,
                  std::ostream &out) {
    // Parse the matrix A
    std::string A_name = p.parse_identifier();

    // Parse the vector b
    std::string b_name = p.parse_identifier();

    // Verify A exists and is a matrix
    if (!symbols.count(A_name)) {
        throw std::runtime_error("unknown symbol: " + A_name);
    }
    const Value &A_val = symbols.at(A_name);
    if (!A_val.is_matrix()) {
        throw std::runtime_error("solve: " + A_name + " must be a matrix");
    }

    // Verify b exists and is a vector
    if (!symbols.count(b_name)) {
        throw std::runtime_error("unknown symbol: " + b_name);
    }
    const Value &b_val = symbols.at(b_name);
    if (!b_val.is_vector()) {
        throw std::runtime_error("solve: " + b_name + " must be a vector");
    }

    la::LinearSystemSolution solution =
        la::solve(A_val.as_matrix(), b_val.as_vector());
    if (solution.has_solution()) {
        if (solution.is_infinite()) {
            out << "particular: " << solution.particular << "\n";
            out << "directions: [ ";
            for (std::size_t i = 0; i < solution.directions.size(); i++) {
                out << solution.directions[i];
                if (i != solution.directions.size() - 1) {
                    out << ", ";
                }
            }
            out << " ] \n";
        }
        else if (solution.is_unique()) {
            out << solution.particular << "\n";
        }
    }
    else {
        out << "no solution" << "\n";
    }
}

// Largest graph the REPL builds. A bigger adjacency matrix is unreadable
// when printed, and n x n doubles grow fast: 1000 vertices is already 8 MB.
constexpr std::size_t max_vertex_count = 1000;

// graph <name> <n>          | digraph <name> <n>
// graph <name> = [[...]]    | digraph <name> = [[...]]
// graph <name> = <matrix>   | digraph <name> = <matrix>
void handle_graph(Parser &p,
                  std::unordered_map<std::string, Value> &symbols,
                  bool directed) {
    const std::string cmd = directed ? "digraph" : "graph";
    std::string name = p.parse_identifier();

    if (p.consume('=')) {
        la::Matrix adjacency;
        if (p.at_literal()) {
            adjacency = make_matrix(p.parse_matrix_literal());
        } else {
            std::string source = p.parse_identifier();
            if (!symbols.count(source)) {
                throw std::runtime_error("unknown symbol: " + source);
            }
            const Value &v = symbols.at(source);
            if (!v.is_matrix()) {
                throw std::runtime_error(cmd + ": " + source +
                                         " must be a matrix");
            }
            adjacency = v.as_matrix();
        }
        p.expect_end();
        set_symbol(symbols, std::move(name),
                   Value{graph::Graph(adjacency, directed)});
        return;
    }

    std::size_t n = p.parse_unsigned();
    p.expect_end();
    if (n > max_vertex_count) {
        throw std::runtime_error(cmd + ": at most " +
                                 std::to_string(max_vertex_count) +
                                 " vertices");
    }
    set_symbol(symbols, std::move(name), Value{graph::Graph(n, directed)});
}

// edge <graph> <u> <v>: adds the edge to the graph in place.
void handle_edge(Parser &p, std::unordered_map<std::string, Value> &symbols) {
    std::string name = p.parse_identifier();
    std::size_t u = p.parse_unsigned();
    std::size_t v = p.parse_unsigned();
    p.expect_end();
    if (!symbols.count(name)) {
        throw std::runtime_error("unknown symbol: " + name);
    }
    Value &val = symbols.at(name);
    if (!val.is_graph()) {
        throw std::runtime_error("edge: " + name + " must be a graph");
    }
    graph::Graph &g = val.as_graph();
    const std::size_t n = g.vertex_count();
    if (n == 0) {
        throw std::runtime_error("edge: " + name + " has no vertices");
    }
    if (u >= n || v >= n) {
        throw std::runtime_error("edge: vertices of " + name + " are 0 to " +
                                 std::to_string(n - 1));
    }
    g.add_edge(u, v);
}

// adj <matrix> <graph>: stores a copy of the graph's adjacency matrix.
void handle_adj(Parser &p, std::unordered_map<std::string, Value> &symbols) {
    std::string target = p.parse_identifier();
    std::string source = p.parse_identifier();
    p.expect_end();
    if (!symbols.count(source)) {
        throw std::runtime_error("unknown symbol: " + source);
    }
    const Value &v = symbols.at(source);
    if (!v.is_graph()) {
        throw std::runtime_error("adj: " + source + " must be a graph");
    }
    set_symbol(symbols, std::move(target), Value{v.as_graph().adjacency()});
}
} // namespace

bool execute_line(const std::string &line,
                  std::unordered_map<std::string, Value> &symbols,
                  std::ostream &out,
                  std::ostream &err) {
    std::string trimmed = trim(line);
    if (trimmed.empty()) {
        return true;
    }
    if (!trimmed.empty() && trimmed[0] == '#') {
        return true;
    }

    try {
        Parser p(trimmed);
        std::string cmd = p.parse_identifier();

        if (cmd == "exit" || cmd == "quit") {
            p.expect_end();
            return false;
        }
        if (cmd == "help") {
            handle_help(p, out);
            return true;
        }
        if (cmd == "vec") {
            handle_vec(p, symbols);
            return true;
        }
        if (cmd == "mat") {
            handle_mat(p, symbols);
            return true;
        }
        if (cmd == "dot") {
            handle_dot(p, symbols, out);
            return true;
        }
        if (cmd == "det") {
            handle_det(p, symbols, out);
            return true;
        }
        if (cmd == "mul") {
            handle_mul(p, symbols, out);
            return true;
        }
        if (cmd == "rref") {
            handle_rref(p, symbols, out);
            return true;
        }
        if (cmd == "inv") {
            handle_inv(p, symbols, out);
            return true;
        }
        if (cmd == "print") {
            handle_print(p, symbols, out);
            return true;
        }
        if (cmd == "in_span") {
            handle_in_span(p, symbols, out);
            return true;
        }
        if (cmd == "lin_indep") {
            handle_lin_indep(p, symbols, out);
            return true;
        }
        if (cmd == "solve") {
            handle_solve(p, symbols, out);
            return true;
        }
        if (cmd == "graph" || cmd == "digraph") {
            handle_graph(p, symbols, cmd == "digraph");
            return true;
        }
        if (cmd == "edge") {
            handle_edge(p, symbols);
            return true;
        }
        if (cmd == "adj") {
            handle_adj(p, symbols);
            return true;
        }

        throw std::runtime_error("unknown command: " + cmd);
    } catch (const std::exception &e) {
        err << "error: " << e.what() << "\n";
        return true;
    }
}
