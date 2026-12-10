#pragma once

// NEW (2026-12-09): CA3 connectivity file (.h5): the neuron groups and the loader.
// See src/region/CA3/CA3LoadConnectivity.cpp.

#include "hippomodel/config/RuntimeConfig.h"
#include "hippomodel/io/ConnectivityData.h"
#include "hippomodel/io/ConnectivityLoader.h"

#include <vector>

namespace hippomodel::CA3 {

// The CA3 neuron groups in the .h5 file, in the order of the table.
const std::vector<ConnectivityGroup>& ca3ConnectivityGroups();

// Loads the groups above and every connection in `connections` (from CA3ConnectionSetup.cpp).
ConnectivityData loadCA3Connectivity(const RuntimeConfig& cfg, const std::vector<Connection>& connections);

}  // namespace hippomodel::CA3
