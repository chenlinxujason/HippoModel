#pragma once

#include <map>
#include <string>

namespace hippomodel::CA3 {

// Stage 1 baseline weight of every connection, by connection name (see CA3BaselineWeights.cpp).
std::map<std::string, float> CA3BaselineWeights();

// The scaling factors for a fixed-weight run with [run] weights = "optimized", as text: one number per
// connection in the order of CA3ConnectionSetup.cpp (see CA3BaselineWeights.cpp).
std::string CA3OptimizedScalingFactors();

}  // namespace hippomodel::CA3
