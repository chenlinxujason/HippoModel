#include "hippomodel/network/CA1NetworkBuilder.h"

#include "hippomodel/region/CA1/CA1LoadConnectivity.h"
#include "hippomodel/region/CA1/CA1ModelSetup.h"
#include "hippomodel/region/CA1/CA1ConnectionSetup.h"
#include "hippomodel/region/CA1/CA1BaselineWeights.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace hippomodel::CA1 {
namespace {


// NOTE (2026-12-09): The factors follow the connection order of CA1ConnectionSetup.cpp
// (formerly spec.optimized_connection_order, which had the same order).
std::map<std::string, double> scaleMapFromVector(const std::vector<Connection>& connections, const std::vector<double>& scaling_factors) {
    std::map<std::string, double> out;
    for (size_t i = 0; i < connections.size(); ++i) {
        const double scale = (i < scaling_factors.size()) ? scaling_factors[i] : 1.0;
        out[connections[i].name] = scale;
    }
    return out;
}

void updateConnectionWeights(CA1NetworkContext& ctx, const std::map<std::string, double>& scale_by_name) {
    ctx.connection_weights.clear();
    const auto baselineWts = CA1BaselineWeights();
    for (const auto& conn : ctx.connections) {
        const auto scale_it = scale_by_name.find(conn.name);
        const double scale = (scale_it == scale_by_name.end()) ? 1.0 : scale_it->second;
        const float baseline = baselineWts.at(conn.name);
        const float abs_weight = static_cast<float>(baseline * scale);
        ctx.connection_weights[conn.pre_group][conn.post_group] = abs_weight;
        ctx.current_abs_weights[conn.name] = abs_weight;
    }
}

void configureCA1ExternalInput(CA1NetworkContext& ctx, const std::string& group_name) {
    const auto src_it = ctx.config.inputs.sources.find(group_name);
    if (src_it == ctx.config.inputs.sources.end()) {
        throw std::runtime_error("Missing CA1 input source for group: " + group_name);
    }

    const int group_id = ctx.group_ids.at(group_name);
    const auto& input = src_it->second;

    auto generator = std::make_unique<SpikeGeneratorFromFile>(input.file);
    ctx.sim->setSpikeGenerator(group_id, generator.get());
    ctx.file_generators[group_name] = std::move(generator);
}

}  // namespace

std::vector<Connection> listCA1Connections() {
    return listConnections(groupNames(ca1ConnectivityGroups()), connectCA1Network, "CA1ConnectionSetup.cpp");
}

std::unique_ptr<CA1NetworkContext> buildCA1Network(
    const RuntimeConfig& cfg, const std::vector<double>& scaling_factors, const RunOnlyNetworkOptions* run_only) {
    auto ctx = std::make_unique<CA1NetworkContext>();
    ctx->config = cfg;
    // NEW (2026-12-09): connections from CA1ConnectionSetup.cpp (dry run), then the .h5 data for them.
    ctx->connections = listCA1Connections();
    requireBaselineWeights("CA1BaselineWeights.cpp", ctx->connections, CA1BaselineWeights());
    ctx->connectivity = loadCA1Connectivity(cfg, ctx->connections);

    if (run_only) {
        run_only->applyWeights(*ctx, ctx->connections);
    } else {
        updateConnectionWeights(*ctx, scaleMapFromVector(ctx->connections, scaling_factors));
    }

    // NOTE (2026-12-06, simulation mode option): The fixed GPU_MODE argument prevented CPU runs.
    // ctx->sim = std::make_unique<CARLsim>("CA1_NMopt_benchmark", GPU_MODE, USER, cfg.simulation.num_gpus, cfg.simulation.seed);
    // NEW: Pass the configured backend to CARLsim. Existing configurations default to GPU_MODE.
    const SimMode simMode = (cfg.simulation.mode == "CPU") ? CPU_MODE : GPU_MODE;
    // NOTE (2026-12-07): USER keeps CARLsim warnings and errors visible in run-only mode.
    // ctx->sim = std::make_unique<CARLsim>("CA1_NMopt_benchmark", simMode, run_only ? SILENT : USER, cfg.simulation.num_gpus, cfg.simulation.seed);
    ctx->sim = std::make_unique<CARLsim>("CA1_NMopt_benchmark", simMode, USER, cfg.simulation.num_gpus, cfg.simulation.seed);

    createCA1Groups(*ctx->sim, ctx->connectivity, ctx->group_ids);

    configureCA1ExternalInput(*ctx, "EC_LEC3");
    configureCA1ExternalInput(*ctx, "EC_MEC3");
    configureCA1ExternalInput(*ctx, "CA3_PC");

    configureCA1CellModels(*ctx->sim, ctx->group_ids);

    // NOTE (2026-12-06, repeated-synapse delay jitter fix)
    // The generator previously chose its own seed, so jitter varied between runs.
    // ctx->connection_generator = std::make_unique<CA1ConnectionGenerator>(ctx->connectivity, ctx->connection_weights);
    // Use the configured simulation seed for repeatable delay draws.
    ctx->connection_generator = std::make_unique<CA1ConnectionGenerator>(
        ctx->connectivity, ctx->connection_weights,
        static_cast<std::uint32_t>(ctx->config.simulation.seed));
    ctx->sim->setUserConnectivity(ctx->connectivity.divergence);
    // NEW (2026-12-09): `sim` in CA1ConnectionSetup.cpp is a recorder that forwards to CARLsim.
    ConnectionRecorder recorder(*ctx->sim);
    connectCA1Network(recorder, ctx->connection_generator.get(), ctx->group_ids, ctx->connection_ids);
    auto recorded = recorder.finish(ctx->connection_ids, "CA1ConnectionSetup.cpp");
    requireSameConnections(ctx->connections, recorded, "CA1ConnectionSetup.cpp");
    ctx->connections = std::move(recorded);  // now also knows which presynaptic groups are excitatory

    ctx->sim->setIntegrationMethod(RUNGE_KUTTA4, cfg.simulation.integration_step);
    ctx->sim->setupNetwork();


    // NOTE (2026-12-07): Run-only monitors write directly without evaluator recording.
    if (run_only) {
        run_only->setSpikeMonitors(*ctx);
        return ctx;
    }

    const char* spikeOut = "NULL";
    ctx->mon_ca1_pc = ctx->sim->setSpikeMonitor(ctx->group_ids.at("CA1_PC"), spikeOut);
    ctx->mon_ca1_aac = ctx->sim->setSpikeMonitor(ctx->group_ids.at("CA1_AAC"), spikeOut);
    ctx->mon_ca1_bc = ctx->sim->setSpikeMonitor(ctx->group_ids.at("CA1_BC"), spikeOut);
    ctx->mon_ca1_bccck = ctx->sim->setSpikeMonitor(ctx->group_ids.at("CA1_BCCCK"), spikeOut);
    ctx->mon_ca1_bisc = ctx->sim->setSpikeMonitor(ctx->group_ids.at("CA1_BisC"), spikeOut);
    ctx->mon_ca1_ng = ctx->sim->setSpikeMonitor(ctx->group_ids.at("CA1_NG"), spikeOut);
    ctx->mon_ca1_olm = ctx->sim->setSpikeMonitor(ctx->group_ids.at("CA1_OLM"), spikeOut);
    ctx->mon_ca1_tl = ctx->sim->setSpikeMonitor(ctx->group_ids.at("CA1_TL"), spikeOut);

    return ctx;
}

void scaleCA1Weights(CA1NetworkContext& ctx, const std::vector<double>& scaling_factors) {
    const auto baselineWts = CA1BaselineWeights();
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

}  // namespace hippomodel::CA1
