---
layout: post
title: "Trefethen 17 — Stability of Back Substitution"
permalink: /study/trefethen/17-stability-of-back-substitution/
math: true
toc: true
status: outline
published: false
date: 2026-09-15 00:00:00 +0900
categories: [Numerical Methods]
tags: [numerical-linear-algebra, cpp, trefethen-bau, stability-of-back]
description: "Trefethen–Bau Lecture 17 outline: back substitution and its backward-error analysis, with a planned C++ solver that handles small or zero diagonals."
note_type: numerical-method
series: trefethen-nla
series_order: 17
---

- **Reference:** Trefethen and Bau, *Numerical Linear Algebra*, Lecture 17, “Stability of Back Substitution”
- **Part:** **III — Conditioning and Stability**
- **Study focus:** Algorithm and implementation
- **Series:** [Trefethen NLA in C++]({% link study/trefethen/index.md %})

## Goal and scope

Implement an upper-triangular solve and analyze its backward error.

## Prerequisites

- [Lecture 13 — Floating Point Arithmetic]({% link _posts/trefethen/2026-09-15-trefethen-13-floating-point-arithmetic.md %})
- [Lecture 14 — Stability]({% link _posts/trefethen/2026-09-15-trefethen-14-stability.md %})
- Background: Upper-triangular linear systems

## Guiding questions

- Which perturbation of the triangular matrix explains the backward error of back substitution?
- How are small diagonal entries related to poor conditioning?

## Coverage checklist

- [ ] The back-substitution recurrence and componentwise error reasoning
- [ ] Handling singular diagonals, overflow, and input dimensions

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

**Planned target:** `nla::back_substitution` in `systems.*`

<!-- TODO: After implementation, add a source-file/commit link and a minimal usage example.
The names above describe planned work, not an existing or validated API. -->

- [ ] Define a minimal API, input checks, and failure status.
- [ ] Test small valid inputs and the boundary/failure cases relevant to this lecture.
- [ ] Align sign, phase, and permutation conventions when comparing with Eigen or another reference implementation.

## Numerical experiments

**Planned comparison:** Vary triangular-matrix size and condition number while recording forward and backward errors.

### Metrics

- Normalized triangular-system residual and backward error
- Forward error versus condition number and failure handling for a zero diagonal

Specify every norm and normalization. If a relative-error denominator is zero, also report absolute error.

### Reproduction record

<!-- TODO: Follow the series guide's reproduction checklist.
Record compiler/Eigen versions, scalar type, build flags, matrix family/size, seed,
relevant condition numbers/spectra/tolerances, commands, code commit, and raw output.
Do not invent measurements or plots for experiments that have not been run. -->

### Results and interpretation

<!-- TODO: After running the experiment, add tables/plots, expectations, observations, and explanations of any differences. -->

## Pitfalls

**Missing handling for small diagonal entries and singular matrices**

<!-- TODO: Discuss assumption violations, conditioning, rounding, and cost issues relevant to this lecture. -->

## Review and open questions

- [ ] Answer the guiding questions and reconstruct the main derivation with the book closed.
- [ ] Validate the implementation and boundary cases, and record reproduction commands.
- [ ] Record unresolved steps and the sources to consult next.

<!-- TODO: Record study dates and unresolved questions. Update status after developing the body of the note. -->

## Previous / Next

- Previous: [Lecture 16 — Stability of Householder Triangularization]({% link _posts/trefethen/2026-09-15-trefethen-16-stability-of-householder-triangularization.md %})
- Next: [Lecture 18 — Conditioning of Least Squares Problems]({% link _posts/trefethen/2026-09-15-trefethen-18-conditioning-of-least-squares-problems.md %})
