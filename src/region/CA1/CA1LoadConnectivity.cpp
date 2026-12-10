// NEW (2026-12-09): CA1 connectivity file (.h5). Replaces h5_groups in the former CA1RegionSpec.cpp
// and the former src/io/CA1ConnectivityLoader.cpp.
//
// WHEN TO EDIT THIS FILE: when the network gets a neuron group that is in the .h5 file.
// Add one line to the table below. The connections to load are NOT listed here: every
// connection in CA1ConnectionSetup.cpp is loaded from Div/<pre>/<post>/ automatically.

#include "hippomodel/region/CA1/CA1LoadConnectivity.h"

#include <iostream>
#include <string>
#include <vector>

namespace hippomodel::CA1 {

const std::vector<ConnectivityGroup>& ca1ConnectivityGroups() {
    static const std::vector<ConnectivityGroup> groups = {
        // CARLsim group name, first/last global ID in the .h5 file, name under Div/ in the .h5 file
        {"EC_LEC3",   "IDranges/EC/LEC3",           "EC-LEC3"},
        {"EC_MEC3",   "IDranges/EC/MEC3",           "EC-MEC3"},
        {"CA3_PC",    "IDranges/CA3/PC",            "CA3-PC"},
        {"CA1_PC",    "IDranges/CA1/PC",            "CA1-PC"},
        {"CA1_AAC",   "IDranges/CA1/AAC",           "CA1-AAC"},
        {"CA1_BC",    "IDranges/CA1/BC",            "CA1-BC"},
        {"CA1_BCCCK", "IDranges/CA1/BCCCK",         "CA1-BCCCK"},
        {"CA1_BisC",  "IDranges/CA1/Bistratified",  "CA1-Bistratified"},
        {"CA1_NG",    "IDranges/CA1/Neurogliaform", "CA1-Neurogliaform"},
        {"CA1_OLM",   "IDranges/CA1/OLM",           "CA1-OLM"},
        {"CA1_TL",    "IDranges/CA1/Trilaminar",    "CA1-Trilaminar"},
    };
    return groups;
}

ConnectivityData loadCA1Connectivity(const RuntimeConfig& cfg, const std::vector<Connection>& connections) {
    return loadConnectivity(cfg.paths.connectivity_h5, ca1ConnectivityGroups(), connections);
}

}  // namespace hippomodel::CA1
