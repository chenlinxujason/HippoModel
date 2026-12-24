#include "hippomodel/workflow/OptimizeWorkflow.h"
// NOTE (2026-12-07): The runner owns the fixed-weight workflow.
// #include "hippomodel/workflow/RunOnlyWorkflow.h"
#include "hippomodel/io/InputCoverage.h"  // NEW (2026-12-06, input coverage check)

#include "hippomodel/config/RuntimeConfig.h"
#include "hippomodel/io/TrainingOutput.h"
#include "hippomodel/io/ScalingFactors.h"
#include "hippomodel/optimizer/OptimizationLogger.h"
// NOTE (2026-12-07, regional optimizer selection)
// All regions use Method 1 (All EI). NelderMead_AllEI.h is an identical copy.
// To select Method 2 (Best EI), include NelderMead_BestEI.h here. Include only
// one optimizer header because all three define the same functions.
#include "hippomodel/optimizer/NelderMead.h"
#include "hippomodel/optimizer/ProgressiveEI.h"
#include "hippomodel/optimizer/EIRegistration.h"  // NEW (2026-12-09): replaces spec.ei_registrations
#include "hippomodel/workflow/WorkflowArgs.h"

#if defined(HIPPOMODEL_REGION_DG)
#include "hippomodel/loss/DGEvaluator.h"
#include "hippomodel/region/DG/DGBaselineWeights.h"
#include "hippomodel/network/DGNetworkBuilder.h"
#include "hippomodel/region/DG/DGLoadConnectivity.h"
#include "hippomodel/region/DG/DGOptimizationBounds.h"
#include "hippomodel/region/DG/generateVerticesDG.h"
#elif defined(HIPPOMODEL_REGION_CA3)
#include "hippomodel/loss/CA3Evaluator.h"
#include "hippomodel/network/CA3NetworkBuilder.h"
#include "hippomodel/region/CA3/CA3LoadConnectivity.h"
#include "hippomodel/region/CA3/CA3OptimizationBounds.h"
#include "hippomodel/region/CA3/generateVerticesCA3.h"
#elif defined(HIPPOMODEL_REGION_CA1)
#include "hippomodel/loss/CA1Evaluator.h"
#include "hippomodel/network/CA1NetworkBuilder.h"
#include "hippomodel/region/CA1/CA1LoadConnectivity.h"
#include "hippomodel/region/CA1/CA1OptimizationBounds.h"
#include "hippomodel/region/CA1/generateVerticesCA1.h"
#else
#error "One region compile definition is required."
#endif

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace hippomodel {
namespace {

void logNetworkScale(const RuntimeConfig& config) {
    std::cout << "[Network scale] " << config.selected_region << " 1/"
              << config.network_scale_denominator << " ("
              << (config.paths.network_scale == "auto" ? "auto" : "manual")
              << "), connectivity: " << config.paths.connectivity_h5 << std::endl;
}

void saveVerticesToCSV(
    const std::vector<std::vector<double>>& vertices,
    const std::string& filename)
{
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Unable to open file " << filename << " for writing." << std::endl;
        return;
    }

    for (const auto& vertex : vertices) {
        for (size_t i = 0; i < vertex.size(); ++i) {
            file << vertex[i];
            if (i + 1 != vertex.size()) file << ",";
        }
        file << "\n";
    }
}

// NOTE (2026-12-09): The registrations are derived from the connection list (EIRegistration.h)
// in the same order as the former spec.ei_registrations.
void registerNeuronTypes(const std::vector<EIRegistration>& registrations, const RuntimeConfig& config) {
    for (const auto& registration : registrations) {
        const auto boundsIt = config.firing_rate_bounds.find(registration.neuron_type);
        if (boundsIt == config.firing_rate_bounds.end()) {
            throw std::runtime_error(registration.neuron_type + " receives connections, so [loss." + config.selected_region +
                                     "] needs its firing-rate band (lower/upper" + config.selected_region + "<Type>)");
        }
        const auto bounds = boundsIt->second;
        ::opt::ProgressiveEI::RegisterNeuronType(
            registration.neuron_type,
            bounds.first,
            bounds.second,
            registration.exc_indices,
            registration.inh_indices);
    }
}

// NEW (2026-12-09): Every firing-rate target in [loss.<Region>] must name a group of the network.
void requireFiringRateGroups(const RuntimeConfig& config, const std::vector<std::string>& groups) {
    for (const auto& target : config.firing_rate_targets) {
        if (std::find(groups.begin(), groups.end(), target.first) == groups.end()) {
            throw std::runtime_error("[loss." + config.selected_region + "] has firing-rate values for " + target.first +
                                     ", which is not a group of the " + config.selected_region + " network");
        }
    }
}

// NEW (2026-12-09): Every postsynaptic group needs a firing-rate band. Checked from the dry-run
// connection list, before the network is built.
void requireFiringRateBands(const RuntimeConfig& config, const std::vector<Connection>& connections) {
    for (const auto& c : connections) {
        if (!config.firing_rate_bounds.count(c.post_group)) {
            throw std::runtime_error(c.post_group + " receives connections (" + c.name + "), so [loss." +
                                     config.selected_region + "] needs its firing-rate values (targetMean/lower/upper" +
                                     config.selected_region + "<Type>)");
        }
    }
}

// NEW (2026-12-09): After the first evaluation, every registered neuron type must have a measured
// firing rate. A type whose rate the evaluator never records would be silently ignored by
// ProgressiveEI and by the loss. This check reads only; it does not change any result.
void requirePublishedFiringRates(const std::vector<EIRegistration>& registrations, const std::string& regionName) {
    const auto& rates = ::opt::ProgressiveEI::GetFiringRates();
    for (const auto& r : registrations) {
        if (!rates.count(r.neuron_type)) {
            throw std::runtime_error(r.neuron_type + " receives connections, but src/loss/" + regionName +
                                     "Evaluator.cpp does not measure its firing rate. Add its spike monitor and firing "
                                     "rate there (see README, \"Adding a neuron type or a connection\").");
        }
    }
}

void writeBestScalingFactors(const RuntimeConfig& config, const std::string& regionName,
                             const std::vector<std::string>& names, const std::vector<double>& factors) {
    const auto path = std::filesystem::path(config.paths.output_dir) /
        (regionName + "_best_scaling_factors(scale" + std::to_string(config.network_scale_denominator) + ").txt");
    std::ofstream out(path);
    if (!out) throw std::runtime_error("Cannot write scaling factors to " + path.string());
    out << scalingFactorsHeader(regionName, config.network_scale_denominator) << '\n'
        << "// Set [run] weights = \"optimized\" and [paths." << regionName
        << "] weights_file to this file in the run TOML.\n"
        << scalingFactorsOrder(names) << '\n' << std::setprecision(std::numeric_limits<float>::max_digits10);
    for (size_t i = 0; i < factors.size(); ++i) out << (i ? ", " : "") << static_cast<float>(factors[i]);
    out << '\n';
    out.close();
    if (!out) throw std::runtime_error("Incomplete scaling factor file: " + path.string());
    std::cout << "Best scaling factors written to " << path.string() << std::endl;
}

template <typename BoundsT, typename EvaluatorT>
int runOptimization(
    const std::string& regionName,
    RuntimeConfig& config,
    const std::vector<std::string>& names,
    const std::vector<EIRegistration>& registrations,
    const std::vector<double>& x0,
    const BoundsT& bounds,
    EvaluatorT& experiment,
    OptimizationLogger& logger)
{
    if (bounds.lower.size() != names.size() ||
        bounds.upper.size() != names.size()) {
        throw std::runtime_error(regionName + " bounds size does not match connection order size.");
    }

    setGlobalOptimizationLogger(&logger);
    registerNeuronTypes(registrations, config);
    ::opt::ProgressiveEI::SelectReferenceVertex(x0);

    std::cout << "Running baseline objective at x0 (with FR log as NM iter 1)..." << std::endl;
#if defined(HIPPOMODEL_REGION_DG)
    experiment.setDatasetPhase("baseline");
#endif
    const double baselineErr = experiment.objective(x0, false);
    requirePublishedFiringRates(registrations, regionName);  // NEW (2026-12-09)
    // NOTE (2026-12-07, initial simplex band status)
    // Capture the baseline and each generated vertex before the next evaluation overwrites the rates.
    // Method 1 can then skip an in-band initial vertex on its first visit.
    std::vector<bool> initInBand{ ::opt::ProgressiveEI::LastRatesWithinBands() };   // band of each initial evaluation
    logNMInitialVertexFromCpp(1, x0, baselineErr);
    std::cout << "Baseline complete. Error = " << baselineErr << std::endl;

    std::cout << "Generating initial simplex (EI-shift, progressive)..." << std::endl;

    auto initEvaluator = [&experiment](const std::vector<double>& params, bool) -> double {
        return experiment.objective(params, false);
    };

    const int numVertices = static_cast<int>(names.size()) + 1;
    std::vector<std::vector<double>> progressiveSimplex;
    progressiveSimplex.reserve(numVertices);
    progressiveSimplex.push_back(x0);

    std::vector<double> initObjValues;
    initObjValues.reserve(numVertices);
    initObjValues.push_back(baselineErr);

#if defined(HIPPOMODEL_REGION_DG)
    experiment.setDatasetPhase("simplex");
#endif
    for (int vertex = 1; vertex < numVertices; ++vertex) {
        std::vector<std::vector<double>> stepVertices;
        std::vector<double> stepValues;

        generateVertices_GDshift(
            initEvaluator,
            progressiveSimplex,
            static_cast<int>(progressiveSimplex.size()) + 1,
            config.simulation.seed + vertex,
            bounds.lower,
            bounds.upper,
            stepVertices,
            stepValues,
            names);

        progressiveSimplex.push_back(stepVertices.back());
        initObjValues.push_back(stepValues.back());
        initInBand.push_back(::opt::ProgressiveEI::LastRatesWithinBands());   // the last evaluation was this vertex
        logNMInitialVertexFromCpp(1, progressiveSimplex.back(), initObjValues.back());
    }

    saveVerticesToCSV(
        progressiveSimplex,
        (std::filesystem::path(config.paths.output_dir) /
         ("initialSimplex" + regionName + "_Gradient_Shift(scale" +
          std::to_string(config.network_scale_denominator) + ").csv")).string());
    std::cout << "Initial simplex generated successfully (Gradient-Shift)." << std::endl;

    std::cout << "Starting SINGLE-thread Nelder-Mead optimization..." << std::endl;
    auto objective = [&experiment](const std::vector<double>& params, bool output) {
        return experiment.objective(params, output);
    };

#if defined(HIPPOMODEL_REGION_DG)
    experiment.setDatasetPhase("nm");
#endif
    NMRebuildOptions rebuild;
    rebuild.enabled = config.optimizer.rebuild_simplex_trigger;
    rebuild.improvement_below_percent = config.optimizer.rebuild_improvement_below_percent;
    rebuild.k_iterations = config.optimizer.rebuild_K_iterations;
    rebuild.jitter_sigma = config.optimizer.rebuild_jitter_sigma;
    rebuild.seed = static_cast<std::uint64_t>(config.simulation.seed);
    if (rebuild.enabled)
        std::cout << "Rebuild-simplex trigger ON: less than " << rebuild.improvement_below_percent << "% improvement over "
                  << rebuild.k_iterations << " NM iterations; jitter sigma " << rebuild.jitter_sigma
                  << "." << std::endl;
    else
        std::cout << "Rebuild-simplex trigger OFF." << std::endl;
    auto optimizedParams = nelderMead(
        objective,
        progressiveSimplex,
        bounds.lower,
        bounds.upper,
        config.optimizer.tolerance,
        config.optimizer.max_iterations,
#if defined(HIPPOMODEL_NELDER_MEAD_ALLEI)
        &initObjValues,
        &initInBand,
        &rebuild);
#else
        &initObjValues,
        &rebuild);
#endif

    writeBestScalingFactors(config, regionName, names, optimizedParams);

#if defined(HIPPOMODEL_REGION_DG)
    experiment.setDatasetPhase("final");
#endif
    objective(optimizedParams, false);
    return 0;
}

}  // namespace

int optimizeWorkflow(int argc, char** argv) {
    try {
        const std::string configPath = parseConfigPath(argc, argv, "config/hippomodel_optimization.toml");
        RuntimeConfig config = loadRuntimeConfigFromFile(configPath);

#if defined(HIPPOMODEL_REGION_DG)
        const std::string regionName = "DG";
        config = runtimeConfigForRegion(std::move(config), regionName);
        logNetworkScale(config);
        // NOTE (2026-12-07): This executable always uses the optimization workflow.
        // if (config.run_only.enabled) return runOnlyWorkflow(config);
        requireNewTrainingOutputDirectory(config);
        // NEW (2026-12-06, input coverage check)
        // Check the region's inputs against its configured settling and recording times before creating output or building the network.
        requireMatchingInputSizes(config, DG::dgConnectivityGroups());
        requireInputCoverage(config);
        std::filesystem::create_directories(config.paths.output_dir);
        OptimizationLogger logger(config.paths.output_dir, regionName, config.network_scale_denominator);

        // NEW (2026-12-09): one scaling factor per connection in DGConnectionSetup.cpp, in line order.
        requireFiringRateGroups(config, groupNames(DG::dgConnectivityGroups()));
        const auto connectionList = DG::listDGConnections();
        requireFiringRateBands(config, connectionList);
        const auto names = connectionNames(connectionList);
        const std::vector<double> x0(names.size(), 1.0);
        const auto bounds = DG::makeDGOptimizationBounds(names, x0);
        std::unique_ptr<EvaluationDataset> dataset;
        if (!config.dataset.directory.empty()) {
            dataset = std::make_unique<EvaluationDataset>(
                config, names, bounds.lower, bounds.upper,
                DG::DGBaselineWeights());
        }
        // Parse/validate all candidates before building the expensive network.
        std::vector<std::vector<double>> candidates;
        if (!config.dataset.weights_file.empty()) {
            candidates = dataset->readCandidates(config.dataset.weights_file);
        }
        logger.reset();
        auto context = DG::buildDGNetwork(config, x0);
        const auto registrations = deriveEIRegistrations(context->connections);
        printEIRegistrations(registrations, context->connections);
        if (dataset) dataset->writeGroupSizes(context->connectivity.loc_y);
        DG::DGEvaluator experiment(std::move(context), &logger);
        experiment.setDataset(dataset.get());
        if (!candidates.empty()) {
            experiment.setDatasetPhase("candidate");
            for (const auto& candidate : candidates) experiment.objective(candidate, true);
            return 0;
        }
        return runOptimization(regionName, config, names, registrations, x0, bounds, experiment, logger);
#elif defined(HIPPOMODEL_REGION_CA3)
        const std::string regionName = "CA3";
        config = runtimeConfigForRegion(std::move(config), regionName);
        logNetworkScale(config);
        // NOTE (2026-12-07): This executable always uses the optimization workflow.
        // if (config.run_only.enabled) return runOnlyWorkflow(config);
        // NEW (2026-12-06, input coverage check): validate this region's inputs before creating output or building the network.
        requireMatchingInputSizes(config, CA3::ca3ConnectivityGroups());
        requireInputCoverage(config);
        std::filesystem::create_directories(config.paths.output_dir);
        OptimizationLogger logger(config.paths.output_dir, regionName, config.network_scale_denominator);
        logger.reset();

        // NEW (2026-12-09): one scaling factor per connection in CA3ConnectionSetup.cpp, in line order.
        requireFiringRateGroups(config, groupNames(CA3::ca3ConnectivityGroups()));
        const auto connectionList = CA3::listCA3Connections();
        requireFiringRateBands(config, connectionList);
        const auto names = connectionNames(connectionList);
        const std::vector<double> x0(names.size(), 1.0);
        const auto bounds = CA3::makeCA3OptimizationBounds(names, x0);
        auto context = CA3::buildCA3Network(config, x0);
        const auto registrations = deriveEIRegistrations(context->connections);
        printEIRegistrations(registrations, context->connections);
        CA3::CA3Evaluator experiment(std::move(context), &logger);
        return runOptimization(regionName, config, names, registrations, x0, bounds, experiment, logger);
#elif defined(HIPPOMODEL_REGION_CA1)
        const std::string regionName = "CA1";
        config = runtimeConfigForRegion(std::move(config), regionName);
        logNetworkScale(config);
        // NOTE (2026-12-07): This executable always uses the optimization workflow.
        // if (config.run_only.enabled) return runOnlyWorkflow(config);
        // NEW (2026-12-06, input coverage check): validate this region's inputs before creating output or building the network.
        requireMatchingInputSizes(config, CA1::ca1ConnectivityGroups());
        requireInputCoverage(config);
        std::filesystem::create_directories(config.paths.output_dir);
        OptimizationLogger logger(config.paths.output_dir, regionName, config.network_scale_denominator);
        logger.reset();

        // NEW (2026-12-09): one scaling factor per connection in CA1ConnectionSetup.cpp, in line order.
        requireFiringRateGroups(config, groupNames(CA1::ca1ConnectivityGroups()));
        const auto connectionList = CA1::listCA1Connections();
        requireFiringRateBands(config, connectionList);
        const auto names = connectionNames(connectionList);
        const std::vector<double> x0(names.size(), 1.0);
        const auto bounds = CA1::makeCA1OptimizationBounds(names, x0);
        auto context = CA1::buildCA1Network(config, x0);
        const auto registrations = deriveEIRegistrations(context->connections);
        printEIRegistrations(registrations, context->connections);
        CA1::CA1Evaluator experiment(std::move(context), &logger);
        return runOptimization(regionName, config, names, registrations, x0, bounds, experiment, logger);
#endif
    } catch (const std::exception& error) {
        std::cerr << "Exception occurred: " << error.what() << std::endl;
        return 1;
    }
}

}  // namespace hippomodel
