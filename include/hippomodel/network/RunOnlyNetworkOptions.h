#pragma once

#include <map>
#include <string>

namespace hippomodel {

struct RunOnlyNetworkOptions {
    std::map<std::string, float> absolute_weights;
    std::map<std::string, std::string> spike_files;

    template<class Context, class Endpoints>
    void applyWeights(Context& ctx, const Endpoints& endpoints) const {
        for (const auto& conn : endpoints) {
            const float weight = absolute_weights.at(conn.name);
            ctx.connection_weights[conn.pre_group][conn.post_group] = weight;
            ctx.current_abs_weights[conn.name] = weight;
        }
    }

    template<class Context>
    void setSpikeMonitors(Context& ctx) const {
        for (const auto& [name, id] : ctx.group_ids) {
            const auto file = spike_files.find(name);
            ctx.sim->setSpikeMonitor(id, file == spike_files.end() ? "NULL" : file->second);
        }
    }
};

}  // namespace hippomodel
