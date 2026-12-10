#pragma once

#include <map>
#include <string>

namespace hippomodel::DG {

// Stage 1 baseline weight of every connection, by connection name (see DGBaselineWeights.cpp).
std::map<std::string, float> DGBaselineWeights();

// The scaling factors for a fixed-weight run with [run] weights = "optimized", as text: one number per
// connection in the order of DGConnectionSetup.cpp (see DGBaselineWeights.cpp).
std::string DGOptimizedScalingFactors();

}  // namespace hippomodel::DG
