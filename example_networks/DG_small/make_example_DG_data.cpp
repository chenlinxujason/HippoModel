// Generates the input data of the small DG example network.
//
// The example network uses the SAME code as the full model (hippomodel_core and the
// hippomodel_optimize_DG executable). Only the data are small and synthetic:
//   - <out>/example_DG_scale5000.h5   connectivity in the same HDF5 layout as the full model
//                                     (IDranges/..., Locs/HC, Div/<pre>/<post>/<global pre id>)
//   - <out>/spk_EC_LEC.dat            EC_LEC input spikes (CARLsim spike-file format)
//   - <out>/spk_EC_MEC.dat            EC_MEC input spikes
//   - <out>/candidates_x0.csv         one candidate: every pathway scaling factor = 1.0
//
// Usage: hippomodel_make_example_DG_data [output_dir=data] [seed=42]

#include "make_example_DG_data.h"

#include "hippomodel/network/DGNetworkBuilder.h"
#include "hippomodel/region/DG/DGLoadConnectivity.h"

#include <highfive/H5File.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace hippomodel::examples {
namespace {

constexpr double kPi = 3.14159265358979323846;

// -----------------------------------------------------------------------------
// Network size: about 1/5000 of the full DG (full DG: 1.2 million GCs, 25000 MCs,
// 10000 cells of each interneuron type). EC is reduced to a few hundred cells.
// DG_MC has 10 cells (1/2500) instead of 5: with 5 cells each mossy cell would need about
// 56000 output synapses onto GCs alone, too close to CARLsim's per-neuron limit (65535).
// -----------------------------------------------------------------------------
const std::map<std::string, int>& populationSizes() {
    static const std::map<std::string, int> sizes = {
        {"EC_LEC", 460}, {"EC_MEC", 660},
        {"DG_GC", 240}, {"DG_MC", 10},
        {"DG_AAC", 2}, {"DG_BC", 2}, {"DG_BCCCK", 2}, {"DG_HICAP", 2},
        {"DG_HIPP", 2}, {"DG_MOPP", 2}, {"DG_TML", 2},
    };
    return sizes;
}

// -----------------------------------------------------------------------------
// Mean number of synapses each postsynaptic neuron receives per pathway (repeated
// pre->post pairs counted), measured in the 1/1000 DG connectivity file
// (CA1_ECscale2_data_divergence_scale1000.h5). Keeping the in-degree keeps the
// synaptic drive per neuron close to the full model with the same baseline weights.
// -----------------------------------------------------------------------------
const std::map<std::string, double>& meanInDegree() {
    static const std::map<std::string, double> indeg = {
        {"LEC_DGGC", 2064}, {"LEC_DGAAC", 6022}, {"LEC_DGBC", 4959}, {"LEC_DGBCCCK", 1813},
        {"LEC_DGHICAP", 211}, {"LEC_DGMOPP", 416}, {"LEC_DGTML", 512},
        {"MEC_DGGC", 1701}, {"MEC_DGAAC", 2303}, {"MEC_DGBC", 2303}, {"MEC_DGBCCCK", 842},
        {"MEC_DGHICAP", 362}, {"MEC_DGMOPP", 935}, {"MEC_DGTML", 535},
        {"DGGC_DGMC", 3148}, {"DGGC_DGAAC", 6437}, {"DGGC_DGBC", 8277}, {"DGGC_DGHICAP", 1946},
        {"DGGC_DGHIPP", 1429},
        {"DGMC_DGGC", 1171}, {"DGMC_DGMC", 79.28}, {"DGMC_DGAAC", 1698}, {"DGMC_DGBC", 1241},
        {"DGMC_DGHICAP", 181.6}, {"DGMC_DGHIPP", 58.6},
        {"DGAAC_DGGC", 18.25}, {"DGAAC_DGMC", 220.9}, {"DGAAC_DGBCCCK", 259.5},
        {"DGBC_DGGC", 15.52}, {"DGBC_DGAAC", 7.7}, {"DGBC_DGBC", 132.7}, {"DGBC_DGBCCCK", 4.8},
        {"DGBC_DGHICAP", 58.9},
        {"DGBCCCK_DGGC", 10.53}, {"DGBCCCK_DGAAC", 3.3}, {"DGBCCCK_DGBC", 1.5},
        {"DGBCCCK_DGBCCCK", 438.9}, {"DGBCCCK_DGHICAP", 45.4},
        {"DGHICAP_DGGC", 174.4}, {"DGHICAP_DGAAC", 80.8}, {"DGHICAP_DGBC", 109.9},
        {"DGHICAP_DGBCCCK", 382.9}, {"DGHICAP_DGHICAP", 250.6}, {"DGHICAP_DGTML", 22.7},
        {"DGHIPP_DGGC", 144.5}, {"DGHIPP_DGAAC", 182.8}, {"DGHIPP_DGBC", 138.3},
        {"DGHIPP_DGBCCCK", 743.3}, {"DGHIPP_DGHICAP", 26.4}, {"DGHIPP_DGMOPP", 27.2},
        {"DGHIPP_DGTML", 31.5},
        {"DGMOPP_DGGC", 181.7}, {"DGMOPP_DGAAC", 155}, {"DGMOPP_DGBC", 87.1},
        {"DGMOPP_DGBCCCK", 431.2}, {"DGMOPP_DGHICAP", 19.7}, {"DGMOPP_DGMOPP", 535.4},
        {"DGMOPP_DGTML", 7.9},
        {"DGTML_DGGC", 279.4}, {"DGTML_DGMC", 624.8}, {"DGTML_DGAAC", 257.5}, {"DGTML_DGBC", 522},
        {"DGTML_DGBCCCK", 1156}, {"DGTML_DGHICAP", 663.5}, {"DGTML_DGHIPP", 404.7},
        {"DGTML_DGMOPP", 77.3}, {"DGTML_DGTML", 1086},
    };
    return indeg;
}

// Spatial layout (mm), same ranges as the full model: EC cells on the septotemporal
// axis (x = 0), DG cells with x < 0 infrapyramidal and x >= 0 suprapyramidal blade.
constexpr double kDvLengthMm = 10.0;
constexpr double kDgXMinMm = -1.4;
constexpr double kDgXMaxMm = 1.8;
// Presynaptic partners are drawn with probability ~ exp(-dy^2 / (2 sigma^2)) along the
// septotemporal (y) axis, so connectivity is topographic.
constexpr double kSigmaDvMm = 1.5;

// CARLsim stores per-neuron synapse counts in 16 bits.
constexpr long long kMaxSynapsesPerNeuron = 65535;

// EC input: Poisson spike trains, mean 2 Hz, modulated at 8 Hz (theta) with depth 0.5.
constexpr double kInputMeanHz = 2.0;
constexpr double kInputThetaHz = 8.0;
constexpr double kInputThetaDepth = 0.5;
// NOTE (2026-12-06, measurement time)
// The former 25 s inputs ended before recording could finish. The 60 s files cover
// the example’s 25 s settle and 10 s recording. Both inputs rewind after each evaluation.
// constexpr int kInputDurationMs = 25000;
constexpr int kInputDurationMs = 60000;

struct Population {
    int first_global_id = 0;
    std::vector<double> x_mm;
    std::vector<double> y_mm;
};

void writeSpikeFile(const std::string& path, int num_neurons, std::mt19937& rng) {
    std::FILE* file = std::fopen(path.c_str(), "wb");
    if (file == nullptr) throw std::runtime_error("Cannot open " + path + " for writing");
    bool ok = true;
    const auto put = [&](const void* data, size_t size, size_t count) {
        ok = ok && std::fwrite(data, size, count, file) == count;
    };
    // CARLsim spike-file header: signature, version, grid (x, y, z).
    const int signature = 206661989;
    const float version = 0.2f;
    const int grid[3] = {num_neurons, 1, 1};
    put(&signature, sizeof(int), 1);
    put(&version, sizeof(float), 1);
    put(grid, sizeof(int), 3);

    std::uniform_real_distribution<double> uniform(0.0, 1.0);
    for (int t_ms = 0; t_ms < kInputDurationMs; ++t_ms) {
        const double rate_hz = kInputMeanHz *
            (1.0 + kInputThetaDepth * std::sin(2.0 * kPi * kInputThetaHz * t_ms / 1000.0));
        const double p_spike = rate_hz / 1000.0;
        for (int nid = 0; nid < num_neurons; ++nid) {
            if (uniform(rng) < p_spike) {
                put(&t_ms, sizeof(int), 1);
                put(&nid, sizeof(int), 1);
            }
        }
    }
    ok = (std::fclose(file) == 0) && ok;
    if (!ok) throw std::runtime_error("Writing " + path + " failed");
}

}  // namespace

int makeExampleDGData(const std::string& output_dir, std::uint32_t seed) {
    std::filesystem::create_directories(output_dir);
    std::mt19937 rng(seed);

    // NOTE (2026-12-09): groups from DGLoadConnectivity.cpp, connections from DGConnectionSetup.cpp.
    const auto& groupTable = DG::dgConnectivityGroups();
    const auto connections = DG::listDGConnections();

    // ------------------------------------------------------------------
    // 1. Global ID ranges and cell locations (in the order of the DGLoadConnectivity.cpp table)
    // ------------------------------------------------------------------
    std::map<std::string, Population> populations;
    std::vector<std::vector<double>> locs_hc;
    for (const auto& group : groupTable) {
        const int n = populationSizes().at(group.name);
        const bool is_ec = group.name.rfind("EC_", 0) == 0;
        std::uniform_real_distribution<double> dv(0.0, kDvLengthMm);
        std::uniform_real_distribution<double> blade(kDgXMinMm, kDgXMaxMm);

        Population& pop = populations[group.name];
        pop.first_global_id = static_cast<int>(locs_hc.size());
        for (int i = 0; i < n; ++i) {
            const double x = is_ec ? 0.0 : blade(rng);
            const double y = dv(rng);
            pop.x_mm.push_back(x);
            pop.y_mm.push_back(y);
            locs_hc.push_back({x, y});
        }
    }

    const std::string h5_path = output_dir + "/example_DG_scale5000.h5";
    HighFive::File file(h5_path, HighFive::File::Overwrite);
    for (const auto& group : groupTable) {
        const Population& pop = populations.at(group.name);
        const std::vector<std::int64_t> range = {
            pop.first_global_id, pop.first_global_id + static_cast<std::int64_t>(pop.y_mm.size()) - 1};
        file.createDataSet(group.id_range_path, range);
    }
    file.createDataSet("Locs/HC", locs_hc);

    // ------------------------------------------------------------------
    // 2. Divergence lists: Div/<pre>/<post>/<global pre id> = global post ids
    // ------------------------------------------------------------------
    std::map<std::string, std::string> h5_name;
    for (const auto& group : groupTable) h5_name[group.name] = group.div_name;

    long long total_synapses = 0;
    std::map<int, long long> outgoing;  // global id -> number of output synapses
    std::map<int, long long> incoming;  // global id -> number of input synapses
    // Draw the pathways grouped by presynaptic group, in table order (the order of the former
    // makeDGConnectionEndpoints()), so the same seed gives the same data as before.
    std::map<std::string, size_t> tableIndex;
    for (size_t i = 0; i < groupTable.size(); ++i) tableIndex[groupTable[i].name] = i;
    auto byPresynapticGroup = connections;
    std::stable_sort(byPresynapticGroup.begin(), byPresynapticGroup.end(), [&](const auto& a, const auto& b) {
        return std::make_pair(tableIndex.at(a.pre_group), tableIndex.at(a.post_group)) <
               std::make_pair(tableIndex.at(b.pre_group), tableIndex.at(b.post_group));
    });
    for (const auto& conn : byPresynapticGroup) {
        const Population& pre = populations.at(conn.pre_group);
        const Population& post = populations.at(conn.post_group);
        std::poisson_distribution<int> num_inputs(meanInDegree().at(conn.name));

        std::vector<std::vector<std::uint32_t>> fanout(pre.y_mm.size());
        for (size_t j = 0; j < post.y_mm.size(); ++j) {
            std::vector<double> p(pre.y_mm.size());
            for (size_t i = 0; i < pre.y_mm.size(); ++i) {
                const double dy = pre.y_mm[i] - post.y_mm[j];
                p[i] = std::exp(-dy * dy / (2.0 * kSigmaDvMm * kSigmaDvMm)) + 1e-12;
            }
            std::discrete_distribution<size_t> pick(p.begin(), p.end());
            const int k = num_inputs(rng);
            for (int s = 0; s < k; ++s) {
                const size_t i = pick(rng);
                fanout[i].push_back(static_cast<std::uint32_t>(post.first_global_id + j));
                ++outgoing[pre.first_global_id + static_cast<int>(i)];
            }
            incoming[post.first_global_id + static_cast<int>(j)] += k;
            total_synapses += k;
        }

        HighFive::Group div = file.createGroup("Div/" + h5_name.at(conn.pre_group) + "/" + h5_name.at(conn.post_group));
        // One dataset per presynaptic neuron, empty when it has no synapse in this pathway
        // (the loader treats a missing dataset the same way, but reports an HDF5 error for it).
        for (size_t i = 0; i < fanout.size(); ++i) {
            std::sort(fanout[i].begin(), fanout[i].end());
            div.createDataSet(std::to_string(pre.first_global_id + static_cast<int>(i)), fanout[i]);
        }
    }

    for (const auto* counts : {&outgoing, &incoming}) {
        for (const auto& entry : *counts) {
            if (entry.second > kMaxSynapsesPerNeuron)
                throw std::runtime_error("Neuron " + std::to_string(entry.first) + " has " +
                                         std::to_string(entry.second) + " synapses (CARLsim limit 65535); "
                                         "increase the population sizes.");
        }
    }

    // ------------------------------------------------------------------
    // 3. EC input spike files
    // ------------------------------------------------------------------
    writeSpikeFile(output_dir + "/spk_EC_LEC.dat", populationSizes().at("EC_LEC"), rng);
    writeSpikeFile(output_dir + "/spk_EC_MEC.dat", populationSizes().at("EC_MEC"), rng);

    // ------------------------------------------------------------------
    // 4. One candidate for "simulate once": all pathway scaling factors = 1.0
    // ------------------------------------------------------------------
    const std::string candidates_path = output_dir + "/candidates_x0.csv";
    std::ofstream candidates(candidates_path);
    if (!candidates) throw std::runtime_error("Cannot open " + candidates_path + " for writing");
    for (size_t i = 0; i < connections.size(); ++i)
        candidates << (i ? "," : "") << connections[i].name;
    candidates << "\n";
    for (size_t i = 0; i < connections.size(); ++i)
        candidates << (i ? "," : "") << "1.0";
    candidates << "\n";
    candidates.close();
    if (!candidates) throw std::runtime_error("Writing " + candidates_path + " failed");

    std::cout << "[Example data] " << locs_hc.size() << " cells, " << total_synapses
              << " synapses -> " << h5_path << std::endl;
    return 0;
}

}  // namespace hippomodel::examples

#ifndef HIPPOMODEL_EXAMPLE_DATA_NO_MAIN
int main(int argc, char** argv) {
    try {
        const std::string output_dir = (argc > 1) ? argv[1] : "data";
        const std::uint32_t seed = (argc > 2) ? static_cast<std::uint32_t>(std::stoul(argv[2])) : 42u;
        return hippomodel::examples::makeExampleDGData(output_dir, seed);
    } catch (const std::exception& error) {
        std::cerr << "Exception occurred: " << error.what() << std::endl;
        return 1;
    }
}
#endif
