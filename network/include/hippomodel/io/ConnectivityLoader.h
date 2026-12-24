#pragma once

// NEW (2026-12-09): Shared reader for the connectivity file (.h5) of every region.
// The region files (src/region/<Region>/<Region>LoadConnectivity.cpp) hold the table of
// neuron groups; the connections to read come from <Region>ConnectionSetup.cpp.
//
// - Reads files with 32-bit or 24-bit neuron IDs (div_id_bits in the Python settings.py).
//   HDF5 converts both to int.
// - Only keeps presynaptic neurons that have synapses. The old loaders also stored an
//   empty list for every neuron without synapses. CARLsim makes the same synapses either way.

#include "hippomodel/io/ConnectivityData.h"
#include "hippomodel/config/RuntimeConfig.h"
#include "hippomodel/network/ConnectionRecorder.h"

#include <string>
#include <vector>

namespace hippomodel {

// One neuron group in the connectivity file.
struct ConnectivityGroup {
    std::string name;           // CARLsim group name, e.g. "DG_GC"
    std::string id_range_path;  // first and last global ID, e.g. "IDranges/DG/GC"
    std::string div_name;       // name under Div/, e.g. "DG-GC"
};

// Check input populations before scanning events, writing logs or loading the synapses.
void requireMatchingInputSizes(const RuntimeConfig& config, const std::vector<ConnectivityGroup>& groups);

// Reads the ID ranges and locations (Locs/HC) of `groups` and the divergence
// (Div/<pre>/<post>/<pre ID>) of every connection in `connections`. IDs in the result are
// local: 0 is the first neuron of each group. Throws if a connection uses a group that is
// not in `groups`. A connection without synapses in the file gets a warning.
ConnectivityData loadConnectivity(const std::string& h5_path,
                                  const std::vector<ConnectivityGroup>& groups,
                                  const std::vector<Connection>& connections);

// Group names in table order (used for the dry run of <Region>ConnectionSetup.cpp).
std::vector<std::string> groupNames(const std::vector<ConnectivityGroup>& groups);

}  // namespace hippomodel
