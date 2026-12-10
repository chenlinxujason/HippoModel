#include "hippomodel/network/CA1ConnectionGenerator.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>

namespace hippomodel::CA1 {

namespace {
// NOTE (2026-12-06, integer delay jitter)
// The old fractional offset could disappear when CARLsim stored whole milliseconds.
// Draw a whole-millisecond offset for each copy of a repeated pair.
constexpr int kRepeatJitterMaxMs = 1;
// CARLsim defines MAX_SYN_DELAY in carlsim/kernel/inc/snn_definitions.h.
constexpr int kMinDelayMs = 1;
constexpr int kMaxDelayMs = 20;
}  // namespace

// NOTE (2026-12-06, jitter seed)
// The old constructor had no seed argument. The builder now supplies simulation.seed
// so repeated runs can reproduce the same sequence of delay offsets.
// CA1ConnectionGenerator::CA1ConnectionGenerator(
//     const ConnectivityData& connectivity,
//     const std::map<std::string, std::map<std::string, float>>& weights)
//     : connectivity_(connectivity), weights_(weights) {}
CA1ConnectionGenerator::CA1ConnectionGenerator(
    const ConnectivityData& connectivity,
    const std::map<std::string, std::map<std::string, float>>& weights,
    std::uint32_t seed)
    : connectivity_(connectivity), weights_(weights), rng_(seed) {}

// NOTE (2026-12-06, repeat counts)
// The old count scanned the fanout for each connection using a global target ID.
// Cache the counts by local target ID for the current source neuron and projection.
int CA1ConnectionGenerator::repeatCount(const std::string& src, const std::string& dest, int i, int j) {
    if (i != cache_pre_ || src != cache_src_ || dest != cache_dest_) {
        cache_src_ = src;
        cache_dest_ = dest;
        cache_pre_ = i;
        cache_counts_.clear();
        const auto& fanoutByPre = connectivity_.divergence.at(src).at(dest);
        const auto it = fanoutByPre.find(i);
        if (it != fanoutByPre.end()) {
            for (int post : it->second) ++cache_counts_[post];
        }
    }
    const auto c = cache_counts_.find(j);
    return (c == cache_counts_.end()) ? 0 : c->second;
}

std::pair<float, float> CA1ConnectionGenerator::getCoords(const std::string& group, int global_id) const {
    const int local_id = global_id - connectivity_.id_offset.at(group);
    const auto& xs = connectivity_.loc_x.at(group);
    const auto& ys = connectivity_.loc_y.at(group);
    if (local_id >= 0 && local_id < static_cast<int>(xs.size()) && local_id < static_cast<int>(ys.size())) {
        return {xs[local_id], ys[local_id]};
    }
    return {NAN, NAN};
}

void CA1ConnectionGenerator::connect(CARLsim* sim, int srcGrp, int i, int destGrp, int j,
                                     float& weight, float& maxWt, float& delay, bool& connected) {
    std::string name_src = sim->getGroupName(srcGrp);
    std::string name_dest = sim->getGroupName(destGrp);

    int ID_pre = i + connectivity_.id_offset.at(name_src);
    int ID_post = j + connectivity_.id_offset.at(name_dest);

    // NOTE (2026-12-06, fanout lookup)
    // A global source ID could miss the fanout or select another neuron's list.
    // repeatCount looks up the local source ID used by the divergence table.
    // static const std::vector<int> emptyFanout;
    // const auto& fanoutByPre = connectivity_.divergence.at(name_src).at(name_dest);
    // const auto fanoutIt = fanoutByPre.find(ID_pre);
    // const auto& fanout = (fanoutIt == fanoutByPre.end()) ? emptyFanout : fanoutIt->second;
    connected = true;

    float w_0 = weights_.at(name_src).at(name_dest);
    float base_w = w_0;

    // Adjust synaptic weight based on y-coordinate for CA1 PCs
    // NOTE (2026-12-06, CA1 weight gradient)
    // This condition also includes CA3_PC inputs to interneurons. Use the destination's y-coordinate below.
    if (name_dest == "CA1_PC" || name_src == "CA3_PC") {
        // ---------------------------------------------------------------------
        // NOTE (2026-12-06, CA1 y-coordinate index fix)
        // The old lookup used the local destination index in the CA1_PC table, so a
        // CA3_PC input to an interneuron used an unrelated pyramidal cell's position.
        // float y_coord = connectivity_.loc_y.at("CA1_PC")[j];
        //
        // Read y from the destination group for the same weight gradient. For CA1_PC
        // targets this selects the same coordinate as before.
        // ---------------------------------------------------------------------
        const auto yIt = connectivity_.loc_y.find(name_dest);
        if (yIt != connectivity_.loc_y.end() && j >= 0 && j < static_cast<int>(yIt->second.size())) {
            float y_coord = yIt->second[j];
            float k = -0.02f * w_0;
            base_w = w_0 + k * y_coord;
        } else {
            base_w = w_0;
        }
    } else {
        base_w = w_0;
    }

    weight = base_w;

    auto preXY = getCoords(name_src, ID_pre);
    auto postXY = getCoords(name_dest, ID_post);

    float x_pre_mm = preXY.first, y_pre_mm = preXY.second;
    float x_post_mm = postXY.first, y_post_mm = postXY.second;

    float velocity = 0.13f;
    if (name_src == "EC_MEC3") velocity = 0.32f;
    else if (name_src == "EC_LEC3") velocity = 1.36f;
    else if (name_src == "CA3_PC") velocity = 0.25f;
    else if (name_src == "CA1_PC") velocity = 0.34f;

    float dx = 0.0f, dy = 0.0f, dist_mm = 0.0f;
    if (std::isfinite(x_pre_mm) && std::isfinite(y_pre_mm) &&
        std::isfinite(x_post_mm) && std::isfinite(y_post_mm)) {
        dx = x_pre_mm - x_post_mm;
        dy = y_pre_mm - y_post_mm;
        dist_mm = std::sqrt(dx * dx + dy * dy);
        delay = dist_mm / velocity;
    } else {
        delay = 1.0f;
    }

    // -------------------------------------------------------------------------
    // NOTE (2026-12-06, repeated-synapse delay jitter fix)
    // Global IDs missed repeats in the local fanout table or counted the wrong pair.
    // The old draw used std::random_device,
    // and CARLsim truncated the resulting delay to whole milliseconds.
    // int repeats = std::count(fanout.begin(), fanout.end(), ID_post);
    // if (repeats > 1) {
    //     static thread_local std::mt19937 rng(std::random_device{}());
    //     std::uniform_real_distribution<float> U01(0.0f, 1.0f);
    //     delay += 1.0f - U01(rng);
    // }
    //
    // For each locally identified repeated pair, draw 0 or 1 ms per copy from
    // the generator seeded with simulation.seed and add it to the whole-ms delay.
    // -------------------------------------------------------------------------
    // Clamp the base delay before the integer conversion. The final clamp follows the jitter.
    int delay_ms = static_cast<int>(std::clamp(delay, 0.0f, static_cast<float>(kMaxDelayMs)));
    if (repeatCount(name_src, name_dest, i, j) > 1) {
        std::uniform_int_distribution<int> jitter(0, kRepeatJitterMaxMs);
        delay_ms += jitter(rng_);
    }
    // -------------------------------------------------------------------------
    // NOTE (2026-12-06, CARLsim delay range)
    // Unchecked delays could index outside the valid delay slots. CARLsim checks its
    // configured maximum globally, and release builds omit its per-synapse assertions.
    // Clamp each final delay to the supported range of 1 through 20 ms.
    // -------------------------------------------------------------------------
    delay_ms = std::clamp(delay_ms, kMinDelayMs, kMaxDelayMs);
    delay = static_cast<float>(delay_ms);

    static int conn_count = 0;
    if (conn_count < 10) {
        std::cout << "Conn " << (conn_count + 1)
                  << " | src=" << name_src << " GID_pre=" << ID_pre
                  << " | dst=" << name_dest << " GID_post=" << ID_post
                  << " | pre=(" << x_pre_mm << "," << y_pre_mm << ")"
                  << " post=(" << x_post_mm << "," << y_post_mm << ")"
                  << " | dist_mm=" << dist_mm
                  << " | velocity=" << velocity
                  << " | delay_ms=" << delay
                  << std::endl;
        conn_count++;
    }
}

}  // namespace hippomodel::CA1
