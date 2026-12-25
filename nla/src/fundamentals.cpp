#include "nla/fundamentals.hpp"

#include <format>
#include <stdexcept>

namespace nla {

Eigen::VectorXd matvec_by_columns(const Eigen::Ref<const Eigen::MatrixXd>& A,
                                  const Eigen::Ref<const Eigen::VectorXd>& x) {
  if (A.cols() != x.size()) {
    throw std::invalid_argument(
        std::format("matvec_by_columns: A is {}x{} but x has length {}", A.rows(),
                    A.cols(), x.size()));
  }

  Eigen::VectorXd y = Eigen::VectorXd::Zero(A.rows());
  // Do not skip columns with x(j) == 0: 0 * inf and 0 * NaN must still give NaN.
  for (Eigen::Index j = 0; j < A.cols(); ++j) {
    y += x(j) * A.col(j);
  }
  return y;
}

}  // namespace nla
