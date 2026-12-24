#pragma once

#include "hippomodel/config/RuntimeConfig.h"
#include "hippomodel/network/CA3NetworkContext.h"

#include "hippomodel/network/RunOnlyNetworkOptions.h"

#include <memory>
#include <vector>

namespace hippomodel::CA3 {

// NEW (2026-12-09): the connections of CA3ConnectionSetup.cpp, without building the network
// (dry run). Their order is the optimizer's parameter order.
std::vector<Connection> listCA3Connections();

std::unique_ptr<CA3NetworkContext> buildCA3Network(
    const RuntimeConfig& cfg,
    const std::vector<double>& scaling_factors,
    const RunOnlyNetworkOptions* run_only = nullptr);

void scaleCA3Weights(CA3NetworkContext& ctx, const std::vector<double>& scaling_factors);

}  // namespace hippomodel::CA3
