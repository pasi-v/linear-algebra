# TODO

## Functionality

### Library ideas

- Multiple linear regression (see Machine Learning with R, p.184)
- from section 3.2:
  - if B is linear combination of A1...An, what are the multipliers?
  - span of matrices(A, B, ...)
  - is a matrix skew-symmetric?
  - is a matrix upper-triangular?
  - trace of a matrix
  - is A' the inverse of A?
  - is A invertible?
- from section 3.5:
  - is v in the row, col or null space of A?
  - calculate the basis or row, coll and null spaces
  - nullity(A)
  - do column vectors (n x n) form a basis for Rn?
  - is a vector in span and what are its coordinates in the span?
- from section 3.6:
  - rotate R2 vector theta degrees counter-clockwise
  - other transformations from the section


### Library bugs

- `Matrix(rows, cols)` doesn't guard `rows * cols` against `size_t` overflow: a huge size wraps to a small allocation while `rows()`/`cols()` report the full size.

### la_calc application

- take libedit into use
- walks of length k in a graph: `adj A g` gives A, but `mul` only prints its
  result, so A^k can't be computed beyond k = 2. Needs either a stored result
  (`mul A2 A A`) or a power command on top of a library `la::power(A, k)`.


## Exploration and learning

- evaluate [raylib](https://www.raylib.com)
- use it to write a graphical application to visualise 2D vector operations
    * This is also for evaluating raylib for Dead Reckoning game, and a good
      and simple target before starting the real game development.
- Read Effective C++

## Refactoring
