#pragma once

#include "hippomodel/config/RuntimeConfig.h"
#include "hippomodel/network/DGNetworkContext.h"

#include "hippomodel/network/RunOnlyNetworkOptions.h"

#include <memory>
#include <vector>

namespace hippomodel::DG {

// NEW (2026-12-09): the connections of DGConnectionSetup.cpp, without building the network
// (dry run). Their order is the optimizer's parameter order.
std::vector<Connection> listDGConnections();

std::unique_ptr<DGNetworkContext> buildDGNetwork(const RuntimeConfig& cfg, const std::vector<double>& scaling_factors,
    const RunOnlyNetworkOptions* run_only = nullptr);
void scaleDGWeights(DGNetworkContext& ctx, const std::vector<double>& scaling_factors);

}  // namespace hippomodel::DG
