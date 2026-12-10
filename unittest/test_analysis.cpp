// Loss helpers (firing-rate errors) and spectral analysis (PSD, rhythm ratios).

#include "hippomodel/analysis/FiringRate.h"
#include "hippomodel/analysis/PSD.h"

#include <gtest/gtest.h>

#include <cmath>
#include <vector>

namespace {

constexpr double kPi = 3.14159265358979323846;

// A population time series: sinusoid at f_hz plus a constant, sampled at fs_hz.
std::vector<double> sinusoid(double f_hz, double fs_hz, double seconds) {
    std::vector<double> x(static_cast<size_t>(fs_hz * seconds));
    for (size_t i = 0; i < x.size(); ++i) x[i] = 5.0 + std::sin(2.0 * kPi * f_hz * static_cast<double>(i) / fs_hz);
    return x;
}

}  // namespace

TEST(FiringRate, MeanAndPerNeuronError) {
    EXPECT_DOUBLE_EQ(hippomodel::meanFiringRate({}), 0.0);
    EXPECT_DOUBLE_EQ(hippomodel::meanFiringRate({1.0f, 2.0f, 3.0f}), 2.0);
    // |1-2|/2 and |3-2|/2 -> 50 % each
    EXPECT_DOUBLE_EQ(hippomodel::perNeuronPercentError({1.0f, 3.0f}, 2.0), 50.0);
    EXPECT_DOUBLE_EQ(hippomodel::perNeuronPercentError({1.0f}, 0.0), 0.0);
}

TEST(FiringRate, PenaltyIsZeroInsideTheBand) {
    EXPECT_DOUBLE_EQ(hippomodel::firingRatePenalty(1.0, 0.5, 2.0, 37.0), 0.0);
    EXPECT_DOUBLE_EQ(hippomodel::firingRatePenalty(0.5, 0.5, 2.0, 37.0), 0.0);   // band is inclusive
    EXPECT_DOUBLE_EQ(hippomodel::firingRatePenalty(2.5, 0.5, 2.0, 37.0), 37.0);
    EXPECT_DOUBLE_EQ(hippomodel::firingRatePenalty(0.1, 0.5, 2.0, 37.0), 37.0);
}

TEST(FiringRate, PercentErrorSafe) {
    EXPECT_DOUBLE_EQ(hippomodel::percentErrorSafe(0.3, 0.2), 100.0 * 0.1 / 0.2);   // usual formula
    EXPECT_DOUBLE_EQ(hippomodel::percentErrorSafe(0.1, 0.2), 50.0);
    EXPECT_DOUBLE_EQ(hippomodel::percentErrorSafe(0.3, 0.0), 30.0);                // zero target: finite
    EXPECT_TRUE(std::isfinite(hippomodel::percentErrorSafe(0.0, 0.0)));
}

TEST(PSD, RhythmRatioFindsTheDominantBand) {
    const double fs = 200.0;   // 5 ms bins
    const auto beta = sinusoid(15.0, fs, 10.0);
    const auto theta = sinusoid(6.0, fs, 10.0);
    const double betaInBeta = hippomodel::rhythmRatio(beta, fs, 10.0, 19.0, 1.0, 60.0);
    const double betaInTheta = hippomodel::rhythmRatio(theta, fs, 10.0, 19.0, 1.0, 60.0);
    const double thetaInTheta = hippomodel::rhythmRatio(theta, fs, 4.0, 8.0, 1.0, 60.0);
    EXPECT_GT(betaInBeta, 0.8);
    EXPECT_LT(betaInTheta, 0.2);
    EXPECT_GT(thetaInTheta, 0.8);
}

TEST(PSD, RhythmRatioOfTooShortSignalIsNaN) {
    EXPECT_TRUE(std::isnan(hippomodel::rhythmRatio({1.0, 2.0, 3.0}, 200.0, 10.0, 19.0, 1.0, 60.0)));
}

TEST(PSD, NormalizedPSDHasFixedLengthForAnyBinSize) {
    // 10 s of data with 5 ms, 2 ms and 1 ms bins: the output always has nfft/2 + 1 bins and
    // never writes past the FFT buffer (nperseg is capped at nfft).
    for (double bin_ms : {5.0, 2.0, 1.0}) {
        const double fs = 1000.0 / bin_ms;
        std::vector<double> psd;
        hippomodel::computeNormalizedPSD(sinusoid(15.0, fs, 10.0), fs, psd, 1024);
        ASSERT_EQ(psd.size(), 513u) << "bin_ms " << bin_ms;
        for (double v : psd) EXPECT_TRUE(std::isfinite(v)) << "bin_ms " << bin_ms;
    }
}
