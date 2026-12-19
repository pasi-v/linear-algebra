#include "la/vector_algorithms.hpp"
#include "la/matrix.hpp"
#include "la/matrix_algorithms.hpp"
#include "la/pivot_info.hpp"
#include "la/vector.hpp"
#include <algorithm>
#include <cmath>

namespace la {
double dot(const Vector &u, const Vector &v) {
    if (u.size() != v.size())
        throw std::invalid_argument("Vector sizes must match for dot product");

    double result = 0.0;

    for (std::size_t i = 0; i < u.size(); i++)
        result += u[i] * v[i];

    return result;
}

double norm(const Vector &v) { return std::sqrt(dot(v, v)); }

double max_abs_component(const Vector &v) {
    if (v.size() == 0) {
        throw std::invalid_argument("v must have at least one component");
    }

    double maximum = 0.0;
    for (std::size_t i = 0; i < v.size(); i++) {
        if (std::abs(maximum) < std::abs(v[i])) {
            maximum = v[i];
        }
    }
    return maximum;
}

Vector normalize_inf(const Vector &v) {
    // is_zero returns true for a zero-size vector, so this check should
    // be present even when max_abs_component tests it too.
    if (v.size() == 0) {
        throw std::invalid_argument("v must have at least one component");
    }

    if (is_zero(v)) {
        throw std::domain_error("normalize_inf not defined for zero vector");
    }

    return v * (1.0 / std::abs(max_abs_component(v)));
}

double angle(const Vector &u, const Vector &v, double eps) {
    // Simple implementation is:
    // return acos(dot_product(v) / (length() * v.length()));
    // But acos needs to be clamped to [-1, 1] without rounding errors drifting
    // it out
    const double asq = dot(u, u);
    const double bsq = dot(v, v);

    // Use squared tolerance to avoid an extra sqrt.
    const double tol2 = eps * eps;
    if (asq <= tol2 || bsq <= tol2) {
        throw std::domain_error("angle: undefined for zero-length vector");
    }

    const double denom = std::sqrt(asq * bsq);
    double cos_theta = dot(u, v) / denom;
    cos_theta = std::clamp(cos_theta, -1.0, 1.0);

    return std::acos(cos_theta);
}

Vector proj_onto(const Vector &onto, const Vector &v) {
    return onto * (dot(onto, v) / dot(onto, onto));
}

double distance(const Vector &u, const Vector &v) { return norm(u - v); }

bool is_standard_basis(const Vector &v) {
    bool one_found = false;
    for (std::size_t i = 0; i < v.size(); i++) {
        auto elem = v[i];
        if (elem != 0 && elem != 1) {
            return false; // only ones and zeros allowed
        }
        if (elem == 0) {
            continue; // keep on looking
        } else {      // elem is 1, check if we already have found a 1
            if (one_found) {
                return false; // another 1, not allowed
            } else {
                one_found = true;
            }
        }
    }

    return one_found;
}

bool are_linearly_independent(const std::vector<Vector> vectors) {
    const Matrix A = from_cols(vectors);
    return rank(A) == vectors.size();
}
} // namespace la
