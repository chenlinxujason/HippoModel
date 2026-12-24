// ProgressiveEI: the excitation/inhibition ("GD operation") step used by Nelder-Mead.

#include "hippomodel/optimizer/ProgressiveEI.h"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <vector>

namespace {

// One population "T" whose rate is x[0] * 10 Hz; band [8, 12] Hz.
// x[0] is the excitatory parameter, x[1] the inhibitory one.
class ProgressiveEITest : public ::testing::Test {
protected:
    void SetUp() override { opt::ProgressiveEI::RegisterNeuronType("T", 8.0, 12.0, {0}, {1}); }

    static double objective(const std::vector<double>& x, bool) {
        const double rate = 10.0 * x[0];
        opt::ProgressiveEI::UpdateFiringRate("T", rate);
        return std::abs(rate - 10.0);
    }
    const std::vector<double> lower_{0.01, 0.01};
    const std::vector<double> upper_{100.0, 100.0};
};

}  // namespace

TEST_F(ProgressiveEITest, StartInsideTheBandReturnsStartAndConverged) {
    const auto r = opt::ProgressiveEI::Run(objective, {1.0, 1.0}, 10, lower_, upper_);
    EXPECT_DOUBLE_EQ(r.x[0], 1.0);
    EXPECT_DOUBLE_EQ(r.x[1], 1.0);
    EXPECT_TRUE(r.frWithinBands);
}

TEST_F(ProgressiveEITest, LowRateRaisesExcitationAndLowersInhibition) {
    const auto r = opt::ProgressiveEI::Run(objective, {0.5, 1.0}, 10, lower_, upper_);
    EXPECT_GT(r.x[0], 0.5);
    EXPECT_LT(r.x[1], 1.0);
    EXPECT_TRUE(r.frWithinBands);            // 0.5 * 1.1^k reaches the band within 10 steps
    EXPECT_LT(r.f, objective({0.5, 1.0}, false));
}

TEST_F(ProgressiveEITest, HighRateLowersExcitationAndRaisesInhibition) {
    const auto r = opt::ProgressiveEI::Run(objective, {2.0, 1.0}, 10, lower_, upper_);
    EXPECT_LT(r.x[0], 2.0);
    EXPECT_GT(r.x[1], 1.0);
}

TEST_F(ProgressiveEITest, TooFewStepsIsNotConverged) {
    const auto r = opt::ProgressiveEI::Run(objective, {0.2, 1.0}, 1, lower_, upper_);
    EXPECT_FALSE(r.frWithinBands);
}

TEST_F(ProgressiveEITest, ZeroLocalStepsEvaluatesOnlyTheStart) {
    int calls = 0;
    auto counting = [&](const std::vector<double>& x, bool out) { ++calls; return objective(x, out); };
    const auto r = opt::ProgressiveEI::Run(counting, {0.2, 1.0}, 0, lower_, upper_);
    EXPECT_EQ(calls, 1);
    EXPECT_DOUBLE_EQ(r.x[0], 0.2);
    EXPECT_FALSE(r.frWithinBands);
}

TEST_F(ProgressiveEITest, CandidatesStayInsideTheBounds) {
    const std::vector<double> tightUpper{0.6, 100.0};
    const auto r = opt::ProgressiveEI::Run(objective, {0.5, 1.0}, 10, lower_, tightUpper);
    EXPECT_LE(r.x[0], 0.6);
    EXPECT_FALSE(r.frWithinBands);           // the band (x[0] >= 0.8) is out of reach
}

TEST_F(ProgressiveEITest, NonFiniteRateIsNotConverged) {
    auto nanRate = [](const std::vector<double>&, bool) {
        opt::ProgressiveEI::UpdateFiringRate("T", std::numeric_limits<double>::quiet_NaN());
        return 1.0;
    };
    const auto r = opt::ProgressiveEI::Run(nanRate, {1.0, 1.0}, 3, lower_, upper_);
    EXPECT_FALSE(r.frWithinBands);
}

TEST_F(ProgressiveEITest, InvalidBoundsThrow) {
    EXPECT_THROW(opt::ProgressiveEI::Run(objective, {1.0, 1.0}, 3, {0.01}, upper_), std::invalid_argument);
    EXPECT_THROW(opt::ProgressiveEI::Run(objective, {1.0, 1.0}, 3, {2.0, 0.01}, {1.0, 100.0}),
                 std::invalid_argument);
}

// Regression (2026-12-07). When a bound clamps a step back onto the returned parameters, the band flag
// comes from the latest evaluation of those parameters, even if it did not lower the loss.
TEST_F(ProgressiveEITest, BandFlagUsesTheLatestEvaluationOfTheReturnedPoint) {
    opt::ProgressiveEI::RegisterNeuronType("T", 8.0, 12.0, {0});   // excitatory parameter only
    int calls = 0;
    auto obj = [&](const std::vector<double>&, bool) {
        ++calls;
        // First evaluation: out of band (5 Hz), loss 1. Later ones: in band (10 Hz), loss 5.
        opt::ProgressiveEI::UpdateFiringRate("T", calls == 1 ? 5.0 : 10.0);
        return calls == 1 ? 1.0 : 5.0;
    };
    // x[0] starts at its upper bound, so raising it is clamped back to the same parameters.
    const auto r = opt::ProgressiveEI::Run(obj, {100.0, 1.0}, 10, lower_, upper_);
    EXPECT_DOUBLE_EQ(r.x[0], 100.0);
    EXPECT_DOUBLE_EQ(r.f, 1.0);          // the lowest loss is kept
    EXPECT_TRUE(r.frWithinBands);        // the latest observation at these parameters is in band
    EXPECT_EQ(calls, 2);
}
