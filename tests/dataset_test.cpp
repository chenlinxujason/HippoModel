#include "hippomodel/optimizer/EvaluationDataset.h"
#include "hippomodel/network/DGNetworkBuilder.h"  // NOTE (2026-12-09): replaces DGRegionSpec.h
#include "hippomodel/region/DG/DGOptimizationBounds.h"
#include "hippomodel/region/DG/DGBaselineWeights.h"
#include <cassert>
#include <iostream>
#include <limits>

int main(int argc, char** argv) {
    assert(argc == 3);
    auto cfg = hippomodel::runtimeConfigForRegion(hippomodel::loadRuntimeConfigFromFile(argv[1]), "DG");
    cfg.dataset.directory = argv[2];
    auto names = hippomodel::connectionNames(hippomodel::DG::listDGConnections());
    assert(names.size() == 67);
    const std::vector<double> initial(names.size(), 1.0);
    auto bounds = hippomodel::DG::makeDGOptimizationBounds(names, initial);
    hippomodel::EvaluationDataset writer(cfg, names, bounds.lower, bounds.upper,
                                         hippomodel::DG::DGBaselineWeights());
    hippomodel::EvaluationResult r;
    r.params = initial;
    r.total_loss = 12.345678901234567;
    r.corr_mean_abs = 0.4;
    for (const auto& group : writer.groups()) {
        r.mean_firing_rates[group] = 0.7;
        r.firing_rate_errors[group] = 2.0;
    }
    writer.append(r, {0.2, 0.3, 0.4, 1.2}, true, 5000, 15000, 15000);
    writer.setPhase("nm");
    r.params[3] = 1.2345678901234567;
    writer.append(r, {0.2, 0.3, 0.4, 1.2}, false, 20000, 30000, 30000);
    bool rejected = false;
    try { writer.validateParams({1.0}); } catch (const std::runtime_error&) { rejected = true; }
    assert(rejected);
    rejected = false;
    try {
        hippomodel::EvaluationDataset duplicate(cfg, names, bounds.lower, bounds.upper,
                                                hippomodel::DG::DGBaselineWeights());
    } catch (const std::runtime_error&) { rejected = true; }
    assert(rejected);
    const auto candidatePath = std::filesystem::path(argv[2]) / "candidate_test.csv";
    {
        std::ofstream csv(candidatePath);
        for (size_t i = 0; i < names.size(); ++i) csv << (i ? "," : "") << names[i];
        csv << '\n';
        for (size_t i = 0; i < names.size(); ++i) csv << (i ? "," : "") << 1.0;
        csv << '\n';
    }
    const auto candidates = writer.readCandidates(candidatePath.string());
    assert(candidates.size() == 1 && candidates[0] == initial);
    {
        std::ofstream csv(candidatePath, std::ios::app);
        for (size_t i = 0; i < names.size(); ++i) csv << (i ? "," : "") << -1.0;
        csv << '\n';
    }
    rejected = false;
    try { writer.readCandidates(candidatePath.string()); }
    catch (const std::runtime_error&) { rejected = true; }
    assert(rejected);
    writer.writeGroupSizes({{"DG_GC", {0.0f, 1.0f}}});
    std::cout << "67-parameter dataset serialization, invalid flag, and overwrite protection passed.\n";
}
