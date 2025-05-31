#include "firnline/tridiagonal.hpp"

#include <stdexcept>

namespace firn {

Tridiagonal::Tridiagonal(const std::vector<double>& below, std::vector<double> diagonal,
                         std::vector<double> above)
    : factors_(diagonal.size(), 0.0), diagonal_(std::move(diagonal)), above_(std::move(above)) {
    std::size_t n = diagonal_.size();
    if (n == 0 || below.size() != n || above_.size() != n) {
        throw std::invalid_argument("a tridiagonal matrix needs three diagonals of one size");
    }
    for (std::size_t i = 0; i < n; ++i) {
        if (i > 0) {
            factors_[i] = below[i] / diagonal_[i - 1];
            diagonal_[i] -= factors_[i] * above_[i - 1];
        }
        if (diagonal_[i] == 0) {
            throw std::invalid_argument("the tridiagonal matrix has a zero pivot");
        }
    }
}

void Tridiagonal::solve(std::vector<double>& rhs) const {
    std::size_t n = diagonal_.size();
    if (rhs.size() != n) {
        throw std::invalid_argument("the right hand side is not the size of the matrix");
    }
    for (std::size_t i = 1; i < n; ++i) {
        rhs[i] -= factors_[i] * rhs[i - 1];
    }
    rhs[n - 1] /= diagonal_[n - 1];
    for (std::size_t i = n - 1; i-- > 0;) {
        rhs[i] = (rhs[i] - above_[i] * rhs[i + 1]) / diagonal_[i];
    }
}

}  // namespace firn
