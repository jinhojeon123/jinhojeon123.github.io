#include "nla/fundamentals.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_exception.hpp>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

namespace {

using Eigen::Index;
using Eigen::MatrixXd;
using Eigen::VectorXd;

MatrixXd random_matrix(Index rows, Index cols, std::mt19937_64& rng) {
  std::uniform_real_distribution<double> uniform(-1.0, 1.0);
  return MatrixXd::NullaryExpr(rows, cols, [&] { return uniform(rng); });
}

// Integer entries this small are exact in double, so == is the right comparison.
MatrixXd small_matrix() {
  MatrixXd A(3, 2);
  A << 1, 4,  //
      2, 5,   //
      3, 6;
  return A;
}

}  // namespace

TEST_CASE("matvec_by_columns combines the columns with weights x", "[matvec]") {
  const MatrixXd A = small_matrix();
  const VectorXd x{{2.0, -1.0}};

  // 2 * (1, 2, 3) - 1 * (4, 5, 6)
  const VectorXd expected{{-2.0, -1.0, 0.0}};
  CHECK(nla::matvec_by_columns(A, x) == expected);
}

TEST_CASE("matvec_by_columns maps the j-th unit vector to column j", "[matvec]") {
  const MatrixXd A = small_matrix();
  for (Index j = 0; j < A.cols(); ++j) {
    CHECK(nla::matvec_by_columns(A, VectorXd::Unit(A.cols(), j)) == A.col(j));
  }
}

TEST_CASE("matvec_by_columns agrees with Eigen up to rounding", "[matvec]") {
  struct Shape {
    Index rows;
    Index cols;
  };
  const auto [rows, cols] =
      GENERATE(Shape{1, 1}, Shape{1, 50}, Shape{50, 1}, Shape{37, 101}, Shape{101, 37});
  CAPTURE(rows, cols);

  std::mt19937_64 rng(20260915);
  const MatrixXd A = random_matrix(rows, cols, rng);
  const VectorXd x = random_matrix(cols, 1, rng);

  // Each computed product is within gamma_n |A| |x| of the exact one, for any
  // summation order, where gamma_n = n u / (1 - n u) and u is the unit roundoff.
  // Two computed products therefore differ by at most twice that, entry by entry.
  const double nu =
      static_cast<double>(cols) * std::numeric_limits<double>::epsilon() / 2;
  const VectorXd bound = 2 * nu / (1 - nu) * (A.cwiseAbs() * x.cwiseAbs());
  const VectorXd difference = nla::matvec_by_columns(A, x) - A * x;
  // Allow for the rounding made while evaluating the bound and difference.
  CHECK((difference.cwiseAbs().array() <= 1.01 * bound.array()).all());
}

TEST_CASE("matvec_by_columns rejects mismatched dimensions", "[matvec][errors]") {
  const MatrixXd A = small_matrix();  // 3x2
  // A vector of length 3 fits A^T, a common mistake.
  const Index wrong_size = GENERATE(0, 1, 3);
  const VectorXd x = VectorXd::Ones(wrong_size);
  CHECK_THROWS_AS(nla::matvec_by_columns(A, x), std::invalid_argument);
}

TEST_CASE("matvec_by_columns names the offending sizes", "[matvec][errors]") {
  CHECK_THROWS_WITH(nla::matvec_by_columns(small_matrix(), VectorXd::Ones(3)),
                    "matvec_by_columns: A is 3x2 but x has length 3");
}

TEST_CASE("matvec_by_columns handles empty inputs", "[matvec][empty]") {
  SECTION("no columns: the empty sum is the zero vector") {
    CHECK(nla::matvec_by_columns(MatrixXd(3, 0), VectorXd(0)) == VectorXd::Zero(3));
  }
  SECTION("no rows: the result has length zero") {
    CHECK(nla::matvec_by_columns(MatrixXd(0, 2), VectorXd::Ones(2)).size() == 0);
  }
  SECTION("0x0") {
    CHECK(nla::matvec_by_columns(MatrixXd(0, 0), VectorXd(0)).size() == 0);
  }
  SECTION("an empty matrix does not excuse a mismatch") {
    CHECK_THROWS_AS(nla::matvec_by_columns(MatrixXd(3, 0), VectorXd::Ones(1)),
                    std::invalid_argument);
  }
}

TEST_CASE("matvec_by_columns accepts read-only views", "[matvec][views]") {
  const VectorXd x{{2.0, -1.0}};
  const VectorXd expected{{-2.0, -1.0, 0.0}};

  SECTION("a block, whose columns are not contiguous with each other") {
    MatrixXd padded = MatrixXd::Constant(5, 4, 99.0);
    padded.block(1, 1, 3, 2) = small_matrix();
    const MatrixXd& read_only = padded;
    CHECK(nla::matvec_by_columns(read_only.block(1, 1, 3, 2), x) == expected);
  }
  SECTION("memory owned by a const std::vector") {
    const std::vector<double> storage{1, 2, 3, 4, 5, 6};
    const Eigen::Map<const MatrixXd> A(storage.data(), 3, 2);
    CHECK(nla::matvec_by_columns(A, x) == expected);
  }
  SECTION("a row-major matrix, through a temporary copy") {
    const Eigen::Matrix<double, Eigen::Dynamic, Eigen::Dynamic, Eigen::RowMajor> A =
        small_matrix();
    CHECK(nla::matvec_by_columns(A, x) == expected);
  }
}

TEST_CASE("matvec_by_columns result may overwrite x", "[matvec][aliasing]") {
  const MatrixXd swap{{0.0, 1.0}, {1.0, 0.0}};
  VectorXd x{{3.0, 7.0}};
  x = nla::matvec_by_columns(swap, x);
  CHECK(x == VectorXd{{7.0, 3.0}});
}

TEST_CASE("matvec_by_columns propagates NaN from a zero-weighted column", "[matvec]") {
  const MatrixXd A{{1.0, std::numeric_limits<double>::infinity()}};
  const VectorXd x{{1.0, 0.0}};
  CHECK(nla::matvec_by_columns(A, x).hasNaN());
}
