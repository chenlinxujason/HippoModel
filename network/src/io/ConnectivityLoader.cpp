// NEW (2026-12-09): Shared connectivity (.h5) reader. See ConnectivityLoader.h.

#include "hippomodel/io/ConnectivityLoader.h"
#include "hippomodel/io/InputCoverage.h"

#include <highfive/H5File.hpp>
#include <hdf5.h>

#include <algorithm>
#include <chrono>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace hippomodel {
namespace {

struct IdRange {
    int first = 0;
    int last = -1;
    int size() const { return last - first + 1; }
};

IdRange readIdRange(const HighFive::File& file, const std::string& path) {
    std::vector<int> range;
    if (!file.exist(path)) {
        throw std::runtime_error(path + " is not in " + file.getName() + ". Check the group table in the region's "
                                 "LoadConnectivity.cpp, or regenerate the .h5 file with this neuron type.");
    }
    file.getDataSet(path).read(range);
    if (range.size() != 2 || range[1] < range[0] - 1) {
        throw std::runtime_error("Unexpected ID range in " + path);
    }
    return {range[0], range[1]};
}

// Rows first..last of Locs/HC (x and y in mm), converted to float by HDF5 as in the old loaders.
void readLocations(const HighFive::File& file, IdRange ids, std::vector<float>& x, std::vector<float>& y) {
    x.clear();
    y.clear();
    if (ids.size() <= 0) return;
    const HighFive::DataSet locs = file.getDataSet("Locs/HC");
    std::vector<float> xy(static_cast<std::size_t>(ids.size()) * 2);
    hid_t fileSpace = H5Dget_space(locs.getId());
    const hsize_t start[2] = {static_cast<hsize_t>(ids.first), 0};
    const hsize_t count[2] = {static_cast<hsize_t>(ids.size()), 2};
    hid_t memSpace = H5Screate_simple(2, count, nullptr);
    herr_t status = H5Sselect_hyperslab(fileSpace, H5S_SELECT_SET, start, nullptr, count, nullptr);
    if (status >= 0) status = H5Dread(locs.getId(), H5T_NATIVE_FLOAT, memSpace, fileSpace, H5P_DEFAULT, xy.data());
    H5Sclose(memSpace);
    H5Sclose(fileSpace);
    if (status < 0) throw std::runtime_error("Unable to read Locs/HC rows " + std::to_string(ids.first) + ".." + std::to_string(ids.last));
    x.resize(ids.size());
    y.resize(ids.size());
    for (int i = 0; i < ids.size(); ++i) {
        x[i] = xy[2 * i];
        y[i] = xy[2 * i + 1];
    }
}

// Reads Div/<preName>/<postName>/<pre ID> for every presynaptic neuron that has synapses.
// Each dataset holds the global IDs of the targets (repeats allowed), stored with 32 or 24 bits.
// Returns the number of synapses and the largest stored ID size in bytes (4 or 3).
std::pair<std::size_t, std::size_t> readDivergenceGroup(const HighFive::File& file,
                                                        const std::string& preName, IdRange pre,
                                                        const std::string& postName, IdRange post,
                                                        std::map<int, std::vector<int>>& fanoutByPre) {
    const std::string path = "Div/" + preName + "/" + postName;
    // The Python generator deletes empty groups, so a missing group means no synapses.
    if (!file.exist("Div") || !file.getGroup("Div").exist(preName) ||
        !file.getGroup("Div").getGroup(preName).exist(postName)) {
        return {0, 0};
    }
    const HighFive::Group group = file.getGroup(path);

    // Dataset names are the global IDs of the presynaptic neurons that have synapses.
    // (Probing each ID uses less memory than listing the names with H5Literate.)
    std::size_t synapses = 0;
    std::size_t idBytes = 0;
    for (int globalPre = pre.first; globalPre <= pre.last; ++globalPre) {
        const std::string name = std::to_string(globalPre);
        const htri_t exists = H5Lexists(group.getId(), name.c_str(), H5P_DEFAULT);
        if (exists < 0) throw std::runtime_error("Unable to inspect " + path + "/" + name);
        if (exists == 0) continue;  // this neuron has no synapses onto this group
        hid_t dataset = H5Dopen2(group.getId(), name.c_str(), H5P_DEFAULT);
        if (dataset < 0) throw std::runtime_error("Unable to open " + path + "/" + name);
        hid_t space = H5Dget_space(dataset);
        hid_t type = H5Dget_type(dataset);
        const hssize_t n = H5Sget_simple_extent_npoints(space);
        idBytes = std::max(idBytes, H5Tget_size(type));
        const bool isInteger = H5Tget_class(type) == H5T_INTEGER;
        H5Tclose(type);
        H5Sclose(space);
        if (n < 0 || !isInteger) {
            H5Dclose(dataset);
            throw std::runtime_error("Unexpected dataset type or size in " + path + "/" + name);
        }
        std::vector<int> targets(static_cast<std::size_t>(n));
        // HDF5 converts the stored 32-bit or 24-bit unsigned IDs to int.
        const herr_t status = n == 0 ? 0 : H5Dread(dataset, H5T_NATIVE_INT, H5S_ALL, H5S_ALL, H5P_DEFAULT, targets.data());
        H5Dclose(dataset);
        if (status < 0) throw std::runtime_error("Unable to read " + path + "/" + name);
        if (targets.empty()) continue;

        for (int& postId : targets) {
            if (postId < post.first || postId > post.last) {
                throw std::runtime_error("Target ID " + std::to_string(postId) + " in " + path + "/" + name +
                                         " is not a " + postName + " neuron");
            }
            postId -= post.first;  // local ID: 0 is the first neuron of the postsynaptic group
        }
        synapses += targets.size();
        fanoutByPre.emplace_hint(fanoutByPre.end(), globalPre - pre.first, std::move(targets));
    }
    return {synapses, idBytes};
}

}  // namespace

void requireMatchingInputSizes(const RuntimeConfig& config, const std::vector<ConnectivityGroup>& groups) {
    HighFive::File file(config.paths.connectivity_h5, HighFive::File::ReadOnly);
    for (const auto& [name, input] : config.inputs.sources) {
        const auto group = std::find_if(groups.begin(), groups.end(),
                                        [&](const auto& g) { return g.name == name; });
        if (group == groups.end())
            throw std::runtime_error("Unknown input group " + name + " for " + config.selected_region);
        if (input.poisson_rate_hz) continue;
        const int expected = readIdRange(file, group->id_range_path).size();
        const int actual = spikeNeuronCount(input.file);
        if (expected != actual)
            throw std::runtime_error("Input " + name + " (" + input.file + ") has " + std::to_string(actual) +
                                     " neurons, but " + config.paths.connectivity_h5 + " expects " +
                                     std::to_string(expected) + ". Check the upstream network scale and spike file.");
    }
}

ConnectivityData loadConnectivity(const std::string& h5_path,
                                  const std::vector<ConnectivityGroup>& groups,
                                  const std::vector<Connection>& connections) {
    const auto t0 = std::chrono::steady_clock::now();
    ConnectivityData data;
    HighFive::File file(h5_path, HighFive::File::ReadOnly);

    std::map<std::string, const ConnectivityGroup*> groupByName;
    std::map<std::string, IdRange> idRange;
    for (const auto& group : groups) {
        if (groupByName.count(group.name))
            throw std::runtime_error("Group " + group.name + " is listed twice in the group table of LoadConnectivity.cpp");
        groupByName[group.name] = &group;
        idRange[group.name] = readIdRange(file, group.id_range_path);
        data.id_offset[group.name] = idRange[group.name].first;
        readLocations(file, idRange[group.name], data.loc_x[group.name], data.loc_y[group.name]);
    }

    std::size_t totalSynapses = 0;
    std::size_t idBytes = 0;
    for (const auto& p : connections) {
        const auto preIt = groupByName.find(p.pre_group);
        const auto postIt = groupByName.find(p.post_group);
        if (preIt == groupByName.end() || postIt == groupByName.end()) {
            throw std::runtime_error("Connection " + p.name + " (" + p.pre_group + " -> " + p.post_group +
                                     ") uses a group that is not in the group table of LoadConnectivity.cpp");
        }
        auto& fanoutByPre = data.divergence[p.pre_group][p.post_group];
        if (!fanoutByPre.empty()) continue;  // listed twice (ConnectionRecorder rejects this)

        std::cout << "Loading " << p.pre_group << " to " << p.post_group << std::endl;
        const auto [synapses, bytes] = readDivergenceGroup(file, preIt->second->div_name, idRange.at(p.pre_group),
                                                           postIt->second->div_name, idRange.at(p.post_group), fanoutByPre);
        if (synapses == 0) {
            std::cout << "Warning: no synapses for " << p.name << " in " << h5_path << " (Div/"
                      << preIt->second->div_name << "/" << postIt->second->div_name
                      << " is missing or empty)" << std::endl;
        }
        totalSynapses += synapses;
        idBytes = std::max(idBytes, bytes);
    }

    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "Loaded " << totalSynapses << " synapses";
    if (idBytes > 0) std::cout << " (" << 8 * idBytes << "-bit IDs)";
    std::cout << " from " << h5_path << " in " << seconds << " s" << std::endl;
    return data;
}

std::vector<std::string> groupNames(const std::vector<ConnectivityGroup>& groups) {
    std::vector<std::string> names;
    for (const auto& g : groups) names.push_back(g.name);
    return names;
}

}  // namespace hippomodel
