#pragma once

#include <Eigen/Core>

namespace nla {

/// Computes y = A x as a linear combination of the columns of A:
///
///     y = x_1 a_1 + x_2 a_2 + ... + x_n a_n        (Trefethen & Bau, Lecture 1)
///
/// `Eigen::Ref<const ...>` is a read-only view. Column-major matrices, blocks of
/// them and `Eigen::Map`s bind without a copy. Anything with another memory layout
/// (a row-major matrix, an unevaluated expression) is first copied into a temporary.
///
/// The result is a new vector, so `x = matvec_by_columns(A, x)` is safe.
/// An m-by-0 matrix gives the zero vector of length m (the empty sum), and a
/// 0-by-n matrix gives a vector of length 0.
///
/// @throws std::invalid_argument if A.cols() != x.size(), in every build type.
[[nodiscard]] Eigen::VectorXd matvec_by_columns(
    const Eigen::Ref<const Eigen::MatrixXd>& A,
    const Eigen::Ref<const Eigen::VectorXd>& x);

}  // namespace nla
