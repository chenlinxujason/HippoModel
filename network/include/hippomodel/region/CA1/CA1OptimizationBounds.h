#pragma once

#include "hippomodel/optimizer/OptimizationBounds.h"

#include <string>
#include <vector>

namespace hippomodel::CA1 {

using CA1OptimizationBounds = hippomodel::OptimizationBounds;

// NOTE (2026-12-09): One bound pair per connection, in the order of parameter_names (the connection
// order of CA1ConnectionSetup.cpp, see listCA1Connections()). initGuess follows parameter_names.
CA1OptimizationBounds makeCA1OptimizationBounds(const std::vector<std::string>& parameter_names,
                                                 const std::vector<double>& initGuess);

}  // namespace hippomodel::CA1
