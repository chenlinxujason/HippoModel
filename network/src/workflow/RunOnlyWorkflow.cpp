#include "hippomodel/workflow/RunOnlyWorkflow.h"
#include "hippomodel/io/InputCoverage.h"
#include "hippomodel/io/ScalingFactors.h"


#if defined(HIPPOMODEL_REGION_DG)
#include "hippomodel/network/DGNetworkBuilder.h"
#include "hippomodel/region/DG/DGBaselineWeights.h"
#include "hippomodel/region/DG/DGLoadConnectivity.h"
#elif defined(HIPPOMODEL_REGION_CA3)
#include "hippomodel/network/CA3NetworkBuilder.h"
#include "hippomodel/region/CA3/CA3BaselineWeights.h"
#include "hippomodel/region/CA3/CA3LoadConnectivity.h"
#elif defined(HIPPOMODEL_REGION_CA1)
#include "hippomodel/network/CA1NetworkBuilder.h"
#include "hippomodel/region/CA1/CA1BaselineWeights.h"
#include "hippomodel/region/CA1/CA1LoadConnectivity.h"
#endif

#include <algorithm>
// #include <cerrno>  // Used by the retired SimulatorDirectory below.
// #include <cstdlib>  // Used by the retired SimulatorDirectory below.
#include <filesystem>
#include <vector>
#include <string>
#include <sstream>
#include <map>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
// #include <system_error>  // Used by the retired SimulatorDirectory below.

namespace hippomodel {
namespace {
namespace fs = std::filesystem;

// NOTE (2026-12-07): Keep CARLsim outputs in the launch directory, including on early exit.
/*
// CARLsim always creates a log and a simulation snapshot relative to the process
// directory. Keep both private to this single CLI run, including during teardown.
class SimulatorDirectory {
public:
    SimulatorDirectory() : original_(fs::current_path()) {
        std::string pattern = (fs::absolute(fs::temp_directory_path()) / "hippomodel-run-XXXXXX").string();
        if (!::mkdtemp(pattern.data()))
            throw std::system_error(errno, std::generic_category(), "Cannot create CARLsim working directory");
        directory_ = pattern;
        std::error_code error;
        fs::current_path(directory_, error);
        if (error) {
            fs::remove(directory_);
            throw fs::filesystem_error("Cannot enter CARLsim working directory", directory_, error);
        }
    }

    SimulatorDirectory(const SimulatorDirectory&) = delete;
    SimulatorDirectory& operator=(const SimulatorDirectory&) = delete;

    ~SimulatorDirectory() {
        std::error_code error;
        fs::current_path(original_, error);
        if (!error) fs::remove_all(directory_, error);
        if (error) std::cerr << "CARLsim working directory cleanup: " << error.message() << '\n';
    }

private:
    fs::path original_, directory_;
};
*/

// NEW (2026-12-09): weights of a fixed-weight run = baseline weight x scaling factor.
struct RunWeight {
    std::string name;
    float baseline;
    float scale;
    float weight;
};

// Reads the scaling factors written in <Region>OptimizedScalingFactors() (<Region>BaselineWeights.cpp).
// Numbers may be separated by commas, semicolons, spaces or new lines; { } braces, an f suffix and text
// after // or # are ignored.
// Accepts exactly one number per connection, or a whole nelder_mead_output row
// (iteration, total loss, then the factors), whose first two numbers are skipped.
std::vector<float> parseScalingFactors(const std::string& text, size_t count, const std::string& source) {
    std::vector<float> values;
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line)) {
        for (const char* marker : {"//", "#"}) {
            const auto comment = line.find(marker);
            if (comment != std::string::npos) line.erase(comment);
        }
        for (char& c : line) {
            if (c == ',' || c == ';' || c == '{' || c == '}') c = ' ';
        }
        std::istringstream tokens(line);
        std::string token;
        while (tokens >> token) {
            if (token.size() > 1 && (token.back() == 'f' || token.back() == 'F')) token.pop_back();  // 5.462f
            char* end = nullptr;
            const float value = std::strtof(token.c_str(), &end);
            if (end != token.c_str() + token.size() || !std::isfinite(value)) {
                throw std::runtime_error(source + ": '" + token + "' is not a number");
            }
            values.push_back(value);
        }
    }
    if (values.size() == count + 2) {
        std::cout << source << ": read " << values.size() << " numbers, a whole nelder_mead_output row. "
                  << "Skipping the first two (iteration " << values[0] << ", total loss " << values[1]
                  << ") and using the other " << count << " as scaling factors.\n";
        values.erase(values.begin(), values.begin() + 2);
    }
    if (values.size() != count) {
        throw std::runtime_error(source + ": found " + std::to_string(values.size()) + " scaling factors, expected " +
                                 std::to_string(count) + " (one per connection in the region's ConnectionSetup.cpp, or a "
                                 "whole nelder_mead_output row with " + std::to_string(count + 2) + " numbers)");
    }
    return values;
}

std::vector<RunWeight> makeRunWeights(const std::vector<Connection>& connections,
                                      const std::map<std::string, float>& baseline, const RuntimeConfig& config,
                                      const std::string& factorsText, const std::string& source) {
    requireBaselineWeights(source, connections, baseline);
    std::vector<float> factors(connections.size(), 1.0f);
    if (config.run_only.weights == "optimized") {
        std::vector<std::string> names;
        for (const auto& connection : connections) names.push_back(connection.name);
        factors = readScalingFactors(config.paths.weights_file, config.selected_region,
                                     config.network_scale_denominator, names);
        std::cout << "Scaling factors: " << config.paths.weights_file << '\n';
    } else if (config.run_only.weights == "compiled") {
        factors = parseScalingFactors(factorsText, connections.size(), source);
    }
    std::vector<RunWeight> weights;
    for (size_t i = 0; i < connections.size(); ++i) {
        const float base = baseline.at(connections[i].name);
        const float weight = base * factors[i];
        if (!std::isfinite(weight) || base < 0 || factors[i] < 0) {
            throw std::runtime_error("Invalid run weight for " + connections[i].name + " (" + source + ")");
        }
        weights.push_back({connections[i].name, base, factors[i], weight});
    }
    return weights;
}

bool sameFile(const fs::path& first, const fs::path& second) {
    return fs::weakly_canonical(first) == fs::weakly_canonical(second) ||
           (fs::exists(first) && fs::exists(second) && fs::equivalent(first, second));
}

}  // namespace

int runOnlyWorkflow(RuntimeConfig config) {
    RunOnlyNetworkOptions options;
    const int duration = config.run_only.run_time_s;
    config.paths.connectivity_h5 = fs::absolute(config.paths.connectivity_h5).string();
    for (auto& [name, input] : config.inputs.sources)
        if (!input.poisson_rate_hz) input.file = fs::absolute(input.file).string();

#if defined(HIPPOMODEL_REGION_DG)
    const auto& descriptors = DG::dgConnectivityGroups();
#elif defined(HIPPOMODEL_REGION_CA3)
    const auto& descriptors = CA3::ca3ConnectivityGroups();
#elif defined(HIPPOMODEL_REGION_CA1)
    const auto& descriptors = CA1::ca1ConnectivityGroups();
#endif

    const auto groups = groupNames(descriptors);
    // NEW (2026-12-09): every name in [run.spike_monitor.<Region>] (DEFAULT or NULL) must be a group in
    // <Region>LoadConnectivity.cpp. After the build, the recorded groups are checked against the
    // groups that <Region>ModelSetup.cpp actually created.
    for (const auto& group : config.run_only.configured_groups[config.selected_region]) {
        if (std::find(groups.begin(), groups.end(), group) == groups.end())
            throw std::runtime_error("[run.spike_monitor." + config.selected_region + "]: " + group +
                                     " is not a group of the " + config.selected_region + " network");
    }

    const std::string& mode = config.run_only.weights;
#if defined(HIPPOMODEL_REGION_DG)
    const auto weights = makeRunWeights(DG::listDGConnections(), DG::DGBaselineWeights(), config,
                                        DG::DGOptimizedScalingFactors(), "DGBaselineWeights.cpp");
    const auto build = DG::buildDGNetwork;
#elif defined(HIPPOMODEL_REGION_CA3)
    const auto weights = makeRunWeights(CA3::listCA3Connections(), CA3::CA3BaselineWeights(), config,
                                        CA3::CA3OptimizedScalingFactors(), "CA3BaselineWeights.cpp");
    const auto build = CA3::buildCA3Network;
#elif defined(HIPPOMODEL_REGION_CA1)
    const auto weights = makeRunWeights(CA1::listCA1Connections(), CA1::CA1BaselineWeights(), config,
                                        CA1::CA1OptimizedScalingFactors(), "CA1BaselineWeights.cpp");
    const auto build = CA1::buildCA1Network;
#endif

    const auto results = fs::absolute("results");
    for (const auto& group : config.run_only.recorded_groups[config.selected_region]) {
        const auto file = results / ("spk_" + group + ".dat");
        for (const auto& [name, input] : config.inputs.sources) {
            if (!input.poisson_rate_hz && sameFile(file, input.file))
                throw std::runtime_error("Spike output " + file.string() + " would overwrite input " + name);
        }
        if (mode == "optimized" && sameFile(file, config.paths.weights_file))
            throw std::runtime_error("Spike output would overwrite scaling factors: " + file.string());
        if (sameFile(file, config.paths.connectivity_h5))
            throw std::runtime_error("Spike output would overwrite connectivity: " + file.string());
        for (const auto& [other, path] : options.spike_files) {
            if (sameFile(file, path))
                throw std::runtime_error("Spike outputs for " + group + " and " + other + " share a file");
        }
        options.spike_files.emplace(group, file.string());
    }
    requireMatchingInputSizes(config, descriptors);
    for (const auto& [name, input] : config.inputs.sources) {
        if (input.poisson_rate_hz) continue;
        const int last = lastSpikeTimeMs(input.file);
        if (last < (duration - 1) * 1000)
            throw std::runtime_error("Input " + name + " (" + input.file + ") ends at " +
                std::to_string(last) + " ms, too short for run_time " + std::to_string(duration) + " s");
    }

    fs::create_directories(results);
    std::cout << "Spike files to write or overwrite (" << options.spike_files.size() << "):\n";
    for (const auto& [name, path] : options.spike_files) std::cout << "  " << path << '\n';
    const auto precision = std::cout.precision(std::numeric_limits<float>::max_digits10);
    std::cout << "Weights: " << mode << "\n";
    std::cout << "Position connection baseline scale weight\n";
    for (size_t i = 0; i < weights.size(); ++i) {
        const auto& w = weights[i];
        options.absolute_weights.emplace(w.name, w.weight);
        std::cout << (i + 1) << ' ' << w.name << ' ' << w.baseline << ' ' << w.scale << ' ' << w.weight << '\n';
    }
    std::cout.precision(precision);
    std::cout.flush();

    if (options.spike_files.empty()) {
        std::cerr << "Warning: no group in " << config.selected_region
                  << " is set to DEFAULT. This run will write no spike files.\n";
    }

    // NOTE (2026-12-07): Build in the launch directory so CARLsim retains its log and snapshot.
    // SimulatorDirectory working_directory;
    auto context = build(config, {}, &options);
    for (const auto& [group, path] : options.spike_files) {
        if (!context->group_ids.count(group))
            throw std::runtime_error("[run.spike_monitor." + config.selected_region + "]: " + group +
                                     " is in the .h5 group table but was not created in " +
                                     config.selected_region + "ModelSetup.cpp");
    }
    for (int elapsed = 0; elapsed < duration;) {
        const int chunk = std::min(10, duration - elapsed);
        context->sim->runNetwork(chunk, 0);
        elapsed += chunk;
        std::cout << "RUN_ONLY " << elapsed << "/" << duration << " s" << std::endl;
    }
    return 0;
}

}  // namespace hippomodel
