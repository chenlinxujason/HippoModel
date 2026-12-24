#pragma once

#include "hippomodel/config/RuntimeConfig.h"
#include "hippomodel/network/CA1NetworkContext.h"

#include "hippomodel/network/RunOnlyNetworkOptions.h"

#include <memory>
#include <vector>

namespace hippomodel::CA1 {

// NEW (2026-12-09): the connections of CA1ConnectionSetup.cpp, without building the network
// (dry run). Their order is the optimizer's parameter order.
std::vector<Connection> listCA1Connections();

std::unique_ptr<CA1NetworkContext> buildCA1Network(
    const RuntimeConfig& cfg,
    const std::vector<double>& scaling_factors,
    const RunOnlyNetworkOptions* run_only = nullptr);

void scaleCA1Weights(CA1NetworkContext& ctx, const std::vector<double>& scaling_factors);

}  // namespace hippomodel::CA1
