#pragma once

#include "hippomodel/io/ConnectivityData.h"

#include <carlsim.h>

#include <cstdint>
#include <map>
#include <random>
#include <string>
#include <unordered_map>
#include <utility>

namespace hippomodel::CA1 {

class CA1ConnectionGenerator : public ConnectionGenerator {
public:
    // -------------------------------------------------------------------------
    // NOTE (2026-12-06, repeated-synapse delay jitter fix)
    // The constructor previously left jitter seeding to std::random_device.
    // It now accepts simulation.seed to reproduce the jitter sequence.
    // -------------------------------------------------------------------------
    // CA1ConnectionGenerator(
    //     const ConnectivityData& connectivity,
    //     const std::map<std::string, std::map<std::string, float>>& weights);
    CA1ConnectionGenerator(
        const ConnectivityData& connectivity,
        const std::map<std::string, std::map<std::string, float>>& weights,
        std::uint32_t seed);

    void connect(CARLsim* sim, int srcGrp, int i, int destGrp, int j,
                 float& weight, float& maxWt, float& delay, bool& connected) override;

private:
    std::pair<float, float> getCoords(const std::string& group, int global_id) const;

    // Count synapses between local indices i and j in this projection.
    int repeatCount(const std::string& src, const std::string& dest, int i, int j);

    const ConnectivityData& connectivity_;
    const std::map<std::string, std::map<std::string, float>>& weights_;

    // Draw successive delay offsets from the simulation seed.
    std::mt19937 rng_;

    // Reuse the target counts while CARLsim visits the same source neuron and projection.
    std::string cache_src_;
    std::string cache_dest_;
    int cache_pre_ = -1;
    std::unordered_map<int, int> cache_counts_;
};

}  // namespace hippomodel::CA1
