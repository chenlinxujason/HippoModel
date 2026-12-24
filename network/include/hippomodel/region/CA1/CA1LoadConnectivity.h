#pragma once

// NEW (2026-12-09): CA1 connectivity file (.h5): the neuron groups and the loader.
// See src/region/CA1/CA1LoadConnectivity.cpp.

#include "hippomodel/config/RuntimeConfig.h"
#include "hippomodel/io/ConnectivityData.h"
#include "hippomodel/io/ConnectivityLoader.h"

#include <vector>

namespace hippomodel::CA1 {

// The CA1 neuron groups in the .h5 file, in the order of the table.
const std::vector<ConnectivityGroup>& ca1ConnectivityGroups();

// Loads the groups above and every connection in `connections` (from CA1ConnectionSetup.cpp).
ConnectivityData loadCA1Connectivity(const RuntimeConfig& cfg, const std::vector<Connection>& connections);

}  // namespace hippomodel::CA1
