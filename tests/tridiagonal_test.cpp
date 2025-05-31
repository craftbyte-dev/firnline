#include "firnline/tridiagonal.hpp"

#include <stdexcept>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using Catch::Matchers::WithinAbs;
using firn::Tridiagonal;

TEST_CASE("a tridiagonal system solves to the vector that made it", "[tridiagonal]") {
    // The matrix of second differences, with x = (1, 2, 3, 4) giving b = (0, 0, 0, 5).
    Tridiagonal m({0, -1, -1, -1}, {2, 2, 2, 2}, {-1, -1, -1, 0});
    std::vector<double> rhs{0, 0, 0, 5};
    m.solve(rhs);
    CHECK_THAT(rhs[0], WithinAbs(1, 1e-12));
    CHECK_THAT(rhs[1], WithinAbs(2, 1e-12));
    CHECK_THAT(rhs[2], WithinAbs(3, 1e-12));
    CHECK_THAT(rhs[3], WithinAbs(4, 1e-12));
}

TEST_CASE("one factoring serves many right hand sides", "[tridiagonal]") {
    Tridiagonal m({0, 1, 1}, {4, 4, 4}, {1, 1, 0});
    for (double k : {1.0, -2.0, 10.0}) {
        // x = k (1, 1, 1) gives b = k (5, 6, 5).
        std::vector<double> rhs{5 * k, 6 * k, 5 * k};
        m.solve(rhs);
        for (double x : rhs) {
            CHECK_THAT(x, WithinAbs(k, 1e-12));
        }
    }
    CHECK(m.size() == 3);
}

TEST_CASE("a one by one system divides", "[tridiagonal]") {
    Tridiagonal m({0}, {4}, {0});
    std::vector<double> rhs{2};
    m.solve(rhs);
    CHECK(rhs[0] == 0.5);
}

TEST_CASE("matrices that cannot be solved are refused", "[tridiagonal]") {
    CHECK_THROWS_AS(Tridiagonal({}, {}, {}), std::invalid_argument);
    CHECK_THROWS_AS(Tridiagonal({0, 1}, {1, 1, 1}, {1, 1, 0}), std::invalid_argument);
    CHECK_THROWS_AS(Tridiagonal({0, 1}, {1, 1}, {1, 0}), std::invalid_argument);
    Tridiagonal m({0, 1}, {2, 2}, {1, 0});
    std::vector<double> wrong{1, 2, 3};
    CHECK_THROWS_AS(m.solve(wrong), std::invalid_argument);
}
