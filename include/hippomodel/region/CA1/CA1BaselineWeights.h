#pragma once

#include <map>
#include <string>

namespace hippomodel::CA1 {

// Stage 1 baseline weight of every connection, by connection name (see CA1BaselineWeights.cpp).
std::map<std::string, float> CA1BaselineWeights();

// The scaling factors for a fixed-weight run with [run] weights = "optimized", as text: one number per
// connection in the order of CA1ConnectionSetup.cpp (see CA1BaselineWeights.cpp).
std::string CA1OptimizedScalingFactors();

}  // namespace hippomodel::CA1
