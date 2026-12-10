// Nelder-Mead tests for method 1 (All EI, rank round-robin EI). Included by test_nelder_mead_allei.cpp
// (NelderMead_AllEI.h) and test_nelder_mead.cpp (NelderMead.h, the same code).

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

// The optimizer reports progress through these two functions (defined by the
// OptimizationLogger in the full program); the tests do not log.
// The best-so-far value is captured so a test can check what the optimizer records.
static double gLastLoggedBest = 0.0;
static std::vector<double> gLastLoggedParams;
static std::vector<std::vector<double>> gLoggedBestHistory;   // best point logged after each NM iteration
void logNMBestSoFarFromCpp(int, const std::vector<double>& params, double best) {
    gLastLoggedBest = best;
    gLastLoggedParams = params;
    gLoggedBestHistory.push_back(params);
}
void logNMInitialVertexFromCpp(int, const std::vector<double>&, double) {}

namespace {

// A neuron type whose rate is always inside its band: EI then returns its start point.
void registerAlwaysInBandType() {
    opt::ProgressiveEI::RegisterNeuronType("DG_GC", 1.0, 3.0, {0});
}
double publishInBandRate() {
    opt::ProgressiveEI::UpdateFiringRate("DG_GC", 2.0);
    return 0.0;
}

// A neuron type whose rate is always below its band: no point is ever in band, and EI raises
// x[0] by 10% per step.
void registerNeverInBandType() {
    opt::ProgressiveEI::RegisterNeuronType("DG_GC", 1.0e6, 2.0e6, {0});
}
void publishLowRate() {
    opt::ProgressiveEI::UpdateFiringRate("DG_GC", 0.0);
}

}  // namespace

double quadratic(const std::vector<double>& x) {
    return (x[0] - 1.0) * (x[0] - 1.0) + (x[1] - 2.0) * (x[1] - 2.0);
}

// EI results are compared with the vertices' evaluated parameters (relative tolerance 1e-9).
TEST(NelderMeadAllEI, DuplicateParametersAreDetected) {
    EXPECT_TRUE(sameParameters({1.0, 2.0}, {1.0, 2.0}));
    EXPECT_TRUE(sameParameters({3.0, 4.0 * (1.0 + 1e-12)}, {3.0, 4.0}));
    EXPECT_FALSE(sameParameters({1.0, 2.001}, {1.0, 2.0}));
    EXPECT_FALSE(sameParameters({5.0, 5.0}, {3.0, 4.0}));
    EXPECT_FALSE(sameParameters({1.0}, {1.0, 2.0}));
    EXPECT_FALSE(sameParameters({std::numeric_limits<double>::quiet_NaN()}, {1.0}));
}

TEST(NelderMeadAllEI, BoundedTransformRoundTrips) {
    const std::vector<double> L{0.01, 0.5}, U{10.0, 3.0};
    std::vector<BoundType> bt{classify(L[0], U[0]), classify(L[1], U[1])};
    const std::vector<double> x{0.7, 2.9};
    const auto back = z_to_x_vec(x_to_z_vec(x, L, U, bt), L, U, bt);
    EXPECT_NEAR(back[0], x[0], 1e-9);
    EXPECT_NEAR(back[1], x[1], 1e-9);
    // Any z maps inside the bounds.
    const auto inside = z_to_x_vec({-50.0, 50.0}, L, U, bt);
    EXPECT_GE(inside[0], L[0]);
    EXPECT_LE(inside[1], U[1]);
}

TEST(NelderMeadAllEI, ImprovesOnTheStartingSimplex) {
    registerAlwaysInBandType();
    auto f = [](const std::vector<double>& x, bool) { publishInBandRate(); return quadratic(x); };
    const std::vector<double> L{0.01, 0.01}, U{10.0, 10.0};
    const auto best = nelderMead(f, {{4.0, 4.0}, {5.0, 4.0}, {4.0, 5.0}}, L, U, 1e-8, 300);
    EXPECT_LT(quadratic(best), 0.1 * quadratic({4.0, 4.0}));   // starting best: 13
}

// Regression (2026-12-06). Adaptive coefficients stalled near (1.62, 2.26) with loss 0.45.
// With fixed coefficients, both optimizers reach (1, 2) within 0.01 in each coordinate.
TEST(NelderMeadAllEI, ConvergesToTheMinimumOfAQuadratic) {
    registerAlwaysInBandType();
    auto f = [](const std::vector<double>& x, bool) { publishInBandRate(); return quadratic(x); };
    const std::vector<double> L{0.01, 0.01}, U{10.0, 10.0};
    const auto best = nelderMead(f, {{4.0, 4.0}, {5.0, 4.0}, {4.0, 5.0}}, L, U, 1e-8, 300);
    EXPECT_NEAR(best[0], 1.0, 1e-2);
    EXPECT_NEAR(best[1], 2.0, 1e-2);
}

TEST(NelderMeadAllEI, ResultStaysInsideTheBounds) {
    registerAlwaysInBandType();
    // Unconstrained minimum (-1, 20) lies outside the box.
    auto g = [](const std::vector<double>& x) {
        return (x[0] + 1.0) * (x[0] + 1.0) + (x[1] - 20.0) * (x[1] - 20.0);
    };
    auto f = [&](const std::vector<double>& x, bool) { publishInBandRate(); return g(x); };
    const std::vector<double> L{0.01, 0.01}, U{10.0, 10.0};
    const auto best = nelderMead(f, {{4.0, 4.0}, {5.0, 4.0}, {4.0, 5.0}}, L, U, 1e-8, 200);
    for (size_t i = 0; i < best.size(); ++i) {
        EXPECT_GE(best[i], L[i]);
        EXPECT_LE(best[i], U[i]);
    }
    EXPECT_LT(g(best), g({4.0, 4.0}));
}

// Regression test for the simplex collapse: EI returns its start vertex; inserting that copy
// made two vertices identical and the 1-D simplex could no longer move (stuck at x = 2).
TEST(NelderMeadAllEI, EIDoesNotCollapseTheSimplex) {
    registerNeverInBandType();   // EI runs and, moving away from the minimum, returns its start
    auto f = [](const std::vector<double>& x, bool) {
        publishLowRate();
        return (x[0] - 1.0) * (x[0] - 1.0);
    };
    const auto best = nelderMead(f, {{2.0}, {3.0}}, {0.0}, {4.0}, 0.0, 20);
    EXPECT_NEAR(best[0], 1.0, 0.05);
}

// Regression (2026-12-06). EI can return its starting vertex, re-simulated with a lower objective
// (the simulator is noisy). The duplicate is not inserted, but the lower value must not be lost:
// the vertex's stored objective is updated, so the recorded best-so-far uses it.
TEST(NelderMeadAllEI, LowerReEvaluationOfADuplicateVertexIsRecorded) {
    registerNeverInBandType();   // EI runs; its steps move away from the minimum, so it returns its start
    std::vector<std::vector<double>> seen;
    auto f = [&](const std::vector<double>& x, bool) {
        publishLowRate();
        const bool again = std::find(seen.begin(), seen.end(), x) != seen.end();
        if (!again) seen.push_back(x);
        return quadratic(x) - (again ? 100.0 : 0.0);   // a repeat simulation of a point is 100 lower
    };
    const std::vector<double> L{0.01, 0.01}, U{10.0, 10.0};
    gLastLoggedBest = 0.0;
    nelderMead(f, {{4.0, 4.0}, {5.0, 4.0}, {4.0, 5.0}}, L, U, -1e9, 2);   // one NM iteration (the counter starts at 1)
    // Best start vertex (4, 4) has f = 13; EI re-simulates it at 13 - 100 = -87.
    EXPECT_NEAR(gLastLoggedBest, -87.0, 1e-9);
    EXPECT_EQ(gLastLoggedParams, (std::vector<double>{4.0, 4.0}));   // the parameters of that evaluation
}

// Regression (2026-12-06). A vertex on a bound of a very wide box: x(z(x)) differs from x by about
// (U - L) * 1e-12, so a duplicate test on x(z) missed EI's unchanged start and inserted it a second
// time. Duplicates are now found on the exact evaluated parameters.
TEST(NelderMeadAllEI, DuplicateOnAWideBoxIsNotInsertedTwice) {
    registerNeverInBandType();
    std::vector<std::vector<double>> sequence;
    auto f = [&](const std::vector<double>& x, bool) { publishLowRate(); sequence.push_back(x); return x[0]; };
    const std::vector<double> L{0.0}, U{1.0e6};
    const std::vector<double> given{0.0, 1.0};
    testing::internal::CaptureStdout();
    nelderMead(f, {{0.0}, {1.0}}, L, U, -1e9, 2, &given);
    const std::string log = testing::internal::GetCapturedStdout();
    EXPECT_NE(log.find("identical to an existing vertex"), std::string::npos);
    EXPECT_EQ(log.find("accepted"), std::string::npos);
}

// NaN losses rank as the worst values: a later finite loss becomes the best.
TEST(NelderMeadAllEI, NaNLossesRankAsWorst) {
    registerAlwaysInBandType();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    auto f = [](const std::vector<double>& x, bool) { publishInBandRate(); return quadratic(x); };
    const std::vector<double> L{0.01, 0.01}, U{10.0, 10.0};
    const std::vector<double> given{nan, nan, nan};
    gLastLoggedBest = nan;
    nelderMead(f, {{4.0, 4.0}, {5.0, 4.0}, {4.0, 5.0}}, L, U, -1e9, 5, &given);
    EXPECT_TRUE(std::isfinite(gLastLoggedBest));
}

// A supplied objective is not used for a vertex outside the bounds: the clipped vertex is evaluated,
// so the optimizer never returns an infeasible point.
TEST(NelderMeadAllEI, SuppliedObjectiveOfAnInfeasibleVertexIsNotUsed) {
    registerAlwaysInBandType();
    auto f = [](const std::vector<double>& x, bool) { publishInBandRate(); return x[0]; };
    const std::vector<double> L{0.0}, U{2.0};
    const std::vector<double> given{-1.0, 1.0};
    const auto best = nelderMead(f, {{-1.0}, {1.0}}, L, U, 0.0, 3, &given);
    EXPECT_GE(best[0], 0.0);
}


// Lines "GD Operation rank r/n start (x) -> ..." in the captured log, as the list of r.
static std::vector<int> eiStartRanks(const std::string& log) {
    std::vector<int> ranks;
    const std::string tag = "GD Operation rank ";
    for (size_t pos = log.find(tag); pos != std::string::npos; pos = log.find(tag, pos + 1))
        ranks.push_back(std::stoi(log.substr(pos + tag.size())));
    return ranks;
}

// EI visits the ranks in turn: 1, 2, ..., n, then 1 again (no vertex is ever in band here).
TEST(NelderMeadAllEI, EIVisitsTheRanksInTurn) {
    registerNeverInBandType();
    auto f = [](const std::vector<double>& x, bool) { publishLowRate(); return quadratic(x); };
    const std::vector<double> L{0.01, 0.01}, U{1.0e3, 10.0};
    testing::internal::CaptureStdout();
    nelderMead(f, {{4.0, 4.0}, {6.0, 4.0}, {4.0, 6.0}}, L, U, -1e9, 8);
    const auto ranks = eiStartRanks(testing::internal::GetCapturedStdout());
    ASSERT_EQ(ranks.size(), 7u);   // one EI per NM iteration (iterations 2..8)
    for (size_t k = 0; k < ranks.size(); ++k) EXPECT_EQ(ranks[k], static_cast<int>(k % 3) + 1) << "EI " << k;
}

// A vertex whose latest evaluation is in band is skipped; when every vertex is in band, EI is skipped.
TEST(NelderMeadAllEI, InBandVerticesAreSkipped) {
    registerAlwaysInBandType();
    std::vector<std::vector<double>> sequence;
    auto f = [&](const std::vector<double>& x, bool) { publishInBandRate(); sequence.push_back(x); return quadratic(x); };
    const std::vector<double> L{0.01, 0.01}, U{10.0, 10.0};
    testing::internal::CaptureStdout();
    nelderMead(f, {{4.0, 4.0}, {5.0, 4.0}, {4.0, 5.0}}, L, U, -1e9, 6);
    const std::string log = testing::internal::GetCapturedStdout();
    EXPECT_TRUE(eiStartRanks(log).empty());
    EXPECT_NE(log.find("every vertex is in firing rate band"), std::string::npos);
    for (const auto& x : sequence) EXPECT_EQ(std::count(sequence.begin(), sequence.end(), x), 1);   // no EI re-simulation
}

// The logged best point is exactly a simulated parameter vector and is the returned point.
TEST(NelderMeadAllEI, LoggedBestIsAnEvaluatedPoint) {
    registerNeverInBandType();
    std::vector<std::vector<double>> sequence;
    auto f = [&](const std::vector<double>& x, bool) {
        publishLowRate(); sequence.push_back(x);
        return (x[0] - 1.0e5) * (x[0] - 1.0e5) + (x[1] - 2.0) * (x[1] - 2.0);
    };
    const std::vector<double> L{0.01, 0.01}, U{1.0e6, 10.0};
    const auto best = nelderMead(f, {{4.0, 4.0}, {5.0, 4.0}, {4.0, 5.0}}, L, U, -1e9, 6);
    EXPECT_NE(std::find(sequence.begin(), sequence.end(), gLastLoggedParams), sequence.end());
    EXPECT_EQ(gLastLoggedParams, best);
}

// Supplied initial objectives come with their band status: in-band initial vertices do not start EI.
TEST(NelderMeadAllEI, SuppliedInBandStatusIsUsed) {
    registerNeverInBandType();   // every evaluation inside nelderMead is out of band
    auto f = [](const std::vector<double>& x, bool) { publishLowRate(); return quadratic(x); };
    const std::vector<double> L{0.01, 0.01}, U{1.0e3, 10.0};
    const std::vector<double> given{13.0, 20.0, 18.0};      // quadratic at the three vertices
    const std::vector<bool> inBand{true, true, true};
    testing::internal::CaptureStdout();
    nelderMead(f, {{4.0, 4.0}, {5.0, 4.0}, {4.0, 5.0}}, L, U, -1e9, 2, &given, &inBand);
    const std::string log = testing::internal::GetCapturedStdout();
    EXPECT_TRUE(eiStartRanks(log).empty());   // iteration 2: every vertex was in band
    EXPECT_NE(log.find("every vertex is in firing rate band"), std::string::npos);
}
