#include "hippomodel/analysis/FiringRate.h"

#include <cmath>
#include <numeric>

namespace hippomodel {

double meanFiringRate(const std::vector<float>& firing_rates) {
    if (firing_rates.empty()) return 0.0;
    return std::accumulate(firing_rates.begin(), firing_rates.end(), 0.0) / static_cast<double>(firing_rates.size());
}

double perNeuronPercentError(const std::vector<float>& rates, double target_hz) {
    if (rates.empty() || target_hz <= 0.0) return 0.0;
    double acc = 0.0;
    for (float x : rates) {
        acc += std::abs(static_cast<double>(x) - target_hz) / target_hz * 100.0;
    }
    return acc / static_cast<double>(rates.size());
}

double firingRatePenalty(double mean, double lower_bound, double upper_bound, double percent_error) {
    if (mean >= lower_bound && mean <= upper_bound) {
        return 0.0;
    }
    return percent_error;
}

// NOTE (2026-12-06, zero-target division)
// Relative error divided by zero for an exactly zero target. Use 100 * abs(value)
// in that case and 100 * abs(value - target) / target otherwise.
double percentErrorSafe(double value, double target) {
    // Exactly the old formula for every non-zero target (including tiny or negative ones);
    // only an exactly-zero target, which used to give inf/NaN, gets the finite fallback.
    if (target != 0.0) return 100.0 * std::abs(value - target) / target;
    return 100.0 * std::abs(value);
}

}  // namespace hippomodel
