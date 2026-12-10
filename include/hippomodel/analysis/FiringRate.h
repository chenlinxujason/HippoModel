#pragma once

#include <vector>

namespace hippomodel {

double meanFiringRate(const std::vector<float>& firing_rates);
double perNeuronPercentError(const std::vector<float>& rates, double target_hz);
double firingRatePenalty(double mean, double lower_bound, double upper_bound, double percent_error);
// NOTE (2026-12-06, zero-target division)
// Relative error divided by zero for an exactly zero target. Use 100 * abs(value)
// in that case and 100 * abs(value - target) / target otherwise.
double percentErrorSafe(double value, double target);

}  // namespace hippomodel
