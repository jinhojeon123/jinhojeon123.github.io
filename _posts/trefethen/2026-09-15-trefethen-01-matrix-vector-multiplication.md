---
layout: post
title: "Trefethen 01 — Matrix-Vector Multiplication"
permalink: /study/trefethen/01-matrix-vector-multiplication/
math: true
toc: true
status: outline
published: false
date: 2026-09-15 00:00:00 +0900
categories: [Numerical Methods]
tags: [numerical-linear-algebra, cpp, trefethen-bau, matrix-vector-multiplication]
description: "Trefethen–Bau Lecture 1 outline: matrix-vector products as combinations of columns, dimensions and operation counts, and a planned C++ check against Eigen."
note_type: numerical-method
series: trefethen-nla
series_order: 1
---

- **Reference:** Trefethen and Bau, *Numerical Linear Algebra*, Lecture 1, “Matrix-Vector Multiplication”
- **Part:** **I — Fundamentals**
- **Study focus:** Algorithm and implementation
- **Series:** [Trefethen NLA in C++]({% link study/trefethen/index.md %})

## Goal and scope

Interpret and implement Ax as a linear combination of columns. Distinguish it from the outer-product expansion of AB, and explain the dimensions and computation order.

## Prerequisites

- Background: Matrix and vector dimensions, linear combinations, and the definition of matrix multiplication

## Guiding questions

- In the column expansion of Ax, what coefficient multiplies each column?
- How does the outer-product expansion of AB differ from the column expansion of Ax?

## Coverage checklist

- [ ] Column accumulation versus row-wise inner products
- [ ] Output dimensions and multiplication/addition counts for rectangular inputs

## Mathematical development

### Setup and notation

<!-- TODO: Specify dimensions, the scalar field, relevant rank/structure assumptions, and norms. -->

### Definitions and results

<!-- TODO: State the assumptions and conclusions of the main results separately, in your own words. -->

### Derivation and examples

<!-- TODO: Derive the key identity or proof sketch, then add small examples and boundary cases. -->

## Algorithm and cost

<!-- Fill in the procedure for this lecture. Direct methods do not need an artificial iterative stopping criterion. -->

- [ ] Specify input/output dimensions and required assumptions.
- [ ] Derive the main updates and work through a small example by hand.
- [ ] Define stopping/failure conditions or inputs for which the factorization is unavailable.
- [ ] Distinguish operation counts, additional storage, and reusable factorizations.

## C++ implementation plan

**Implemented target:** `nla::matvec_by_columns` in `fundamentals.*`:
[header](https://github.com/jinhojeon123/jinhojeon123.github.io/blob/ad40e381b171ae905280ad1bbe9266f50aeec078/nla/include/nla/fundamentals.hpp) ·
[source](https://github.com/jinhojeon123/jinhojeon123.github.io/blob/ad40e381b171ae905280ad1bbe9266f50aeec078/nla/src/fundamentals.cpp) ·
[tests](https://github.com/jinhojeon123/jinhojeon123.github.io/blob/ad40e381b171ae905280ad1bbe9266f50aeec078/nla/tests/fundamentals_test.cpp)

```cpp
[[nodiscard]] Eigen::VectorXd matvec_by_columns(
    const Eigen::Ref<const Eigen::MatrixXd>& A,
    const Eigen::Ref<const Eigen::VectorXd>& x);
```

The core is the column expansion, one column per iteration:

```cpp
Eigen::VectorXd y = Eigen::VectorXd::Zero(A.rows());
for (Eigen::Index j = 0; j < A.cols(); ++j) {
  y += x(j) * A.col(j);
}
return y;
```

Minimal usage:

```cpp
#include <iostream>
#include "nla/fundamentals.hpp"

int main() {
  Eigen::MatrixXd A(3, 2);
  A << 1, 4,
       2, 5,
       3, 6;
  Eigen::VectorXd x(2);
  x << 2, -1;
  std::cout << nla::matvec_by_columns(A, x) << '\n';  // -2, -1, 0
}
```

- [x] Define a minimal API, input checks, and failure status.
  - `Eigen::Ref<const ...>` views the inputs without modifying them. Column-major
    matrices, their blocks, and `Eigen::Map`s are not copied; a row-major matrix or
    an unevaluated expression is first copied into a temporary.
  - If `A.cols() != x.size()`, the function throws `std::invalid_argument` with both
    sizes in the message. Eigen's own size checks are assertions, which `NDEBUG` removes.
  - The result is a new vector, so `x = nla::matvec_by_columns(A, x)` is safe.
- [x] Test small valid inputs and the boundary/failure cases relevant to this lecture.
  - Exact small products, unit vectors, five shapes compared with Eigen, mismatched
    sizes, empty matrices, read-only views, assignment back to `x`, and NaN propagation.
  - The Eigen comparison uses an entrywise bound: each product is within
    $\gamma_n \lvert A\rvert\lvert x\rvert$ of the exact one, with $\gamma_n = nu/(1-nu)$ and
    unit roundoff $u$, so two computed products differ by at most twice that.
- [x] Align sign, phase, and permutation conventions when comparing with Eigen or another reference implementation.
  - Nothing to align here: $Ax$ is uniquely determined.

## Numerical experiments

**Comparison:** Compare errors against Eigen `A * x` and execution times across matrix sizes.

### Metrics

- Absolute and relative 2-norm errors against Eigen
- Execution time and temporary memory use as matrix size varies

Specify every norm and normalization. If a relative-error denominator is zero, also report absolute error.

### Reproduction record

| Item | Value |
|---|---|
| Code | [`l01_matvec.cpp`](https://github.com/jinhojeon123/jinhojeon123.github.io/blob/ad40e381b171ae905280ad1bbe9266f50aeec078/nla/experiments/l01_matvec.cpp) at commit [`ad40e38`](https://github.com/jinhojeon123/jinhojeon123.github.io/commit/ad40e381b171ae905280ad1bbe9266f50aeec078) |
| Compiler, Eigen | GCC 13.3.0, Eigen 5.0.1 |
| Build flags | `-O3 -DNDEBUG`, baseline x86-64 (SSE2, no `-march=native`), one thread |
| Machine | Virtual machine, Intel Xeon at 2.10 GHz, Linux; 48 KiB L1d and 2 MiB L2 per core |
| Scalar type | `double`, $u \approx 1.11\times 10^{-16}$ |
| Input | Entries uniform on $(-1,1)$ from `std::mt19937_64`, seed 20260915 |
| Timing | Median of 21 batches of at least 5 ms, methods alternated; result allocation included, input generation excluded |
| Raw output | [Runs 1–3](https://github.com/jinhojeon123/jinhojeon123.github.io/tree/main/nla/results) |

Condition numbers, spectra, and tolerances do not apply: nothing is solved or iterated.

```bash
cd nla
cmake --preset release && cmake --build --preset release && ctest --preset release
./build/release/experiments/l01_matvec
```

### Results and interpretation

The error columns are $\|\hat y - y_E\|_2$ and $\|\hat y - y_E\|_2 / \|y_E\|_2$, where $\hat y$ is our
result and $y_E$ is Eigen's `A * x`. Both are computed in `double`, so this measures
their disagreement, not the error against the exact product. No denominator was zero.

Times are from run 1. The last column gives the range of the time ratio, ours
divided by Eigen's, over the three runs.

| $m \times n$ | Absolute | Relative | Ours (µs) | Eigen (µs) | Ratio, 3 runs |
|---:|---:|---:|---:|---:|---:|
| 16 × 16 | 0 | 0 | 0.113 | 0.058 | 1.91–1.95 |
| 64 × 64 | 0 | 0 | 1.67 | 0.531 | 3.14–3.22 |
| 256 × 256 | 4.17e-14 | 5.32e-16 | 16.5 | 9.65 | 1.59–1.71 |
| 1024 × 1024 | 3.80e-13 | 1.09e-15 | 451 | 400 | 1.13–1.20 |
| 4096 × 4096 | 3.23e-12 | 2.33e-15 | 11840 | 10856 | 1.08–1.09 |
| 4096 × 64 | 0 | 0 | 78.8 | 126 | 0.63–0.68 |
| 4032 × 64 | 0 | 0 | 78.6 | 65.7 | 1.20–1.40 |
| 64 × 4096 | 3.18e-13 | 1.94e-15 | 102 | 86.2 | 1.19–1.30 |

**Memory.** Each product requested exactly $8m$ bytes from the heap with both methods.
That is the result vector, so neither method allocated a heap temporary.

**Agreement.** The relative difference stays within a few multiples of $u$ and grows
slowly with $n$. It is exactly zero for $n \le 64$ because of the order of summation.
In Eigen 5.0.1's
[column-major kernel](https://gitlab.com/libeigen/eigen/-/blob/5.0.1/Eigen/src/Core/products/GeneralMatrixVector.h),
a product with fewer than 128 columns adds the terms in the same order as our loop.
With more columns it sums groups of 4 or 16 columns first, which rounds differently.

**Time.** Our loop loads and stores all of $y$ once per column. Eigen keeps several
entries of $y$ in registers while it sweeps a group of columns, so it does less memory
traffic on $y$. This is consistent with its lead at small sizes. From $n = 1024$ the matrix
(8 MiB) no longer fits in L2, and the gap narrows, which suggests that reading $A$ dominates.

The 4096 × 64 case goes the other way: Eigen is slower there. It sweeps all 64 columns
for a few rows at a time, and entries in the same row are 32 KiB apart. All 64 of them
then compete for one set of the L1 cache, which holds only 12 lines. With 4032 rows
the entries spread over many sets, and Eigen's time falls from 126 to 65.7 µs while ours stays the
same. That supports cache conflicts as the cause, although no cache counters were read.

**Limits.** The timings come from one shared virtual machine and baseline SSE2 code.
Other machines or `-march=native` can change the ratios. Small sizes are also sensitive to
the build: before the 4032 × 64 case was added to the program, the same library code
measured about 0.96 µs at 64 × 64 instead of 1.67 µs. The cause was not investigated.
The ratios at small sizes are therefore rough.

## Pitfalls

**Dimension mismatches, aliasing, and unnecessary temporary objects**

<!-- TODO: Discuss assumption violations, conditioning, rounding, and cost issues relevant to this lecture. -->

## Review and open questions

- [ ] Answer the guiding questions and reconstruct the main derivation with the book closed.
- [ ] Validate the implementation and boundary cases, and record reproduction commands.
- [ ] Record unresolved steps and the sources to consult next.

<!-- TODO: Record study dates and unresolved questions. Update status after developing the body of the note. -->

## Previous / Next

- Previous: [Linear Algebra Review]({% link study/linear-algebra/index.md %}) — first lecture in this series
- Next: [Lecture 02 — Orthogonal Vectors and Matrices]({% link _posts/trefethen/2026-09-15-trefethen-02-orthogonal-vectors-and-matrices.md %})
