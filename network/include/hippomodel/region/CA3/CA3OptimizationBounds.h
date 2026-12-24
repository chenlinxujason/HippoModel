#pragma once

#include "hippomodel/optimizer/OptimizationBounds.h"

#include <string>
#include <vector>

namespace hippomodel::CA3 {

using CA3OptimizationBounds = hippomodel::OptimizationBounds;

// NOTE (2026-12-09): One bound pair per connection, in the order of parameter_names (the connection
// order of CA3ConnectionSetup.cpp, see listCA3Connections()). initGuess follows parameter_names.
CA3OptimizationBounds makeCA3OptimizationBounds(const std::vector<std::string>& parameter_names,
                                                 const std::vector<double>& initGuess);

}  // namespace hippomodel::CA3
