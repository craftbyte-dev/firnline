#pragma once

#include <vector>

namespace firn {

/// A tridiagonal matrix factored once by the Thomas algorithm, so that systems with the same
/// matrix and many right hand sides, one for each time step of a model, cost only the two sweeps.
class Tridiagonal {
  public:
    /// The entries below the diagonal (the first is not used), on it, and above it (the last is
    /// not used). Throws std::invalid_argument when the three are not the same size, or for a
    /// zero pivot, which a diagonally dominant matrix never has.
    Tridiagonal(const std::vector<double>& below, std::vector<double> diagonal,
                std::vector<double> above);

    std::size_t size() const noexcept { return diagonal_.size(); }

    /// Solves the system in place: `rhs` holds the right hand side and receives the solution.
    /// Throws std::invalid_argument when it is not the size of the matrix.
    void solve(std::vector<double>& rhs) const;

  private:
    std::vector<double> factors_;   // the multiplier that eliminates each row's lower entry
    std::vector<double> diagonal_;  // the diagonal after elimination
    std::vector<double> above_;
};

}  // namespace firn
