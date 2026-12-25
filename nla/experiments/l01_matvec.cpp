// Lecture 01: compare nla::matvec_by_columns with Eigen's A * x.
//
// Prints CSV. For each matrix size: the absolute and relative 2-norm difference
// from Eigen, the time per product, and the heap memory requested per product.

#include <algorithm>
#include <chrono>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <vector>

#include "nla/fundamentals.hpp"

namespace {

// Updated by the wrappers below. It is volatile because compilers may assume that
// malloc and calloc do not modify other variables, and reuse an old value.
volatile std::size_t requested_bytes = 0;

}  // namespace

#ifdef NLA_COUNT_MALLOC
// With -Wl,--wrap=malloc,--wrap=calloc, calls from our object files arrive here.
// Eigen allocates dynamic matrices with malloc, not operator new. GCC can merge
// malloc and zero-filling into one calloc call, so both must be counted.
extern "C" {
void* __real_malloc(std::size_t size);
void* __real_calloc(std::size_t count, std::size_t size);

void* __wrap_malloc(std::size_t size) {
  requested_bytes = requested_bytes + size;
  return __real_malloc(size);
}

void* __wrap_calloc(std::size_t count, std::size_t size) {
  requested_bytes = requested_bytes + count * size;
  return __real_calloc(count, size);
}
}
constexpr bool counts_malloc = true;
#else
constexpr bool counts_malloc = false;
#endif

namespace {

using Eigen::Index;
using Eigen::MatrixXd;
using Eigen::VectorXd;
using Clock = std::chrono::steady_clock;
using Seconds = std::chrono::duration<double>;

constexpr std::uint64_t seed = 20260915;
constexpr int batches = 21;
constexpr Seconds min_batch_time{0.005};

volatile double sink = 0.0;  // Storing here keeps results observable.

template <std::invocable F>
Seconds time_batch(const F& product, std::size_t calls) {
  const auto start = Clock::now();
  for (std::size_t i = 0; i < calls; ++i) {
    const VectorXd y = product();
    sink = y(y.size() - 1);
  }
  return Clock::now() - start;
}

// Smallest power of two for which one batch is long compared with clock resolution.
template <std::invocable F>
std::size_t calibrate(const F& product) {
  std::size_t calls = 1;
  while (time_batch(product, calls) < min_batch_time) {
    calls *= 2;
  }
  return calls;
}

double median(std::vector<double> values) {
  const auto middle = values.begin() + std::ssize(values) / 2;
  std::ranges::nth_element(values, middle);
  return *middle;
}

template <std::invocable F>
std::string heap_bytes(const F& product) {
  if constexpr (!counts_malloc) {
    return "n/a";
  }
  const std::size_t before = requested_bytes;
  const VectorXd y = product();
  sink = y(y.size() - 1);
  return std::to_string(requested_bytes - before);
}

void run(Index rows, Index cols, std::mt19937_64& rng) {
  std::uniform_real_distribution<double> uniform(-1.0, 1.0);
  const auto draw = [&] { return uniform(rng); };
  const MatrixXd A = MatrixXd::NullaryExpr(rows, cols, draw);
  const VectorXd x = VectorXd::NullaryExpr(cols, draw);

  // The explicit return type matters: `auto` would return an unevaluated Eigen
  // expression, and nothing would be computed here.
  const auto by_columns = [&]() -> VectorXd { return nla::matvec_by_columns(A, x); };
  const auto by_eigen = [&]() -> VectorXd { return A * x; };

  const VectorXd reference = by_eigen();
  const double abs_diff = (by_columns() - reference).norm();
  const double rel_diff = abs_diff / reference.norm();

  // Alternate the two methods so that slow drift of the machine affects both.
  const std::size_t column_calls = calibrate(by_columns);
  const std::size_t eigen_calls = calibrate(by_eigen);
  std::vector<double> column_us;
  std::vector<double> eigen_us;
  for (int i = 0; i < batches; ++i) {
    column_us.push_back(1e6 * time_batch(by_columns, column_calls).count() /
                        static_cast<double>(column_calls));
    eigen_us.push_back(1e6 * time_batch(by_eigen, eigen_calls).count() /
                       static_cast<double>(eigen_calls));
  }

  std::cout << std::format(
      "{},{},{:.3e},{:.3e},{:.3f},{:.3f},{:.3f},{:.3f},{},{}\n", rows, cols, abs_diff,
      rel_diff, median(column_us), std::ranges::min(column_us), median(eigen_us),
      std::ranges::min(eigen_us), heap_bytes(by_columns), heap_bytes(by_eigen));
}

}  // namespace

int main() {
  std::cout << std::format(
      "# compiler: {}\n# flags: {}\n# eigen: {} (SIMD: {}, threads: {})\n"
      "# scalar: double, unit roundoff {:.3e}\n"
      "# entries: uniform(-1, 1), mt19937_64 seed {}\n"
      "# timing: {} batches of at least {} ms per method, result allocation included\n",
      NLA_COMPILER, NLA_BUILD_FLAGS, EIGEN_VERSION_STRING,
      Eigen::SimdInstructionSetsInUse(), Eigen::nbThreads(),
      std::numeric_limits<double>::epsilon() / 2, seed, batches,
      1e3 * min_batch_time.count());
  std::cout << "rows,cols,abs_diff_2,rel_diff_2,columns_median_us,columns_min_us,"
               "eigen_median_us,eigen_min_us,columns_heap_bytes,eigen_heap_bytes\n";

  std::mt19937_64 rng(seed);
  for (const Index n : {16, 64, 256, 1024, 4096}) {
    run(n, n, rng);
  }
  run(4096, 64, rng);  // tall
  run(64, 4096, rng);  // wide
  run(4032, 64, rng);  // tall, but the column stride is not a multiple of 4 KiB
}
