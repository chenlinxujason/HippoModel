// Optimizer bounds for the pathway scaling factors (DG, CA3, CA1).

#include "hippomodel/region/CA1/CA1OptimizationBounds.h"
#include "hippomodel/network/CA1NetworkBuilder.h"
#include "hippomodel/region/CA3/CA3OptimizationBounds.h"
#include "hippomodel/network/CA3NetworkBuilder.h"
#include "hippomodel/region/DG/DGOptimizationBounds.h"
#include "hippomodel/network/DGNetworkBuilder.h"

#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

// NOTE (2026-12-09): parameter names come from <Region>ConnectionSetup.cpp.
std::vector<std::string> namesDG() { return hippomodel::connectionNames(hippomodel::DG::listDGConnections()); }
std::vector<std::string> namesCA3() { return hippomodel::connectionNames(hippomodel::CA3::listCA3Connections()); }
std::vector<std::string> namesCA1() { return hippomodel::connectionNames(hippomodel::CA1::listCA1Connections()); }

template <class Make>
void expectValidBounds(Make make, size_t n) {
    const auto b = make(std::vector<double>(n, 1.0));
    ASSERT_EQ(b.lower.size(), n);
    ASSERT_EQ(b.upper.size(), n);
    for (size_t i = 0; i < n; ++i) {
        EXPECT_TRUE(std::isfinite(b.lower[i]) && std::isfinite(b.upper[i])) << "index " << i;
        EXPECT_GT(b.lower[i], 0.0) << "index " << i;
        EXPECT_LT(b.lower[i], b.upper[i]) << "index " << i;
        // The initial guess (all scaling factors = 1.0) must be a feasible point.
        EXPECT_LE(b.lower[i], 1.0) << "index " << i;
        EXPECT_GE(b.upper[i], 1.0) << "index " << i;
    }
}

// A bound that scales with the initial guess must scale with the guess of ITS OWN pathway
// (the guess vector follows the connection order of <Region>ConnectionSetup.cpp).
template <class Make>
void expectOwnPathwayGuess(Make make, size_t n) {
    std::vector<double> ones(n, 1.0), guess(n);
    for (size_t i = 0; i < n; ++i) guess[i] = 1.0 + 0.01 * static_cast<double>(i);
    const auto b1 = make(ones);
    const auto bg = make(guess);
    for (size_t i = 0; i < n; ++i) {
        const double lowerRatio = bg.lower[i] / b1.lower[i];
        const double upperRatio = bg.upper[i] / b1.upper[i];
        // Either independent of the guess (ratio 1) or proportional to this pathway's guess.
        EXPECT_TRUE(std::abs(lowerRatio - 1.0) < 1e-12 || std::abs(lowerRatio - guess[i]) < 1e-12)
            << "lower bound " << i << " uses another pathway's guess (ratio " << lowerRatio << ")";
        EXPECT_TRUE(std::abs(upperRatio - 1.0) < 1e-12 || std::abs(upperRatio - guess[i]) < 1e-12)
            << "upper bound " << i << " uses another pathway's guess (ratio " << upperRatio << ")";
    }
}

}  // namespace

TEST(OptimizationBounds, DGBoundsAreValid) {
    expectValidBounds([](const auto& x) { return hippomodel::DG::makeDGOptimizationBounds(namesDG(), x); }, 67);
}
TEST(OptimizationBounds, CA3BoundsAreValid) {
    expectValidBounds([](const auto& x) { return hippomodel::CA3::makeCA3OptimizationBounds(namesCA3(), x); }, 61);
}
TEST(OptimizationBounds, CA1BoundsAreValid) {
    expectValidBounds([](const auto& x) { return hippomodel::CA1::makeCA1OptimizationBounds(namesCA1(), x); }, 59);
}

TEST(OptimizationBounds, DGUsesOwnPathwayInitialGuess) {
    expectOwnPathwayGuess([](const auto& x) { return hippomodel::DG::makeDGOptimizationBounds(namesDG(), x); }, 67);
}
TEST(OptimizationBounds, CA3UsesOwnPathwayInitialGuess) {
    expectOwnPathwayGuess([](const auto& x) { return hippomodel::CA3::makeCA3OptimizationBounds(namesCA3(), x); }, 61);
}
TEST(OptimizationBounds, CA1UsesOwnPathwayInitialGuess) {
    expectOwnPathwayGuess([](const auto& x) { return hippomodel::CA1::makeCA1OptimizationBounds(namesCA1(), x); }, 59);
}

TEST(OptimizationBounds, WrongGuessSizeThrows) {
    EXPECT_THROW(hippomodel::DG::makeDGOptimizationBounds(namesDG(), std::vector<double>(66, 1.0)), std::runtime_error);
    EXPECT_THROW(hippomodel::CA3::makeCA3OptimizationBounds(namesCA3(), std::vector<double>(60, 1.0)), std::runtime_error);
    EXPECT_THROW(hippomodel::CA1::makeCA1OptimizationBounds(namesCA1(), std::vector<double>(58, 1.0)), std::runtime_error);
}

// NEW (2026-12-09): bounds are packed by name; a missing or unknown name is an error.
TEST(OptimizationBounds, PackBoundsChecksNames) {
    const std::vector<std::string> names = {"A_B", "B_A"};
    const auto b = hippomodel::packBounds("test", names, {{"B_A", 0.1, 2.0}, {"A_B", 0.2, 3.0}});
    EXPECT_EQ(b.lower, (std::vector<double>{0.2, 0.1}));
    EXPECT_EQ(b.upper, (std::vector<double>{3.0, 2.0}));
    EXPECT_THROW(hippomodel::packBounds("test", names, {{"A_B", 0.2, 3.0}}), std::runtime_error);
    EXPECT_THROW(hippomodel::packBounds("test", names, {{"A_B", 0.2, 3.0}, {"B_A", 0.1, 2.0}, {"C_A", 0.1, 2.0}}),
                 std::runtime_error);
    EXPECT_THROW(hippomodel::packBounds("test", names, {{"A_B", 0.2, 3.0}, {"A_B", 0.2, 3.0}, {"B_A", 0.1, 2.0}}),
                 std::runtime_error);
}
