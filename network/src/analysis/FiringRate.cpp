#include "hippomodel/analysis/FiringRate.h"

#include <numeric>

namespace hippomodel {

double meanFiringRate(const std::vector<float>& firing_rates) {
    if (firing_rates.empty()) return 0.0;
    return std::accumulate(firing_rates.begin(), firing_rates.end(), 0.0) / static_cast<double>(firing_rates.size());
}

}  // namespace hippomodel
