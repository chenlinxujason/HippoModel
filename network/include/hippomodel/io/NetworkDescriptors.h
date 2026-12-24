#pragma once

// NEW (2026-12-11): network metadata for SBI, written to a training folder's metadata.csv.
// Region-independent: works for any network context with config, connections, connectivity and
// config.inputs.sources (DGNetworkContext, CA3NetworkContext, CA1NetworkContext). DGEvaluator.cpp calls it;
// CA3/CA1 can call it the same way once they write training data.
//
// Keys (one row per fact; scripts/sbi/read_metadata.py turns them into the MLP inputs):
//   connectivity_h5    the .h5 file as written in the config
//   n_<group>          neurons in the group (its ID range in the .h5 file)
//   type_<group>       external_excitatory (spike-file input, e.g. LEC/MEC, or DG_GC in CA3),
//                      excitatory or inhibitory
//   syn_<conn>         synapses loaded for the connection (repeated pairs counted each time)
// Not written, because it follows from these rows or from the folder:
//   pre and post group of a connection -> its name, <pre>_<post> (LEC_DGGC: EC_LEC -> DG_GC)
//   the scale N                        -> the folder name <Region>_training_scale<N>
//   totals, ratios, in-degrees         -> computed from n_ and syn_
// scripts/sbi/generate_metadata.py writes the same keys from the .h5 file (folders made before this,
// or a region/network without training data).

#include "hippomodel/network/ConnectionRecorder.h"

#include <cstddef>
#include <map>
#include <string>

namespace hippomodel {

template <class Context, class Setting>
void writeNetworkDescriptors(const Context& ctx, Setting&& setting) {
    setting("connectivity_h5", ctx.config.paths.connectivity_h5);
    std::map<std::string, std::string> groupType;
    for (const auto& c : ctx.connections) {
        if (c.pre_type == Connection::PreType::Excitatory) groupType[c.pre_group] = "excitatory";
        else if (c.pre_type == Connection::PreType::Inhibitory) groupType[c.pre_group] = "inhibitory";
    }
    for (const auto& item : ctx.config.inputs.sources) groupType[item.first] = "external_excitatory";
    for (const auto& item : ctx.connectivity.loc_x) {
        setting("n_" + item.first, item.second.size());
        const auto type = groupType.find(item.first);
        setting("type_" + item.first, type == groupType.end() ? std::string("unknown") : type->second);
    }
    for (const auto& c : ctx.connections) {
        std::size_t synapses = 0;
        const auto pre = ctx.connectivity.divergence.find(c.pre_group);
        if (pre != ctx.connectivity.divergence.end()) {
            const auto post = pre->second.find(c.post_group);
            if (post != pre->second.end())
                for (const auto& fanout : post->second) synapses += fanout.second.size();
        }
        setting("syn_" + c.name, synapses);
    }
}

}  // namespace hippomodel
