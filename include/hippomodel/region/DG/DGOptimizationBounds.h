#pragma once

#include "hippomodel/optimizer/OptimizationBounds.h"

#include <string>
#include <vector>

namespace hippomodel::DG {

using OptimizationBounds = hippomodel::OptimizationBounds;

// NOTE (2026-12-09): One bound pair per connection, in the order of parameter_names (the connection
// order of DGConnectionSetup.cpp, see listDGConnections()). initGuess follows parameter_names.
OptimizationBounds makeDGOptimizationBounds(const std::vector<std::string>& parameter_names,
                                             const std::vector<double>& initGuess);

}  // namespace hippomodel::DG
