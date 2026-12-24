#include "hippomodel/network/DGConnectionGenerator.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <random>

namespace hippomodel::DG {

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
// DGConnectionGenerator::DGConnectionGenerator(
//     const ConnectivityData& connectivity,
//     const std::map<std::string, std::map<std::string, float>>& weights)
//     : connectivity_(connectivity), weights_(weights) {}
DGConnectionGenerator::DGConnectionGenerator(
    const ConnectivityData& connectivity,
    const std::map<std::string, std::map<std::string, float>>& weights,
    std::uint32_t seed)
    : connectivity_(connectivity), weights_(weights), rng_(seed) {}

// NOTE (2026-12-06, repeat counts)
// The old count scanned the fanout for each connection using a global target ID.
// Cache the counts by local target ID for the current source neuron and projection.
int DGConnectionGenerator::repeatCount(const std::string& src, const std::string& dest, int i, int j) {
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

std::pair<float, float> DGConnectionGenerator::getCoords(const std::string& group, int global_id) const {
    static int nan_dbg = 0;
    const auto offsetIt = connectivity_.id_offset.find(group);
    if (offsetIt == connectivity_.id_offset.end()) {
        if (nan_dbg < 20) {
            std::cout << "[COORDS] MISSING OFFSET for group=" << group << " (gid=" << global_id << ")" << std::endl;
            nan_dbg++;
        }
        return {NAN, NAN};
    }

    const int local_id = global_id - offsetIt->second;
    const auto xIt = connectivity_.loc_x.find(group);
    const auto yIt = connectivity_.loc_y.find(group);
    if (xIt == connectivity_.loc_x.end() || yIt == connectivity_.loc_y.end()) {
        if (nan_dbg < 20) {
            std::cout << "[COORDS] UNKNOWN GROUP=" << group << " (gid=" << global_id << ")" << std::endl;
            nan_dbg++;
        }
        return {NAN, NAN};
    }

    const auto& xs = xIt->second;
    const auto& ys = yIt->second;
    if (local_id >= 0 && local_id < static_cast<int>(xs.size()) && local_id < static_cast<int>(ys.size())) {
        return {xs[local_id], ys[local_id]};
    }

    if (nan_dbg < 20) {
        std::cout << "[COORDS] OOB for group=" << group
                  << " gid=" << global_id
                  << " offset=" << offsetIt->second
                  << " local_id=" << local_id
                  << " xs.size()=" << xs.size()
                  << " ys.size()=" << ys.size() << std::endl;
        nan_dbg++;
    }
    return {NAN, NAN};
}

void DGConnectionGenerator::connect(CARLsim* sim, int srcGrp, int i, int destGrp, int j,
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
    weight = weights_.at(name_src).at(name_dest);

    auto preXY = getCoords(name_src, ID_pre);
    auto postXY = getCoords(name_dest, ID_post);

    float x_pre_mm = preXY.first, y_pre_mm = preXY.second;
    float x_post_mm = postXY.first, y_post_mm = postXY.second;

    // Add DGGC infra and supra scaling
    if (name_dest == "DG_GC" &&
        (name_src == "EC_MEC" || name_src == "EC_LEC") &&
        std::isfinite(x_post_mm) && x_post_mm <= 0.0f) {
        weight *= 1.19f;
    }

    // -------------------------------------------------------------------------
    // NOTE (2026-12-06, conduction velocities)
    // DG_GC previously used the 0.13 m/s default. Its active value is now 0.27 m/s,
    // the speed measured along rat mossy fibers at 25 C (Kress et al., 2008).
    // The delay calculation uses straight-line distance. With an axon path about
    // 1.59 times that distance, the equivalent speed would be about 0.17 m/s.
    // EC_MEC uses 0.32 m/s and EC_LEC uses 1.36 m/s. Every source other than
    // EC_MEC, EC_LEC and DG_GC uses the 0.13 m/s default, including interneurons
    // and all six projections from excitatory mossy cells (DG_MC). For comparison,
    // Hu and Jonas (2014) measured about 0.52 m/s along rat basket-cell axons at 22-25 C.
    // -------------------------------------------------------------------------
    float velocity = 0.13f;
    if (name_src == "EC_MEC") velocity = 0.32f;
    else if (name_src == "EC_LEC") velocity = 1.36f;
    
    else if (name_src == "DG_GC") velocity = 0.27f;  // ADD (12/06/2026): GC mossy fibers (Kress et al. 2008, rat, 25 C)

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
    // Jitter never ran in the DG files checked. The old draw used std::random_device,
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

}  // namespace hippomodel::DG
