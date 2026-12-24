// Nelder-Mead tests for NelderMead_BestEI.h (method 2, Best EI). Included by test_nelder_mead_dg.cpp
// (DG settings) and test_nelder_mead_ca.cpp (CA3/CA1 settings).

#include <gtest/gtest.h>

#include <functional>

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

// EI results are compared with the vertices' evaluated parameters (relative tolerance 1e-9).
TEST(NelderMead, DuplicateParametersAreDetected) {
    EXPECT_TRUE(sameParameters({1.0, 2.0}, {1.0, 2.0}));
    EXPECT_TRUE(sameParameters({3.0, 4.0 * (1.0 + 1e-12)}, {3.0, 4.0}));
    EXPECT_FALSE(sameParameters({1.0, 2.001}, {1.0, 2.0}));
    EXPECT_FALSE(sameParameters({5.0, 5.0}, {3.0, 4.0}));
    EXPECT_FALSE(sameParameters({1.0}, {1.0, 2.0}));
    EXPECT_FALSE(sameParameters({std::numeric_limits<double>::quiet_NaN()}, {1.0}));
}

TEST(NelderMead, BoundedTransformRoundTrips) {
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

double quadratic(const std::vector<double>& x) {
    return (x[0] - 1.0) * (x[0] - 1.0) + (x[1] - 2.0) * (x[1] - 2.0);
}

TEST(NelderMead, ImprovesOnTheStartingSimplex) {
    registerAlwaysInBandType();
    auto f = [](const std::vector<double>& x, bool) { publishInBandRate(); return quadratic(x); };
    const std::vector<double> L{0.01, 0.01}, U{10.0, 10.0};
    const auto best = nelderMead(f, {{4.0, 4.0}, {5.0, 4.0}, {4.0, 5.0}}, L, U, 1e-8, 300);
    EXPECT_LT(quadratic(best), 0.1 * quadratic({4.0, 4.0}));   // starting best: 13
}

// Regression (2026-12-06). Adaptive coefficients stalled near (1.62, 2.26) with loss 0.45.
// With fixed coefficients, both optimizers reach (1, 2) within 0.01 in each coordinate.
TEST(NelderMead, ConvergesToTheMinimumOfAQuadratic) {
    registerAlwaysInBandType();
    auto f = [](const std::vector<double>& x, bool) { publishInBandRate(); return quadratic(x); };
    const std::vector<double> L{0.01, 0.01}, U{10.0, 10.0};
    const auto best = nelderMead(f, {{4.0, 4.0}, {5.0, 4.0}, {4.0, 5.0}}, L, U, 1e-8, 300);
    EXPECT_NEAR(best[0], 1.0, 1e-2);
    EXPECT_NEAR(best[1], 2.0, 1e-2);
}

TEST(NelderMead, ResultStaysInsideTheBounds) {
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

// In-band start: when a vertex already has every rate in its band, ProgressiveEI only re-simulates
// its start point. A point starts EI at most once, so no vertex is simulated more than twice.
// EI is the only step that re-evaluates an existing vertex, so repeated evaluation points
// count the EI starts.
TEST(NelderMead, EIStartsFromEachPointAtMostOnce) {
    registerAlwaysInBandType();
    std::vector<std::pair<std::vector<double>, int>> evaluations;   // point -> times evaluated
    auto f = [&](const std::vector<double>& x, bool) {
        auto it = std::find_if(evaluations.begin(), evaluations.end(),
                               [&](const auto& e) { return e.first == x; });
        if (it == evaluations.end()) evaluations.push_back({x, 1});
        else ++it->second;
        publishInBandRate();
        return quadratic(x);
    };
    const std::vector<double> L{0.01, 0.01}, U{10.0, 10.0};
    nelderMead(f, {{4.0, 4.0}, {5.0, 4.0}, {4.0, 5.0}}, L, U, 1e-8, 30);
    int reEvaluated = 0, maxEvaluations = 0;
    for (const auto& e : evaluations) {
        if (e.second > 1) ++reEvaluated;
        maxEvaluations = std::max(maxEvaluations, e.second);
    }
    // EI ran (some vertex was re-simulated) ...
    EXPECT_GE(reEvaluated, 1);
    // ... but no vertex was re-simulated more than once: a point starts EI at most once.
    EXPECT_LE(maxEvaluations, 2);
    // NOTE (2026-12-07, EI starts per point)
    // The old assertion capped starts at one per original simplex slot.
    // A replacement gets its own label and can start EI once.
    // // At most one EI attempt per initial lineage (3 vertices -> 3 lineages).
    // EXPECT_LE(reEvaluated, 3);
}

// Regression test for the simplex collapse: EI returns its start vertex; inserting that copy
// made two vertices identical and the 1-D simplex could no longer move (stuck at x = 2).
TEST(NelderMead, EIDoesNotCollapseTheSimplex) {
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
TEST(NelderMead, LowerReEvaluationOfADuplicateVertexIsRecorded) {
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

// Same case for a vertex that is NOT the best: once its lower re-evaluation is stored, it becomes
// the best vertex, and both the recorded best value and the returned parameters follow it.
// EI starts only from the best vertex, so a non-best start happens only on the CA3/CA1 first
// NM step, which starts EI from the original first vertex (label 0).
TEST(NelderMead, LowerReEvaluationMakesANonBestVertexTheBest) {
    if (!kEIFirstStepFromX0) GTEST_SKIP() << "needs the first-step EI from the first vertex (CA3/CA1 settings)";
    registerNeverInBandType();   // EI raises x[0] away from the minimum, so it returns its start
    std::vector<std::vector<double>> seen;
    auto f = [&](const std::vector<double>& x, bool) {
        publishLowRate();
        const bool again = std::find(seen.begin(), seen.end(), x) != seen.end();
        if (!again) seen.push_back(x);
        return quadratic(x) - (again ? 100.0 : 0.0);   // a repeat simulation of a point is 100 lower
    };
    const std::vector<double> L{0.01, 0.01}, U{1.0e3, 10.0};   // EI steps never reach the bound
    gLastLoggedBest = 0.0;
    // First vertex (4, 4): f = 13, not the best (2, 2): f = 1. EI re-simulates (4, 4) at 13 - 100 = -87.
    const auto best = nelderMead(f, {{4.0, 4.0}, {2.0, 2.0}, {2.0, 3.0}}, L, U, -1e9, 2);
    EXPECT_NEAR(gLastLoggedBest, -87.0, 1e-9);
    // (4, 4) up to the roundoff of the bounds transform (it was evaluated as x(z(4, 4))).
    ASSERT_EQ(gLastLoggedParams.size(), 2u);
    EXPECT_NEAR(gLastLoggedParams[0], 4.0, 1e-9);
    EXPECT_NEAR(gLastLoggedParams[1], 4.0, 1e-9);
    EXPECT_EQ(best, gLastLoggedParams);
}

// EI chain (2026-12-06). When an EI candidate is accepted and more attempts are allowed, the next
// attempt must restart from that accepted point, never from the original start again. Firing rates
// stay below their band here, so EI always moves and its last step is its best point.
TEST(NelderMead, RepeatedEIRestartsFromTheAcceptedPoint) {
    opt::ProgressiveEI::RegisterNeuronType("DG_GC", 5000.0, 6000.0, {0});   // band never reached
    std::vector<std::vector<double>> sequence;                              // every evaluation, in order
    auto f = [&](const std::vector<double>& x, bool) {
        opt::ProgressiveEI::UpdateFiringRate("DG_GC", x[0]);
        sequence.push_back(x);
        return (x[0] - 1.0e5) * (x[0] - 1.0e5) + (x[1] - 2.0) * (x[1] - 2.0);
    };
    // The optimum and upper bound are far away, so no EI step is clamped onto an earlier point.
    const std::vector<double> L{0.01, 0.01}, U{1.0e6, 10.0};
    gLastLoggedBest = 0.0;
    testing::internal::CaptureStdout();
    const auto best = nelderMead(f, {{4.0, 4.0}, {5.0, 4.0}, {4.0, 5.0}}, L, U, -1e9, 4);
    const std::string log = testing::internal::GetCapturedStdout();

    // In this test only an EI start is simulated a second time.
    int immediateRestarts = 0;
    std::vector<std::pair<std::vector<double>, int>> counts;
    for (size_t i = 0; i < sequence.size(); ++i) {
        auto it = std::find_if(counts.begin(), counts.end(), [&](const auto& c) { return c.first == sequence[i]; });
        if (it == counts.end()) { counts.push_back({sequence[i], 1}); continue; }
        ++it->second;
        // A restart from the accepted point re-simulates the evaluation just before it (EI's best step).
        if (i > 0 && sequence[i - 1] == sequence[i]) ++immediateRestarts;
    }
    // No point starts EI twice, so no point is simulated more than twice.
    for (const auto& c : counts) EXPECT_LE(c.second, 2) << "x = (" << c.first[0] << ", " << c.first[1] << ")";
    if (kTestMaxEIAttempts > 1) {
        EXPECT_GE(immediateRestarts, 1);   // the second attempt started from the accepted EI point
        EXPECT_NE(log.find("attempt 2/"), std::string::npos);
    } else {
        EXPECT_EQ(log.find("attempt 2/"), std::string::npos);   // one attempt per NM iteration
    }
    // The logged best point is exactly one of the simulated parameter vectors (so the logger finds
    // that evaluation), and the logged best-so-far is the objective of the returned point.
    EXPECT_NE(std::find(sequence.begin(), sequence.end(), gLastLoggedParams), sequence.end());
    EXPECT_EQ(gLastLoggedParams, best);
    EXPECT_NEAR(gLastLoggedBest, (best[0] - 1.0e5) * (best[0] - 1.0e5) + (best[1] - 2.0) * (best[1] - 2.0), 1e-6);
}

// The first EI start: the original first vertex (label 0) when the settings ask for it (CA3/CA1),
// otherwise the best vertex. Here the first vertex is the worst one.
TEST(NelderMead, FirstEIStartFollowsTheSettings) {
    registerNeverInBandType();
    std::vector<std::vector<double>> sequence;
    auto f = [&](const std::vector<double>& x, bool) { publishLowRate(); sequence.push_back(x); return quadratic(x); };
    const std::vector<double> L{0.01, 0.01}, U{10.0, 10.0};
    const std::vector<std::vector<double>> start{{5.0, 5.0}, {1.5, 2.5}, {2.0, 2.0}};   // f = 25, 0.5, 1
    nelderMead(f, start, L, U, -1e9, 2);
    ASSERT_GE(sequence.size(), 4u);
    // Evaluations 0-2 are the initial vertices; evaluation 3 is the first EI start.
    EXPECT_EQ(sequence[3], kEIFirstStepFromX0 ? sequence[0] : sequence[1]);
}

// An EI point that is accepted with every rate in band never starts EI (it would come back unchanged).
TEST(NelderMead, AcceptedInBandEIPointDoesNotStartEI) {
    opt::ProgressiveEI::RegisterNeuronType("DG_GC", 2.0, 3.0, {0});
    std::vector<std::vector<double>> sequence;
    auto f = [&](const std::vector<double>& x, bool) {
        opt::ProgressiveEI::UpdateFiringRate("DG_GC", x[0]);   // EI raises x[0] into [2, 3] in a few steps
        sequence.push_back(x);
        return (x[0] - 2.5) * (x[0] - 2.5) + (x[1] - 2.0) * (x[1] - 2.0);
    };
    const std::vector<double> L{0.01, 0.01}, U{10.0, 10.0};
    testing::internal::CaptureStdout();
    nelderMead(f, {{1.5, 2.0}, {1.0, 2.0}, {1.0, 3.0}}, L, U, -1e9, 4);
    const std::string log = testing::internal::GetCapturedStdout();
    // Objectives of the EI points accepted in band, from lines "accepted (...), f=<F> [IN FIRING RATE BAND]".
    std::vector<double> acceptedInBand;
    const std::string key = "), f=";
    for (size_t pos = log.find("accepted ("); pos != std::string::npos; pos = log.find("accepted (", pos + 1)) {
        const size_t eol = log.find('\n', pos);
        const std::string line = log.substr(pos, eol - pos);
        if (line.find("[IN FIRING RATE BAND]") == std::string::npos) continue;
        acceptedInBand.push_back(std::stod(line.substr(line.find(key) + key.size())));
    }
    ASSERT_FALSE(acceptedInBand.empty());
    // Such a point is simulated once only: it never starts EI.
    auto obj = [](const std::vector<double>& x) { return (x[0] - 2.5) * (x[0] - 2.5) + (x[1] - 2.0) * (x[1] - 2.0); };
    for (double fa : acceptedInBand) {
        for (const auto& x : sequence) {
            if (std::fabs(obj(x) - fa) > 1e-5 * std::max(1.0, std::fabs(fa))) continue;   // printed with 6 digits
            EXPECT_EQ(std::count(sequence.begin(), sequence.end(), x), 1) << "x = (" << x[0] << ", " << x[1] << ")";
        }
    }
}

// Regression (2026-12-06). A vertex on a bound of a very wide box: x(z(x)) differs from x by about
// (U - L) * 1e-12, so a duplicate test on x(z) missed EI's unchanged start and inserted it a second
// time. Duplicates are now found on the exact evaluated parameters.
TEST(NelderMead, DuplicateOnAWideBoxIsNotInsertedTwice) {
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
TEST(NelderMead, NaNLossesRankAsWorst) {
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
TEST(NelderMead, SuppliedObjectiveOfAnInfeasibleVertexIsNotUsed) {
    registerAlwaysInBandType();
    auto f = [](const std::vector<double>& x, bool) { publishInBandRate(); return x[0]; };
    const std::vector<double> L{0.0}, U{2.0};
    const std::vector<double> given{-1.0, 1.0};
    const auto best = nelderMead(f, {{-1.0}, {1.0}}, L, U, 0.0, 3, &given);
    EXPECT_GE(best[0], 0.0);
}

// EI starts only from the best vertex (2026-12-07). When the best vertex has already started EI,
// EI is skipped for that iteration even if worse vertices have not started EI.
TEST(NelderMead, EIStartsOnlyFromTheBestVertex) {
    registerNeverInBandType();   // EI raises x[0]; it often returns its start
    auto f = [&](const std::vector<double>& x, bool) { publishLowRate(); return quadratic(x); };
    const std::vector<double> L{0.01, 0.01}, U{1.0e3, 10.0};
    testing::internal::CaptureStdout();
    nelderMead(f, {{4.0, 4.0}, {6.0, 4.0}, {4.0, 6.0}}, L, U, -1e9, 12);
    const std::string log = testing::internal::GetCapturedStdout();
    // Every first EI start of an iteration is the "Current Best" printed just before it (same
    // parameters and objective, same print format).
    const std::string bestTag = "Current Best: ", startTag = " attempt 1/";
    std::string lastBest;
    int starts = 0;
    std::vector<double> startObjectives;
    size_t pos = 0;
    while (pos < log.size()) {
        const size_t eol = std::min(log.find('\n', pos), log.size());
        const std::string line = log.substr(pos, eol - pos);
        if (line.rfind(bestTag, 0) == 0) lastBest = line.substr(bestTag.size());
        const size_t at = line.find(" start (x) -> ");
        if (line.find(startTag) != std::string::npos && at != std::string::npos) {
            ++starts;
            EXPECT_EQ(line.substr(at + std::string(" start (x) -> ").size()), lastBest) << line;
            const std::string objTag = "with Objective: ";
            startObjectives.push_back(std::stod(line.substr(line.find(objTag) + objTag.size())));
        }
        pos = eol + 1;
    }
    // EI ran again after NM found a new best vertex, and started from that strictly better vertex.
    ASSERT_GE(starts, 2);
    EXPECT_LT(startObjectives.back(), startObjectives.front());
    // At least once the best vertex had already started EI, and EI was skipped.
    EXPECT_NE(log.find("the best vertex has already started EI"), std::string::npos);
}

// ---------------- rebuild-simplex trigger (NMRebuildSimplex.h) ----------------
namespace {
std::vector<double> runWithRebuild(const std::function<double(const std::vector<double>&, bool)>& f,
                                   const std::vector<double>& L, const std::vector<double>& U, double tol, int maxIt,
                                   const NMRebuildOptions* rebuild, std::string* log) {
    const std::vector<std::vector<double>> simplex{{4.0, 4.0}, {5.0, 4.0}, {4.0, 5.0}};
    testing::internal::CaptureStdout();
    auto best = nelderMead(f, simplex, L, U, tol, maxIt, nullptr, rebuild);
    *log = testing::internal::GetCapturedStdout();
    return best;
}
int countRebuilds(const std::string& log) {
    int n = 0;
    for (size_t p = log.find("(rebuild simplex)"); p != std::string::npos; p = log.find("(rebuild simplex)", p + 1)) ++n;
    return n;
}
}  // namespace

// A flat loss never improves: with K = 3 the iterations are 1 (initial), 2-4, rebuild 5, 6-8, rebuild 9.
TEST(NelderMead, RebuildFollowsKIterationsWithoutImprovement) {
    registerAlwaysInBandType();
    auto f = [](const std::vector<double>&, bool) { publishInBandRate(); return 5.0; };
    const std::vector<double> L{0.01, 0.01}, U{10.0, 10.0};
    NMRebuildOptions on;
    on.enabled = true;
    on.improvement_below_percent = 1.0;
    on.k_iterations = 3;
    on.seed = 1;
    std::string log;
    runWithRebuild(f, L, U, -1.0, 9, &on, &log);
    EXPECT_EQ(countRebuilds(log), 2);
    // Each rebuild evaluates n = 2 new vertices; the best vertex is kept, not re-evaluated or replaced.
    int rebuiltVertices = 0;
    for (size_t p = log.find("Rebuild -> "); p != std::string::npos; p = log.find("Rebuild -> ", p + 1)) ++rebuiltVertices;
    EXPECT_EQ(rebuiltVertices, 2 * 2);
    EXPECT_NE(log.find("---- NM Iteration 5 (rebuild simplex) ----"), std::string::npos);
    EXPECT_NE(log.find("---- NM Iteration 9 (rebuild simplex) ----"), std::string::npos);
    EXPECT_EQ(log.find("---- NM Iteration 10"), std::string::npos);   // max_iterations is unchanged

    NMRebuildOptions off = on;
    off.enabled = false;
    runWithRebuild(f, L, U, -1.0, 9, &off, &log);
    EXPECT_EQ(countRebuilds(log), 0);
    runWithRebuild(f, L, U, -1.0, 9, nullptr, &log);
    EXPECT_EQ(countRebuilds(log), 0);

    // A stall found at the last allowed iteration does not add an iteration.
    runWithRebuild(f, L, U, -1.0, 8, &on, &log);
    EXPECT_EQ(countRebuilds(log), 1);
    EXPECT_EQ(log.find("---- NM Iteration 9"), std::string::npos);
}

// Rebuilt vertices stay inside the bounds, and a rebuild never loses the best point.
TEST(NelderMead, RebuildKeepsTheBestPointAndTheBounds) {
    registerAlwaysInBandType();
    const std::vector<double> L{0.01, 0.5}, U{10.0, 3.0};
    bool outside = false;
    auto f = [&](const std::vector<double>& x, bool) {
        publishInBandRate();
        for (size_t j = 0; j < x.size(); ++j) outside = outside || x[j] < L[j] || x[j] > U[j];
        return quadratic(x);
    };
    NMRebuildOptions on;
    on.enabled = true;
    on.improvement_below_percent = 50.0;   // rebuilds often
    on.k_iterations = 2;
    on.seed = 3;
    gLoggedBestHistory.clear();
    std::string log;
    const auto best = runWithRebuild(f, L, U, -1.0, 30, &on, &log);
    EXPECT_GT(countRebuilds(log), 0);
    EXPECT_FALSE(outside);
    for (size_t i = 1; i < gLoggedBestHistory.size(); ++i)
        EXPECT_LE(quadratic(gLoggedBestHistory[i]), quadratic(gLoggedBestHistory[i - 1])) << "iteration " << i;
    EXPECT_EQ(best, gLoggedBestHistory.back());
}

// The stall test: improvement over the last K iterations below x% of the older best loss.
TEST(NelderMead, StallDetectorUsesTheWindow) {
    NMRebuildOptions o;
    o.enabled = true;
    o.improvement_below_percent = 1.0;
    o.k_iterations = 2;
    NMStallDetector d(&o);
    d.reset(100.0);
    EXPECT_FALSE(d.stalled(99.5));   // only 1 iteration so far
    EXPECT_FALSE(d.stalled(98.0));   // 100  -> 98.0 over 2 iterations: 2.0%
    EXPECT_FALSE(d.stalled(97.9));   // 99.5 -> 97.9: 1.6%
    EXPECT_TRUE(d.stalled(97.5));    // 98.0 -> 97.5: 0.51% < 1%
    d.reset(97.5);                   // after a rebuild the window starts again
    EXPECT_FALSE(d.stalled(97.5));
    EXPECT_TRUE(d.stalled(97.5));    // 0% over 2 iterations

    NMRebuildOptions off = o;
    off.enabled = false;
    // An improvement of exactly x% is not "less than x%" (no floating-point false trigger).
    NMRebuildOptions seven = o;
    seven.improvement_below_percent = 7.0;
    seven.k_iterations = 1;
    NMStallDetector exact(&seven);
    exact.reset(100.0);
    EXPECT_FALSE(exact.stalled(93.0));       // exactly 7%
    exact.reset(100.0);
    EXPECT_TRUE(exact.stalled(93.0001));     // just under 7%
    exact.reset(100.0);
    EXPECT_TRUE(exact.stalled(93.000000000001));   // 6.999999999999%: still under 7%
    exact.reset(4.2179952764806);
    EXPECT_TRUE(exact.stalled(3.9227356071269583));   // 6.9999999999999996% (exact test, not rounded)
    EXPECT_EQ(nmExactSignOfSum({1.0, 0.1, -1.0, 0.1}), 0);
    EXPECT_EQ(nmExactSignOfSum({1.0, 1e16, 1.0, 1.0, -1.0, 1e16}), 1);   // 1e16 + 1 - 1e16 = 1
    EXPECT_EQ(nmExactSignOfSum({0.1, 3.0, -1.0, 0.30000000000000004}), -1);

    NMStallDetector never(&off);
    never.reset(1.0);
    for (int i = 0; i < 5; ++i) EXPECT_FALSE(never.stalled(1.0));
}

// rebuild_jitter_sigma sets the spread of the rebuilt vertices around the best point.
TEST(NelderMead, RebuildJitterSigmaSetsTheSpread) {
    const std::vector<double> best{1.0, 2.0}, L{0.01, 0.01}, U{100.0, 100.0};
    auto maxLogStep = [&](double sigma) {
        std::mt19937_64 rng(5);
        double m = 0.0;
        for (int i = 0; i < 200; ++i) {
            const auto x = nmRebuildVertex(best, L, U, rng, sigma);
            for (size_t j = 0; j < x.size(); ++j) m = std::max(m, std::abs(std::log(x[j] / best[j])));
        }
        return m;
    };
    EXPECT_LT(maxLogStep(0.001), 0.01);   // 200 x 2 draws stay within about 4 sigma
    EXPECT_GT(maxLogStep(0.3), 0.3);
    EXPECT_LT(maxLogStep(0.3), 2.0);
}
