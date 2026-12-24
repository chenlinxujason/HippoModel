#pragma once

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <limits>
#include <numeric>
#include <stdexcept>

namespace hippomodel {

// Yu et al., Research Square v1, Methods, network-level optimization.
// A deviation of 10% contributes 0.1 to the dimensionless loss.
inline double absoluteRelativeError(double value, double target) {
    if (!std::isfinite(target) || target == 0.0)
        throw std::invalid_argument("Relative error requires a finite nonzero target");
    if (!std::isfinite(value))
        throw std::domain_error("Cannot score a nonfinite population measurement");
    return std::abs(value - target) / std::abs(target);
}

inline double bandPowerError(double& ratio, double target) {
    // Unscored diagnostic bands may have zero targets. Their error is undefined.
    if (target == 0.0) return std::numeric_limits<double>::quiet_NaN();
    // Retain the 100% penalty for an undefined spectrum, in relative units.
    if (!std::isfinite(ratio)) return 1.0;
    ratio = std::clamp(ratio, 0.0, 1.0);
    return absoluteRelativeError(ratio, target);
}

inline double meanBandLoss(std::initializer_list<double> errors) {
    if (errors.size() == 0) throw std::invalid_argument("Select at least one oscillation band");
    const double sum = std::accumulate(errors.begin(), errors.end(), 0.0);
    if (!std::isfinite(sum)) throw std::domain_error("Invalid error for a selected oscillation band");
    return sum / static_cast<double>(errors.size());
}

}  // namespace hippomodel
