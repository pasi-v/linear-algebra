#include "doctest/doctest.h"

#include "helpers.hpp"

TEST_CASE("evaluator can define vectors and compute dot product") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("vec a = [1, 2, 3]", symbols).err.empty());
    CHECK(run_line("vec b = [4, 5, 6]", symbols).err.empty());

    auto result = run_line("dot a b", symbols);
    CHECK(result.err.empty());
    CHECK(result.out == "32\n");
}

TEST_CASE("evaluator can define matrices and compute determinant") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat M = [[1,2],[3,4]]", symbols).err.empty());

    auto result = run_line("det M", symbols);
    CHECK(result.err.empty());
    CHECK(result.out == "-2\n");
}

TEST_CASE("evaluator reports unknown symbols") {
    std::unordered_map<std::string, Value> symbols;
    auto result = run_line("dot a b", symbols);
    CHECK(result.out.empty());
    CHECK(contains(result.err, "unknown symbol"));
}

TEST_CASE("evaluator can compute rref of a matrix") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat M = [[2, 1, -1], [-3, -1, 2], [-2, 1, 2]]", symbols).err.empty());

    auto result = run_line("rref M", symbols);
    CHECK(result.err.empty());
    // Should produce identity matrix
    CHECK(contains(result.out, "[ 1, 0, 0 ]"));
    CHECK(contains(result.out, "[ 0, 1, 0 ]"));
    CHECK(contains(result.out, "[ 0, 0, 1 ]"));
}

TEST_CASE("evaluator rref preserves identity matrix") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat I = [[1, 0, 0], [0, 1, 0], [0, 0, 1]]", symbols).err.empty());

    auto result = run_line("rref I", symbols);
    CHECK(result.err.empty());
    CHECK(contains(result.out, "[ 1, 0, 0 ]"));
    CHECK(contains(result.out, "[ 0, 1, 0 ]"));
    CHECK(contains(result.out, "[ 0, 0, 1 ]"));
}

TEST_CASE("evaluator rref handles singular matrix") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat S = [[1, 2], [2, 4]]", symbols).err.empty());

    auto result = run_line("rref S", symbols);
    CHECK(result.err.empty());
    // Should have one pivot row
    CHECK(contains(result.out, "[ 1, 2 ]"));
    CHECK(contains(result.out, "[ 0, 0 ]"));
}

TEST_CASE("evaluator rref rejects non-matrix") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("vec v = [1, 2, 3]", symbols).err.empty());

    auto result = run_line("rref v", symbols);
    CHECK(result.out.empty());
    CHECK(contains(result.err, "rref expects a matrix"));
}

TEST_CASE("evaluator can compute the inverse of an invertible matrix") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat M = [[2, 1], [1, 1]]", symbols).err.empty());

    auto result = run_line("inv M", symbols);
    CHECK(result.err.empty());
    // Inverse of [[2,1],[1,1]] is [[1,-1],[-1,2]]
    CHECK(contains(result.out, "[ 1, -1 ]"));
    CHECK(contains(result.out, "[ -1, 2 ]"));
}

TEST_CASE("evaluator reports a singular matrix as not invertible") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat S = [[1, 2], [2, 4]]", symbols).err.empty());

    auto result = run_line("inv S", symbols);
    CHECK(result.out.empty());
    CHECK(contains(result.err, "inv: S is not invertible"));
}

TEST_CASE("evaluator inv rejects a non-square matrix") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat R = [[1, 2, 3], [4, 5, 6]]", symbols).err.empty());

    auto result = run_line("inv R", symbols);
    CHECK(result.out.empty());
    CHECK(contains(result.err, "must be square"));
}

TEST_CASE("evaluator inv rejects non-matrix") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("vec v = [1, 2, 3]", symbols).err.empty());

    auto result = run_line("inv v", symbols);
    CHECK(result.out.empty());
    CHECK(contains(result.err, "inv expects a matrix"));
}

TEST_CASE("evaluator lin_indep returns true for independent vectors") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("vec a = [1, 0, 0]", symbols).err.empty());
    CHECK(run_line("vec b = [0, 1, 0]", symbols).err.empty());
    CHECK(run_line("vec c = [0, 0, 1]", symbols).err.empty());

    auto result = run_line("lin_indep a b c", symbols);
    CHECK(result.err.empty());
    CHECK(result.out == "true\n");
}

TEST_CASE("evaluator lin_indep returns false for dependent vectors") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("vec a = [1, 2, 3]", symbols).err.empty());
    CHECK(run_line("vec b = [2, 4, 6]", symbols).err.empty());

    auto result = run_line("lin_indep a b", symbols);
    CHECK(result.err.empty());
    CHECK(result.out == "false\n");
}

TEST_CASE("evaluator lin_indep requires at least one vector") {
    std::unordered_map<std::string, Value> symbols;
    auto result = run_line("lin_indep", symbols);
    CHECK(result.out.empty());
    CHECK(contains(result.err, "at least one vector"));
}

TEST_CASE("evaluator lin_indep rejects non-vector arguments") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("vec a = [1, 0]", symbols).err.empty());
    CHECK(run_line("mat M = [[1, 0], [0, 1]]", symbols).err.empty());

    auto result = run_line("lin_indep a M", symbols);
    CHECK(result.out.empty());
    CHECK(contains(result.err, "must be a vector"));
}

TEST_CASE("evaluator lin_indep reports mismatched vector sizes") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("vec a = [1, 2]", symbols).err.empty());
    CHECK(run_line("vec b = [1, 2, 3]", symbols).err.empty());

    auto result = run_line("lin_indep a b", symbols);
    CHECK(result.out.empty());
    CHECK(!result.err.empty());
}

TEST_CASE("evaluator lin_indep returns true for independent matrices") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat A = [[1, 0], [0, 0]]", symbols).err.empty());
    CHECK(run_line("mat B = [[0, 1], [0, 0]]", symbols).err.empty());
    CHECK(run_line("mat C = [[0, 0], [1, 0]]", symbols).err.empty());

    auto result = run_line("lin_indep A B C", symbols);
    CHECK(result.err.empty());
    CHECK(result.out == "true\n");
}

TEST_CASE("evaluator lin_indep returns false for dependent matrices") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat A = [[1, 2], [3, 4]]", symbols).err.empty());
    CHECK(run_line("mat B = [[2, 4], [6, 8]]", symbols).err.empty());

    auto result = run_line("lin_indep A B", symbols);
    CHECK(result.err.empty());
    CHECK(result.out == "false\n");
}

TEST_CASE("evaluator lin_indep returns true for a single nonzero matrix") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat A = [[1, 0], [0, 0]]", symbols).err.empty());

    auto result = run_line("lin_indep A", symbols);
    CHECK(result.err.empty());
    CHECK(result.out == "true\n");
}

TEST_CASE("evaluator lin_indep returns false for the zero matrix") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat Z = [[0, 0], [0, 0]]", symbols).err.empty());

    auto result = run_line("lin_indep Z", symbols);
    CHECK(result.err.empty());
    CHECK(result.out == "false\n");
}

TEST_CASE("evaluator lin_indep rejects mixing matrices and vectors") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat M = [[1, 0], [0, 1]]", symbols).err.empty());
    CHECK(run_line("vec a = [1, 0]", symbols).err.empty());

    auto result = run_line("lin_indep M a", symbols);
    CHECK(result.out.empty());
    CHECK(contains(result.err, "cannot mix"));
}

TEST_CASE("evaluator lin_indep reports mismatched matrix sizes") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat A = [[1, 0], [0, 1]]", symbols).err.empty());
    CHECK(run_line("mat B = [[1, 0, 0], [0, 1, 0]]", symbols).err.empty());

    auto result = run_line("lin_indep A B", symbols);
    CHECK(result.out.empty());
    CHECK(!result.err.empty());
}

TEST_CASE("evaluator solve A|b") {
    SUBCASE("unique solution") {
        std::unordered_map<std::string, Value> symbols;
        CHECK(run_line("mat A = [[0, 2, 3], [2, 3, 1], [1, -1, -2]]", symbols).err.empty());
        CHECK(run_line("vec b = [8, 5, -5]", symbols).err.empty());

        auto result = run_line("solve A b", symbols);
        CHECK(result.out == "[ 0, 1, 2 ]\n");
        CHECK(result.err.empty());
    }

    SUBCASE("no solution") {
        std::unordered_map<std::string, Value> symbols;
        CHECK(run_line("mat A = [[1, -1, 2], [1, 2, -1], [0, 2, -2]]", symbols).err.empty());
        CHECK(run_line("vec b = [3, -3, 1]", symbols).err.empty());

        auto result = run_line("solve A b", symbols);
        CHECK(result.out == "no solution\n");
        CHECK(result.err.empty());
    }

    SUBCASE("infinite solutions") {
        std::unordered_map<std::string, Value> symbols;
        CHECK(run_line("mat A = [[1, -1, -1, 2], [2, -2, -1, 3], [-1, 1, -1, 0]]", symbols).err.empty());
        CHECK(run_line("vec b = [1, 3, -3]", symbols).err.empty());

        auto result = run_line("solve A b", symbols);
        CHECK(contains(result.out, "particular: [ 2, 0, 1, 0 ]"));
        CHECK(contains(result.out, "directions: [ [ 1, 1, 0, 0 ], [ -1, 0, 1, 1 ] ]"));
        CHECK(result.err.empty());
    }

    SUBCASE("evaluator rejects unknown A") {
        std::unordered_map<std::string, Value> symbols;
        CHECK(run_line("mat A = [[1, -1, -1, 2], [2, -2, -1, 3], [-1, 1, -1, 0]]", symbols).err.empty());

        auto result = run_line("solve M b", symbols);  // M instead of A
        CHECK(contains(result.err, "unknown symbol"));
    }

    SUBCASE("evaluator rejects unknown b") {
        std::unordered_map<std::string, Value> symbols;
        CHECK(run_line("mat A = [[1, -1, -1, 2], [2, -2, -1, 3], [-1, 1, -1, 0]]", symbols).err.empty());
        CHECK(run_line("vec b = [1, 3, -3]", symbols).err.empty());

        auto result = run_line("solve A v", symbols);  // v instead of b
        CHECK(contains(result.err, "unknown symbol"));
    }

    SUBCASE("evaluator rejects non-matrix A") {
        std::unordered_map<std::string, Value> symbols;
        CHECK(run_line("vec a = [1, 3, -3]", symbols).err.empty());
        CHECK(run_line("vec b = [1, 3, -3]", symbols).err.empty());

        auto result = run_line("solve a b", symbols);  // a is vec, not mat
        CHECK(contains(result.err, "must be a matrix"));
    }

    SUBCASE("evaluator rejects non-vector b") {
        std::unordered_map<std::string, Value> symbols;
        CHECK(run_line("mat A = [[1, -1, 2], [1, 2, -1], [0, 2, -2]]", symbols).err.empty());
        CHECK(run_line("mat B = [[1, -1, 2], [1, 2, -1], [0, 2, -2]]", symbols).err.empty());

        auto result = run_line("solve A B", symbols);  // B is mat, not vec
        CHECK(contains(result.err, "must be a vector"));
    }
}

TEST_CASE("evaluator matrix multiplication") {
    std::unordered_map<std::string, Value> symbols;

    SUBCASE("happy path") {
        CHECK(run_line("mat A = [[1, 3, -1], [-2, -1, 1]]", symbols).err.empty());
        CHECK(run_line("mat B = [[-4, 0, 3, -1], [5, -2, -1, 1], [-1, 2, 0, 6]]", symbols).err.empty());

        auto result = run_line("mul A B", symbols);
        CHECK(result.err.empty());
        CHECK(result.out == "[ [ 12, -8, 0, -4 ]\n[ 2, 4, -5, 7 ] ]\n");
    }

    SUBCASE("rejects unknown symbol") {
        CHECK(run_line("mat A = [[1, 3, -1], [-2, -1, 1]]", symbols).err.empty());

        auto result = run_line("mul A B", symbols);
        CHECK(contains(result.err, "unknown symbol"));
    }

    SUBCASE("rejects non-matrices") {
        CHECK(run_line("vec a = [1, 3, -3]", symbols).err.empty());
        CHECK(run_line("mat B = [[-4, 0, 3, -1], [5, -2, -1, 1], [-1, 2, 0, 6]]", symbols).err.empty());

        auto result = run_line("mul a B", symbols);
        CHECK(contains(result.err, "mul: a must be a matrix"));
    }
}

TEST_CASE("evaluator matrix-vector multiplication") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("mat A = ((0, 1, 1, 1), (1, 0, 1, 1), (1, 1, 0, 1), "
                   "(1, 1, 1, 0))",
                   symbols)
              .err.empty());

    SUBCASE("multiplies a matrix by a column vector") {
        CHECK(run_line("vec x = [4, 2, 1, 1]", symbols).err.empty());

        auto result = run_line("mul A x", symbols);
        CHECK(result.err.empty());
        CHECK(result.out == "[ 4, 6, 7, 7 ]\n");
    }

    SUBCASE("non-square matrix maps R^n to R^m") {
        CHECK(run_line("mat B = [[1, 2, 3], [4, 5, 6]]", symbols).err.empty());
        CHECK(run_line("vec y = [1, 0, -1]", symbols).err.empty());

        auto result = run_line("mul B y", symbols);
        CHECK(result.err.empty());
        CHECK(result.out == "[ -2, -2 ]\n");
    }

    SUBCASE("rejects vector length not matching matrix columns") {
        CHECK(run_line("vec z = [1, 2, 3]", symbols).err.empty());

        auto result = run_line("mul A z", symbols);
        CHECK(result.out.empty());
        CHECK(contains(result.err, "must match"));
    }

    SUBCASE("rejects vector times matrix") {
        CHECK(run_line("vec x = [4, 2, 1, 1]", symbols).err.empty());

        auto result = run_line("mul x A", symbols);
        CHECK(contains(result.err, "mul: x must be a matrix"));
    }
}

TEST_CASE("evaluator accepts parentheses in literals") {
    std::unordered_map<std::string, Value> symbols;

    SUBCASE("vector") {
        CHECK(run_line("vec v = (1, 2, 3)", symbols).err.empty());
        CHECK(run_line("print v", symbols).out == "[ 1, 2, 3 ]\n");
    }

    SUBCASE("matrix") {
        CHECK(run_line("mat M = ((1, 2), (3, 4))", symbols).err.empty());
        CHECK(run_line("det M", symbols).out == "-2\n");
    }

    SUBCASE("mismatched brackets are an error") {
        auto result = run_line("vec v = (1, 2]", symbols);
        CHECK(contains(result.err, "expected ')' to end vector literal"));
        CHECK(symbols.count("v") == 0);
    }
}

TEST_CASE("evaluator normalize_inf") {
    std::unordered_map<std::string, Value> symbols;

    SUBCASE("divides by the largest absolute value") {
        CHECK(run_line("vec v = [-2, 4, 1]", symbols).err.empty());

        auto result = run_line("normalize_inf v", symbols);
        CHECK(result.err.empty());
        CHECK(result.out == "[ -0.5, 1, 0.25 ]\n");
    }

    SUBCASE("a negative largest component stays negative") {
        CHECK(run_line("vec v = [2, -4]", symbols).err.empty());

        CHECK(run_line("normalize_inf v", symbols).out == "[ 0.5, -1 ]\n");
    }

    SUBCASE("stores its result and can overwrite its operand") {
        CHECK(run_line("vec v = [3, 6, 0]", symbols).err.empty());

        auto result = run_line("v = normalize_inf v", symbols);
        CHECK(result.err.empty());
        CHECK(result.out.empty());
        REQUIRE(symbols.at("v").is_vector());
        CHECK(run_line("print v", symbols).out == "[ 0.5, 1, 0 ]\n");
    }

    SUBCASE("rejects the zero vector") {
        CHECK(run_line("vec z = [0, 0, 0]", symbols).err.empty());

        auto result = run_line("normalize_inf z", symbols);
        CHECK(result.out.empty());
        CHECK(contains(result.err, "zero vector"));
    }

    SUBCASE("a failed assignment leaves the target untouched") {
        CHECK(run_line("vec z = [0, 0]", symbols).err.empty());

        CHECK_FALSE(run_line("z = normalize_inf z", symbols).err.empty());
        CHECK(run_line("print z", symbols).out == "[ 0, 0 ]\n");
    }

    SUBCASE("rejects a matrix") {
        CHECK(run_line("mat M = [[1, 2], [3, 4]]", symbols).err.empty());

        auto result = run_line("normalize_inf M", symbols);
        CHECK(result.out.empty());
        CHECK(contains(result.err, "normalize_inf: M must be a vector"));
    }

    SUBCASE("rejects unknown symbol") {
        auto result = run_line("normalize_inf nope", symbols);
        CHECK(contains(result.err, "unknown symbol: nope"));
    }

    SUBCASE("is a reserved name") {
        auto result = run_line("vec normalize_inf = [1, 2]", symbols);
        CHECK(contains(result.err, "is a command and cannot be a name"));
    }
}

TEST_CASE("a bare name prints its value") {
    std::unordered_map<std::string, Value> symbols;
    CHECK(run_line("vec x = [1, 2, 3]", symbols).err.empty());
    CHECK(run_line("mat A = [[1, 2], [3, 4]]", symbols).err.empty());
    CHECK(run_line("graph g 2", symbols).err.empty());

    SUBCASE("vectors, matrices and graphs print like print <name>") {
        for (const char *name : {"x", "A", "g"}) {
            CAPTURE(name);
            auto bare = run_line(name, symbols);
            auto printed = run_line(std::string("print ") + name, symbols);
            CHECK(bare.err.empty());
            CHECK(bare.out == printed.out);
        }
        CHECK(run_line("x", symbols).out == "[ 1, 2, 3 ]\n");
    }

    SUBCASE("surrounding whitespace is ignored") {
        CHECK(run_line("   x  ", symbols).out == "[ 1, 2, 3 ]\n");
    }

    SUBCASE("an unknown name could be a mistyped command") {
        auto result = run_line("rrref", symbols);
        CHECK(result.out.empty());
        CHECK(contains(result.err, "unknown command or name: rrref"));
    }

    SUBCASE("an unknown first word with arguments") {
        auto result = run_line("rrref A", symbols);
        CHECK(result.out.empty());
        CHECK(contains(result.err, "unknown command or name: rrref"));
    }

    SUBCASE("a name followed by more input is not a command") {
        auto result = run_line("A x", symbols);
        CHECK(result.out.empty());
        CHECK(contains(result.err, "A is a matrix, not a command"));

        CHECK(contains(run_line("x A", symbols).err,
                       "x is a vector, not a command"));
        CHECK(contains(run_line("g 1", symbols).err,
                       "g is a graph, not a command"));
    }

    SUBCASE("commands without arguments are still commands") {
        CHECK(run_line("help", symbols).err.empty());
        CHECK_FALSE(run_line("quit", symbols).keep_running);
    }
}
