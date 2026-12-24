#include "hippomodel/network/DGNetworkBuilder.h"

#include "hippomodel/region/DG/DGLoadConnectivity.h"
#include "hippomodel/region/DG/DGModelSetup.h"
#include "hippomodel/region/DG/DGConnectionSetup.h"
#include "hippomodel/region/DG/DGBaselineWeights.h"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace hippomodel::DG {
namespace {


// NOTE (2026-12-09): The factors follow the connection order of DGConnectionSetup.cpp
// (formerly spec.optimized_connection_order, which had the same order).
std::map<std::string, double> scaleMapFromVector(const std::vector<Connection>& connections, const std::vector<double>& scaling_factors) {
    std::map<std::string, double> out;
    for (size_t i = 0; i < connections.size(); ++i) {
        const double scale = (i < scaling_factors.size()) ? scaling_factors[i] : 1.0;
        out[connections[i].name] = scale;
    }
    return out;
}

void updateConnectionWeights(DGNetworkContext& ctx, const std::map<std::string, double>& scale_by_name) {
    ctx.connection_weights.clear();
    const auto baselineWts = DGBaselineWeights();
    for (const auto& conn : ctx.connections) {
        const auto scale_it = scale_by_name.find(conn.name);
        const double scale = (scale_it == scale_by_name.end()) ? 1.0 : scale_it->second;
        const float baseline = baselineWts.at(conn.name);
        const float abs_weight = static_cast<float>(baseline * scale);
        ctx.connection_weights[conn.pre_group][conn.post_group] = abs_weight;
        ctx.current_abs_weights[conn.name] = abs_weight;
    }
}

void configureDGExternalInput(DGNetworkContext& ctx, const std::string& group_name) {
    const auto src_it = ctx.config.inputs.sources.find(group_name);
    if (src_it == ctx.config.inputs.sources.end()) {
        throw std::runtime_error("Missing DG input source for group: " + group_name);
    }

    const int group_id = ctx.group_ids.at(group_name);
    const auto& input = src_it->second;

    if (input.poisson_rate_hz) {
        const auto count = static_cast<int>(ctx.connectivity.loc_x.at(group_name).size());
        auto rates = std::make_unique<PoissonRate>(count);
        rates->setRates(*input.poisson_rate_hz);
        ctx.poisson_rates.emplace(group_name, std::move(rates));
        return;
    }

    auto generator = std::make_unique<SpikeGeneratorFromFile>(input.file);
    ctx.sim->setSpikeGenerator(group_id, generator.get());
    ctx.file_generators[group_name] = std::move(generator);
}

}  // namespace

std::vector<Connection> listDGConnections() {
    return listConnections(groupNames(dgConnectivityGroups()), connectDGNetwork, "DGConnectionSetup.cpp");
}

std::unique_ptr<DGNetworkContext> buildDGNetwork(
    const RuntimeConfig& cfg, const std::vector<double>& scaling_factors, const RunOnlyNetworkOptions* run_only) {
    auto ctx = std::make_unique<DGNetworkContext>();
    ctx->config = cfg;
    // NEW (2026-12-09): connections from DGConnectionSetup.cpp (dry run), then the .h5 data for them.
    ctx->connections = listDGConnections();
    requireBaselineWeights("DGBaselineWeights.cpp", ctx->connections, DGBaselineWeights());
    ctx->connectivity = loadDGConnectivity(cfg, ctx->connections);

    if (run_only) {
        run_only->applyWeights(*ctx, ctx->connections);
    } else {
        updateConnectionWeights(*ctx, scaleMapFromVector(ctx->connections, scaling_factors));
    }

    // NOTE (2026-12-06, simulation mode option): The fixed GPU_MODE argument prevented CPU runs.
    // ctx->sim = std::make_unique<CARLsim>("DG_NMopt_Corr+Osc", GPU_MODE, USER, cfg.simulation.num_gpus, cfg.simulation.seed);
    // NEW: Pass the configured backend to CARLsim. Existing configurations default to GPU_MODE.
    const SimMode simMode = (cfg.simulation.mode == "CPU") ? CPU_MODE : GPU_MODE;
    // NOTE (2026-12-07): USER keeps CARLsim warnings and errors visible in run-only mode.
    // ctx->sim = std::make_unique<CARLsim>("DG_NMopt_Corr+Osc", simMode, run_only ? SILENT : USER, cfg.simulation.num_gpus, cfg.simulation.seed);
    ctx->sim = std::make_unique<CARLsim>("DG_NMopt_Corr+Osc", simMode, USER, cfg.simulation.num_gpus, cfg.simulation.seed);

    createDGGroups(*ctx->sim, ctx->connectivity, ctx->group_ids);

    configureDGExternalInput(*ctx, "EC_LEC");
    configureDGExternalInput(*ctx, "EC_MEC");

    // Keep DG cell-model setup in the same explicit CARLsim style as the original code:
    // direct sim.setConductances(...) and sim.setNeuronParameters(...) calls.
    configureDGCellModels(*ctx->sim, ctx->group_ids);

    // NOTE (2026-12-06, repeated-synapse delay jitter fix)
    // The old generator chose its own seed, so jitter draws could vary between runs.
    // In the DG files checked, the global/local ID mismatch prevented all jitter draws.
    // ctx->connection_generator = std::make_unique<DGConnectionGenerator>(ctx->connectivity, ctx->connection_weights);
    // Use the configured simulation seed for repeatable delay draws.
    ctx->connection_generator = std::make_unique<DGConnectionGenerator>(
        ctx->connectivity, ctx->connection_weights,
        static_cast<std::uint32_t>(ctx->config.simulation.seed));
    ctx->sim->setUserConnectivity(ctx->connectivity.divergence);

    // Keep DG connection setup in the same explicit CARLsim style as the original loadConnectivityDG_opt_div.h:
    // named connectionIDs[...] = sim.connect(...).
    // NEW (2026-12-09): `sim` in DGConnectionSetup.cpp is a recorder that forwards to CARLsim.
    ConnectionRecorder recorder(*ctx->sim);
    connectDGNetwork(recorder, ctx->connection_generator.get(), ctx->group_ids, ctx->connection_ids);
    auto recorded = recorder.finish(ctx->connection_ids, "DGConnectionSetup.cpp");
    requireSameConnections(ctx->connections, recorded, "DGConnectionSetup.cpp");
    ctx->connections = std::move(recorded);  // now also knows which presynaptic groups are excitatory

    ctx->sim->setIntegrationMethod(RUNGE_KUTTA4, cfg.simulation.integration_step);
    ctx->sim->setupNetwork();
    for (const auto& [group, rates] : ctx->poisson_rates)
        ctx->sim->setSpikeRate(ctx->group_ids.at(group), rates.get());

    // NOTE (2026-12-07): Run-only monitors write directly without evaluator recording.
    if (run_only) {
        run_only->setSpikeMonitors(*ctx);
        return ctx;
    }

    const char* spikeOut = "NULL";
    ctx->mon_mec = ctx->sim->setSpikeMonitor(ctx->group_ids.at("EC_MEC"), spikeOut);
    ctx->mon_lec = ctx->sim->setSpikeMonitor(ctx->group_ids.at("EC_LEC"), spikeOut);
    ctx->mon_dg_gc = ctx->sim->setSpikeMonitor(ctx->group_ids.at("DG_GC"), spikeOut);
    ctx->mon_dg_mc = ctx->sim->setSpikeMonitor(ctx->group_ids.at("DG_MC"), spikeOut);
    ctx->mon_dg_aac = ctx->sim->setSpikeMonitor(ctx->group_ids.at("DG_AAC"), spikeOut);
    ctx->mon_dg_bc = ctx->sim->setSpikeMonitor(ctx->group_ids.at("DG_BC"), spikeOut);
    ctx->mon_dg_bccck = ctx->sim->setSpikeMonitor(ctx->group_ids.at("DG_BCCCK"), spikeOut);
    ctx->mon_dg_hicap = ctx->sim->setSpikeMonitor(ctx->group_ids.at("DG_HICAP"), spikeOut);
    ctx->mon_dg_hipp = ctx->sim->setSpikeMonitor(ctx->group_ids.at("DG_HIPP"), spikeOut);
    ctx->mon_dg_mopp = ctx->sim->setSpikeMonitor(ctx->group_ids.at("DG_MOPP"), spikeOut);
    ctx->mon_dg_tml = ctx->sim->setSpikeMonitor(ctx->group_ids.at("DG_TML"), spikeOut);

    return ctx;
}

void scaleDGWeights(DGNetworkContext& ctx, const std::vector<double>& scaling_factors) {
    const auto baselineWts = DGBaselineWeights();
    for (size_t i = 0; i < ctx.connections.size(); ++i) {
        const std::string& name = ctx.connections[i].name;
        const double scale = (i < scaling_factors.size()) ? scaling_factors[i] : 1.0;

        const double target_abs = baselineWts.at(name) * scale;
        const double current_abs = ctx.current_abs_weights[name];
        const double ratio = (current_abs == 0.0) ? 0.0 : target_abs / current_abs;
        ctx.sim->scaleWeights(ctx.connection_ids.at(name), ratio, true);
        ctx.current_abs_weights[name] = target_abs;
    }
}

}  // namespace hippomodel::DG
