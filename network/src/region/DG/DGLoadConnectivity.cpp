// NEW (2026-12-09): DG connectivity file (.h5). Replaces h5_groups in the former DGRegionSpec.cpp
// and the former src/io/DGConnectivityLoader.cpp.
//
// WHEN TO EDIT THIS FILE: when the network gets a neuron group that is in the .h5 file.
// Add one line to the table below. The connections to load are NOT listed here: every
// connection in DGConnectionSetup.cpp is loaded from Div/<pre>/<post>/ automatically.

#include "hippomodel/region/DG/DGLoadConnectivity.h"

#include <iostream>
#include <string>
#include <vector>

namespace hippomodel::DG {

const std::vector<ConnectivityGroup>& dgConnectivityGroups() {
    static const std::vector<ConnectivityGroup> groups = {
        // CARLsim group name, first/last global ID in the .h5 file, name under Div/ in the .h5 file
        {"EC_LEC",   "IDranges/EC/LEC",   "EC-LEC"},
        {"EC_MEC",   "IDranges/EC/MEC",   "EC-MEC"},
        {"DG_GC",    "IDranges/DG/GC",    "DG-GC"},
        {"DG_MC",    "IDranges/DG/MC",    "DG-MC"},
        {"DG_AAC",   "IDranges/DG/AAC",   "DG-AAC"},
        {"DG_BC",    "IDranges/DG/BC",    "DG-BC"},
        {"DG_BCCCK", "IDranges/DG/BCCCK", "DG-BCCCK"},
        {"DG_HICAP", "IDranges/DG/HICAP", "DG-HICAP"},
        {"DG_HIPP",  "IDranges/DG/HIPP",  "DG-HIPP"},
        {"DG_MOPP",  "IDranges/DG/MOPP",  "DG-MOPP"},
        {"DG_TML",   "IDranges/DG/TML",   "DG-TML"},
    };
    return groups;
}

ConnectivityData loadDGConnectivity(const RuntimeConfig& cfg, const std::vector<Connection>& connections) {
    ConnectivityData data = loadConnectivity(cfg.paths.connectivity_h5, dgConnectivityGroups(), connections);

    // DG granule cells: x < 0 is the infrapyramidal blade, x >= 0 the suprapyramidal blade.
    const int first = data.id_offset.at("DG_GC");
    const auto& x = data.loc_x.at("DG_GC");
    for (std::size_t i = 0; i < x.size(); ++i) {
        const int id = first + static_cast<int>(i);
        if (x[i] < 0.0f) data.dg_gc_infra_global_ids.push_back(id);
        else data.dg_gc_supra_global_ids.push_back(id);
    }
    std::cout << "Number of IDs classified as supra: " << data.dg_gc_supra_global_ids.size() << std::endl;
    std::cout << "Number of IDs classified as infra: " << data.dg_gc_infra_global_ids.size() << std::endl;
    return data;
}

}  // namespace hippomodel::DG
