// NEW (2026-12-09): CA3 connectivity file (.h5). Replaces h5_groups in the former CA3RegionSpec.cpp
// and the former src/io/CA3ConnectivityLoader.cpp.
//
// WHEN TO EDIT THIS FILE: when the network gets a neuron group that is in the .h5 file.
// Add one line to the table below. The connections to load are NOT listed here: every
// connection in CA3ConnectionSetup.cpp is loaded from Div/<pre>/<post>/ automatically.

#include "hippomodel/region/CA3/CA3LoadConnectivity.h"

#include <highfive/H5File.hpp>

#include <iostream>
#include <string>
#include <vector>

namespace hippomodel::CA3 {

const std::vector<ConnectivityGroup>& ca3ConnectivityGroups() {
    static const std::vector<ConnectivityGroup> groups = {
        // CARLsim group name, first/last global ID in the .h5 file, name under Div/ in the .h5 file
        {"EC_LEC",    "IDranges/EC/LEC",           "EC-LEC"},
        {"EC_MEC",    "IDranges/EC/MEC",           "EC-MEC"},
        {"DG_GC",     "IDranges/DG/GC",            "DG-GC"},
        {"CA3_PC",    "IDranges/CA3/PC",           "CA3-PC"},
        {"CA3_AAC",   "IDranges/CA3/AAC",          "CA3-AAC"},
        {"CA3_BC",    "IDranges/CA3/BC",           "CA3-BC"},
        {"CA3_BCCCK", "IDranges/CA3/BCCCK",        "CA3-BCCCK"},
        {"CA3_BisC",  "IDranges/CA3/Bistratified", "CA3-Bistratified"},
        {"CA3_MFA",   "IDranges/CA3/MFA",          "CA3-MFA"},
        {"CA3_OLM",   "IDranges/CA3/OLM",          "CA3-OLM"},
        {"CA3_TL",    "IDranges/CA3/Trilaminar",   "CA3-Trilaminar"},
    };
    return groups;
}

ConnectivityData loadCA3Connectivity(const RuntimeConfig& cfg, const std::vector<Connection>& connections) {
    ConnectivityData data = loadConnectivity(cfg.paths.connectivity_h5, ca3ConnectivityGroups(), connections);

    // CA3 pyramidal cells: CAregion/<ID> holds "a", "b" or "c". Keep the IDs of the CA3c cells.
    HighFive::File file(cfg.paths.connectivity_h5, HighFive::File::ReadOnly);
    const HighFive::Group caRegion = file.getGroup("CAregion");
    const int first = data.id_offset.at("CA3_PC");
    const int n = static_cast<int>(data.loc_x.at("CA3_PC").size());
    for (int id = first; id < first + n; ++id) {
        std::string region;
        caRegion.getDataSet(std::to_string(id)).read(region);
        if (!region.empty() && region[0] == 'c') data.ca3_pc_c_global_ids.push_back(id);
    }
    return data;
}

}  // namespace hippomodel::CA3
