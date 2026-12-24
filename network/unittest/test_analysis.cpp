// Loss helpers (firing-rate errors) and spectral analysis (PSD, rhythm ratios).

#include "hippomodel/analysis/FiringRate.h"
#include "hippomodel/analysis/PSD.h"
#include "hippomodel/loss/EvaluationResult.h"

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

TEST(FiringRate, RelativeErrorUsesPopulationMeanAndTarget) {
    using namespace hippomodel;
    EXPECT_DOUBLE_EQ(meanFiringRate({}), 0.0);
    EXPECT_DOUBLE_EQ(absoluteRelativeError(meanFiringRate({1.0f, 3.0f}), 2.0), 0.0);
    EXPECT_DOUBLE_EQ(absoluteRelativeError(1.5, 2.0), 0.25);
    EXPECT_DOUBLE_EQ(absoluteRelativeError(3.0, 2.0), 0.5);
    EXPECT_DOUBLE_EQ(absoluteRelativeError(0.0, 2.0), 1.0);
    EXPECT_THROW(absoluteRelativeError(0.1, 0.0), std::invalid_argument);
    EXPECT_THROW(absoluteRelativeError(std::nan(""), 1.0), std::domain_error);
}

TEST(NetworkLoss, SumAcrossPopulationsAndAverageAcrossSelectedBands) {
    using namespace hippomodel;
    EvaluationResult result;
    result.ordered_firing_rate_errors = {0.25, 0.5, 0.0};
    EXPECT_DOUBLE_EQ(result.firingRateLoss(), 0.75);
    result.beta_ratio = 0.125;
    result.gamma_ratio = 0.625;
    result.beta_error = bandPowerError(result.beta_ratio, 0.25);
    result.gamma_error = bandPowerError(result.gamma_ratio, 0.50);
    EXPECT_DOUBLE_EQ(result.oscillationLoss(), 0.5);
    EXPECT_DOUBLE_EQ(meanBandLoss({result.beta_error, result.gamma_error}), 0.375);
    EXPECT_THROW(meanBandLoss({}), std::invalid_argument);
    double missing = std::nan("");
    EXPECT_DOUBLE_EQ(bandPowerError(missing, 0.3), 1.0);
    EXPECT_THROW(meanBandLoss({bandPowerError(result.gamma_ratio, 0)}), std::domain_error);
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
