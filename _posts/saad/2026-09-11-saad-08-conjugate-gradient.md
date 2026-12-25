---
layout: post
title: "Saad 08 — Conjugate Gradient"
permalink: /study/saad/08-conjugate-gradient/
math: true
toc: true
status: outline
published: false
date: 2026-09-11 00:00:00 +0900
categories: [Solvers]
tags: [numerical-linear-algebra, iterative-methods, saad]
description: "Saad §6.7 study outline: conjugate gradients, A-conjugate directions, Krylov minimization, condition-number bounds, and eigenvalue clustering."
note_type: numerical-method
series: saad
series_order: 9
---

Source scope: Saad, 2nd ed. (2003), §6.7; §6.11.3

## Prerequisite

- [Krylov Subspaces]({% link _posts/saad/2026-09-11-saad-04-krylov-subspaces.md %})
- [Lanczos]({% link _posts/saad/2026-09-11-saad-07-lanczos.md %})
- [Inner Product Geometry]({% link _posts/linear-algebra-review/2026-09-11-linear-algebra-05-inner-product-geometry.md %})
- [Orthogonal Decomposition]({% link _posts/linear-algebra-review/2026-09-11-linear-algebra-06-orthogonal-decomposition.md %})
- [Special Matrix Classes]({% link _posts/linear-algebra-review/2026-09-11-linear-algebra-09-special-matrix-classes.md %})
- [Spectral Theorem]({% link _posts/linear-algebra-review/2026-09-11-linear-algebra-10-spectral-theorem.md %})
- [Conditioning]({% link _posts/linear-algebra-review/2026-09-11-linear-algebra-13-conditioning.md %})

Dependency: [07]({% link _posts/saad/2026-09-11-saad-07-lanczos.md %}) → 08 → [09]({% link _posts/saad/2026-09-11-saad-09-preconditioning.md %})

## Problem being solved

## Required definitions

### SPD assumption

### $A$-inner product

### Conjugate directions

## Derivation

## Main theorem / property

### Krylov characterization

### Minimization property

### Exact-arithmetic termination

## Proofs / Proof ideas

## Algorithm

## Convergence

### Error and residual

### Convergence bound

### Condition number dependence

### Eigenvalue clustering

## Examples / Counterexamples

## Numerical interpretation

## Implementation issues

### Finite precision

### Stopping criteria

### Residual replacement

## Existing notes / Project connections

- [Existing CG note — read the in-text revision guidance first]({% link _posts/2026-02-09-conjugate-gradient.md %})

## Connection to next topic

- [Preconditioning]({% link _posts/saad/2026-09-11-saad-09-preconditioning.md %})

## Questions

## Final reconstruction
