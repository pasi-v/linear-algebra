#ifndef LA_VECTOR_ALGORITHMS_HPP
#define LA_VECTOR_ALGORITHMS_HPP

#include "la/matrix.hpp"
#include "math_utils/math_utils.hpp"
#include "pivot_policy.hpp"
#include "vector.hpp"
#include <iterator>
#include <optional>

namespace la {
/**
 * @return the dot product between the vectors
 * @throws std::invalid_argument if the vector sizes don't match
 */
double dot(const Vector &, const Vector &);

/** @return the norm (length, magnitude) of the vector */
double norm(const Vector &);

/**
 * @brief infinity-norm normalize the vector by dividing its components
 * by the largest absolute value; [-4, 2] becomes [-1, 0.5]
 * @return infinity-norm normalized version of the vector
 * @throws std::domain_error for zero vector
 */
Vector normalize_inf(const Vector &);

/**
 * @return the component with the largest absolute value
 * @throws std::invalid_argument for a zero size vector
 */
double max_abs_component(const Vector &);

/**
 * @return the angle between the vectors in radians
 * @throws std::invalid_argument if the vector sizes don't match
 * @throws std::domain_error if either vector is zero length within eps
 */
double angle(const Vector &u, const Vector &v, double eps = 1e-12);

/**
 * @return the projection of v onto vector 'onto'
 * @throws std::invalid_argument if the vector sizes don't match
 */
Vector proj_onto(const Vector &onto, const Vector &v);

/**
 * @return the distance (magnitude of the difference) of the vectors
 * @throws std::invalid_argument if the vector sizes don't match
 */
double distance(const Vector &u, const Vector &v);

/** @return true if all elements are zero (within pivot tolerance), false
 * otherwise */
template <typename Range> bool is_zero(const Range &r) {
    for (double x : r)
        if (!is_zero_pivot(x))
            return false;
    return true;
}

/**
 * @return true if this is a standard basis vector, i.e. has 1 in one
 * element and the rest are zeros. */
bool is_standard_basis(const Vector &);

/** @return optional index of first non-zero element, empty if all zeroes */
template <typename Range>
std::optional<std::size_t> first_nonzero_index(const Range &r) {
    auto it = std::find_if(r.begin(), r.end(),
                           [](double x) { return !is_zero_pivot(x); });
    if (it == r.end())
        return std::nullopt; // or however you signal "not found"
    return std::distance(r.begin(), it);
}

/** @return first non-zero element, 0 if all zeros */
template <typename Range> double leading_element(const Range &r) {
    if (auto column = first_nonzero_index(r)) {
        return *std::next(r.begin(), *column);
    } else {
        return 0;
    }
}

/** @return true if leading element is 1, false otherwise */
inline bool has_leading_one(const Vector &v) {
    return math_utils::nearly_equal(leading_element(v), 1.0);
}

/**
 *  @brief Determine whether a set of vectors are linearly independent or not.
 *  @param vectors the vectors to check, sizes must be equal
 *  @return true if the vectors are linearly independent
 *  @throws std::invalid_argument if the vector sizes don't match
 */
bool are_linearly_independent(const std::vector<Vector> vectors);

} // namespace la

#endif // LA_VECTOR_ALGORITHMS_HPP
