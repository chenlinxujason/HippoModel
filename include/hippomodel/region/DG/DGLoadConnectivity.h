#pragma once

// NEW (2026-12-09): DG connectivity file (.h5): the neuron groups and the loader.
// See src/region/DG/DGLoadConnectivity.cpp.

#include "hippomodel/config/RuntimeConfig.h"
#include "hippomodel/io/ConnectivityData.h"
#include "hippomodel/io/ConnectivityLoader.h"

#include <vector>

namespace hippomodel::DG {

// The DG neuron groups in the .h5 file, in the order of the table.
const std::vector<ConnectivityGroup>& dgConnectivityGroups();

// Loads the groups above and every connection in `connections` (from DGConnectionSetup.cpp).
ConnectivityData loadDGConnectivity(const RuntimeConfig& cfg, const std::vector<Connection>& connections);

}  // namespace hippomodel::DG
