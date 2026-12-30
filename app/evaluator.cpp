#include "evaluator.hpp"

#include "la/linear_system.hpp"
#include "la/matrix_algorithms.hpp"
#include "la/matrix_linear_systems.hpp"
#include "parser.hpp"
#include "la/vector_algorithms.hpp"

#include <cctype>
#include <ostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

namespace {
using Symbols = std::unordered_map<std::string, Value>;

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
        << "  normalize_inf <vec>      divide by the largest |component|\n"
        << "  in_span <b> <x1> <x2> ... <xn>\n"
        << "  in_span <b> <A>\n"
        << "  lin_indep <v1> <v2> ... <vn>\n"
        << "  lin_indep <M1> <M2> ... <Mn>\n"
        << "  solve <A> <b>\n"
        << "  print <name>\n"
        << "  <name>                   same as print <name>\n"
        << "\nStoring results:\n"
        << "  <name> = <command> ...   store the result of mul, rref, inv, "
           "normalize_inf\n"
        << "                           or adj\n"
        << "                           instead of printing it\n"
        << "  <name> = <other>         copy a value\n"
        << "  (command names cannot be used as names)\n"
        << "\nGraph commands:\n"
        << "  graph <name> <n>         undirected graph with n vertices\n"
        << "  digraph <name> <n>       directed graph with n vertices\n"
        << "  graph <name> = <M>       from adjacency matrix M\n"
        << "  digraph <name> = <M>     (M a ((...)) literal or a matrix)\n"
        << "  edge <graph> <u> <v>     add an edge (u to v if directed)\n"
        << "  adj <graph>              adjacency matrix of the graph\n"
        << "\nRepeating lines:\n"
        << "  repeat <n>               run the lines up to the matching end "
           "n times\n"
        << "    ...                    (blocks can be nested)\n"
        << "  end\n"
        << "\nOther:\n"
        << "  help\n"
        << "  quit | exit\n";
}

bool is_command_name(const std::string &name);

// A command name cannot also be a variable name: `mul = mul A A` would
// otherwise make `mul mul x` legal and unreadable.
void check_name(const std::string &name) {
    if (is_command_name(name)) {
        throw std::runtime_error(name + " is a command and cannot be a name");
    }
}

void set_symbol(Symbols &symbols, std::string name, Value value) {
    symbols.erase(name);
    symbols.emplace(std::move(name), std::move(value));
}

const Value &lookup(const Symbols &symbols, const std::string &name) {
    auto it = symbols.find(name);
    if (it == symbols.end()) {
        throw std::runtime_error("unknown symbol: " + name);
    }
    return it->second;
}

const char *kind_name(const Value &v) {
    if (v.is_vector()) {
        return "vector";
    }
    if (v.is_matrix()) {
        return "matrix";
    }
    return "graph";
}

void print_value(std::ostream &out, const Value &v) {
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

void handle_help(Parser &p, std::ostream &out) {
    p.expect_end();
    print_help(out);
}

void handle_vec(Parser &p, std::unordered_map<std::string, Value> &symbols) {
    std::string name = p.parse_identifier();
    check_name(name);
    p.expect('=', "expected '=' after vector name");
    auto values = p.parse_vector_literal();
    p.expect_end();
    Value v{make_vector(values)};
    set_symbol(symbols, std::move(name), std::move(v));
}

void handle_mat(Parser &p, std::unordered_map<std::string, Value> &symbols) {
    std::string name = p.parse_identifier();
    check_name(name);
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

// --- value commands ---------------------------------------------------------
// Each computes a Value without printing or storing it. `mul A x` prints the
// result and `b = mul A x` stores it; both go through the same eval_*.

Value eval_mul(Parser &p, const Symbols &symbols) {
    std::string A = p.parse_identifier();
    std::string B = p.parse_identifier();
    p.expect_end();
    const Value &vA = lookup(symbols, A);
    const Value &vB = lookup(symbols, B);
    if (!vA.is_matrix()) {
        throw std::runtime_error("mul: " + A + " must be a matrix");
    }
    // A vector on the right is a column vector: A x, as in the textbooks.
    // The library owns that convention (Matrix * Vector -> Vector), so it
    // is dispatched to as-is rather than reshaped into an n x 1 matrix here.
    if (vB.is_matrix()) {
        return Value{vA.as_matrix() * vB.as_matrix()};
    }
    if (vB.is_vector()) {
        return Value{vA.as_matrix() * vB.as_vector()};
    }
    throw std::runtime_error("mul: " + B + " must be a matrix or a vector");
}

Value eval_rref(Parser &p, const Symbols &symbols) {
    std::string name = p.parse_identifier();
    p.expect_end();
    const Value &v = lookup(symbols, name);
    if (!v.is_matrix()) {
        throw std::runtime_error("rref expects a matrix");
    }
    return Value{la::rref(v.as_matrix()).R};
}

// A singular matrix is an error, not a printed answer: `B = inv S` must fail
// without storing anything, and `inv S` reports it the same way.
Value eval_inv(Parser &p, const Symbols &symbols) {
    std::string name = p.parse_identifier();
    p.expect_end();
    const Value &v = lookup(symbols, name);
    if (!v.is_matrix()) {
        throw std::runtime_error("inv expects a matrix");
    }
    la::Matrix result;
    if (!la::inverse(v.as_matrix(), result)) {
        throw std::runtime_error("inv: " + name + " is not invertible");
    }
    return Value{result};
}

// normalize_inf <vec>: the vector divided by its largest absolute component.
// The zero vector is the library's domain_error, reported like any other.
Value eval_normalize_inf(Parser &p, const Symbols &symbols) {
    std::string name = p.parse_identifier();
    p.expect_end();
    const Value &v = lookup(symbols, name);
    if (!v.is_vector()) {
        throw std::runtime_error("normalize_inf: " + name +
                                 " must be a vector");
    }
    return Value{la::normalize_inf(v.as_vector())};
}

// adj <graph>: a copy of the graph's adjacency matrix; later edges to the
// graph do not change it.
Value eval_adj(Parser &p, const Symbols &symbols) {
    std::string source = p.parse_identifier();
    if (!p.empty()) {
        // The pre-assignment syntax was `adj <name> <graph>`.
        throw std::runtime_error("adj: expected one graph; to store it, use "
                                 "<name> = adj <graph>");
    }
    const Value &v = lookup(symbols, source);
    if (!v.is_graph()) {
        throw std::runtime_error("adj: " + source + " must be a graph");
    }
    return Value{v.as_graph().adjacency()};
}

void handle_print(Parser &p, Symbols &symbols, std::ostream &out) {
    std::string name = p.parse_identifier();
    p.expect_end();
    print_value(out, lookup(symbols, name));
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
    check_name(name);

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

// --- dispatch ----------------------------------------------------------------
// These tables are the single list of command names: dispatch, assignment and
// the reserved-name check (is_command_name) all read them.

using ValueCommand = Value (*)(Parser &, const Symbols &);
using Command = void (*)(Parser &, Symbols &, std::ostream &);

// Every name in these tables is taken from the user's namespace, and a new
// one breaks `vec <name> = ...` and bare `<name>` for anyone who used it as
// a variable. Keep the set small and stable.

// Commands whose result is a Value: printed by `cmd ...`, stored by
// `name = cmd ...`.
const std::unordered_map<std::string, ValueCommand> &value_commands() {
    static const std::unordered_map<std::string, ValueCommand> table = {
        {"mul", eval_mul},
        {"rref", eval_rref},
        {"inv", eval_inv},
        {"normalize_inf", eval_normalize_inf},
        {"adj", eval_adj},
    };
    return table;
}

// Commands with no storable result: definitions, numbers and reports.
const std::unordered_map<std::string, Command> &other_commands() {
    static const std::unordered_map<std::string, Command> table = {
        {"help", [](Parser &p, Symbols &, std::ostream &out) {
             handle_help(p, out);
         }},
        {"vec", [](Parser &p, Symbols &s, std::ostream &) {
             handle_vec(p, s);
         }},
        {"mat", [](Parser &p, Symbols &s, std::ostream &) {
             handle_mat(p, s);
         }},
        {"graph", [](Parser &p, Symbols &s, std::ostream &) {
             handle_graph(p, s, false);
         }},
        {"digraph", [](Parser &p, Symbols &s, std::ostream &) {
             handle_graph(p, s, true);
         }},
        {"edge", [](Parser &p, Symbols &s, std::ostream &) {
             handle_edge(p, s);
         }},
        {"dot", handle_dot},
        {"det", handle_det},
        {"print", handle_print},
        {"in_span", handle_in_span},
        {"lin_indep", handle_lin_indep},
        {"solve", handle_solve},
        // Blocks are assembled in script.cpp, so these are reached only when
        // misplaced. Listing them here also reserves the names.
        {"repeat", [](Parser &, Symbols &, std::ostream &) {
             throw std::runtime_error("repeat must start a block");
         }},
        {"end", [](Parser &, Symbols &, std::ostream &) {
             throw std::runtime_error("end without a matching repeat");
         }},
    };
    return table;
}

bool is_quit(const std::string &name) {
    return name == "quit" || name == "exit";
}

bool is_command_name(const std::string &name) {
    return value_commands().count(name) != 0 ||
           other_commands().count(name) != 0 || is_quit(name);
}

// Why `name = cmd ...` is refused for a command that is not a value command.
std::string not_storable(const std::string &cmd) {
    if (cmd == "dot" || cmd == "det") {
        return cmd + " produces a number, which cannot be stored";
    }
    if (cmd == "solve") {
        return cmd + " produces a solution set, which cannot be stored";
    }
    return cmd + " produces no value to store";
}

// value_expr ::= <value command> <args...>  |  <name>
// `first` is the expression's already-parsed leading word. This is what
// `<target> = ...` stores and what a line on its own prints, so `mul A x`
// and bare `x` print exactly what `b = mul A x` and `b = x` would store.
// Non-value commands are the caller's business: it must handle them first.
Value eval_value(const std::string &first, Parser &p, const Symbols &symbols) {
    auto cmd = value_commands().find(first);
    if (cmd != value_commands().end()) {
        return cmd->second(p, symbols);
    }
    auto it = symbols.find(first);
    if (it == symbols.end()) {
        // `rrref` alone is as likely a mistyped command as a missing name.
        throw std::runtime_error("unknown command or name: " + first);
    }
    if (!p.empty()) {
        throw std::runtime_error(first + " is a " + kind_name(it->second) +
                                 ", not a command");
    }
    return it->second;
}

// <target> = <value_expr>
// The right-hand side is evaluated in full before anything is stored, so a
// failure leaves the target untouched and `A = mul A A` reads the old A.
void handle_assignment(const std::string &target,
                       Parser &p,
                       Symbols &symbols) {
    check_name(target);
    if (p.at_literal()) {
        throw std::runtime_error("use vec or mat to define a literal: "
                                 "vec <name> = (...), mat <name> = ((...))");
    }
    std::string rhs = p.parse_identifier();
    if (is_command_name(rhs) && value_commands().count(rhs) == 0) {
        throw std::runtime_error(not_storable(rhs));
    }
    Value result = eval_value(rhs, p, symbols);
    set_symbol(symbols, target, std::move(result));
}
} // namespace

bool evaluate_line(const std::string &line,
                   std::unordered_map<std::string, Value> &symbols,
                   std::ostream &out) {
    std::string trimmed = trim(line);
    if (trimmed.empty() || trimmed[0] == '#') {
        return true;
    }

    Parser p(trimmed);
    std::string first = p.parse_identifier();

    if (p.consume('=')) {
        handle_assignment(first, p, symbols);
        return true;
    }

    const std::string &cmd = first;
    if (is_quit(cmd)) {
        p.expect_end();
        return false;
    }
    auto other_cmd = other_commands().find(cmd);
    if (other_cmd != other_commands().end()) {
        other_cmd->second(p, symbols, out);
        return true;
    }
    print_value(out, eval_value(cmd, p, symbols));
    return true;
}
