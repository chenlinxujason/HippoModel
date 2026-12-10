// NEW (2026-12-09): see ConnectionRecorder.h.

#include "hippomodel/network/ConnectionRecorder.h"

#include <carlsim.h>

#include <map>
#include <set>
#include <stdexcept>
#include <utility>

namespace hippomodel {

ConnectionRecorder::ConnectionRecorder(CARLsim& sim) : sim_(&sim) {}

ConnectionRecorder::ConnectionRecorder(std::vector<std::string> group_names)
    : dry_run_groups_(std::move(group_names)) {}

std::string ConnectionRecorder::groupName(int grpId) const {
    if (sim_) return sim_->getGroupName(grpId);
    if (grpId < 0 || grpId >= static_cast<int>(dry_run_groups_.size())) {
        throw std::runtime_error("Unknown group ID " + std::to_string(grpId) + " in a dry run");
    }
    return dry_run_groups_[grpId];
}

short int ConnectionRecorder::connect(int grpIdPre, int grpIdPost, ConnectionGenerator* conn,
                                      float mulSynFast, float mulSynSlow, bool synWtType) {
    Call call{0, grpIdPre, grpIdPost, Connection::PreType::Unknown};
    if (sim_) {
        call.id = sim_->connect(grpIdPre, grpIdPost, conn, mulSynFast, mulSynSlow, synWtType);
        const bool excitatory = sim_->isExcitatoryGroup(grpIdPre);
        const bool inhibitory = sim_->isInhibitoryGroup(grpIdPre);
        if (excitatory != inhibitory) {
            call.pre_type = excitatory ? Connection::PreType::Excitatory : Connection::PreType::Inhibitory;
        }
    } else {
        groupName(grpIdPre);   // checks the IDs
        groupName(grpIdPost);
        if (calls_.size() >= 32767) throw std::runtime_error("Too many connections for CARLsim (connection IDs are short int)");
        call.id = static_cast<short int>(calls_.size());
    }
    calls_.push_back(call);
    return call.id;
}

std::vector<Connection> ConnectionRecorder::finish(const std::map<std::string, int>& connectionIDs,
                                                   const std::string& source) const {
    std::map<int, size_t> callById;
    for (size_t i = 0; i < calls_.size(); ++i) {
        if (!callById.emplace(calls_[i].id, i).second) {
            throw std::runtime_error(source + ": CARLsim returned connection ID " +
                                     std::to_string(calls_[i].id) + " twice");
        }
    }

    std::vector<std::string> nameOfCall(calls_.size());
    for (const auto& [name, id] : connectionIDs) {
        const auto it = callById.find(id);
        if (it == callById.end()) {
            throw std::runtime_error(source + ": connectionIDs[\"" + name +
                                     "\"] does not hold the result of a sim.connect(...) call");
        }
        std::string& owner = nameOfCall[it->second];
        if (!owner.empty()) {
            throw std::runtime_error(source + ": connectionIDs[\"" + owner + "\"] and connectionIDs[\"" +
                                     name + "\"] hold the same sim.connect(...) call");
        }
        owner = name;
    }

    std::vector<Connection> connections;
    std::set<std::pair<std::string, std::string>> pairs;
    for (size_t i = 0; i < calls_.size(); ++i) {
        const std::string pre = groupName(calls_[i].pre);
        const std::string post = groupName(calls_[i].post);
        if (nameOfCall[i].empty()) {
            throw std::runtime_error(source + ": the sim.connect(" + pre + ", " + post +
                                     ", ...) call is not stored in connectionIDs[\"...\"] "
                                     "(or its name was used twice, so it was overwritten)");
        }
        if (!pairs.emplace(pre, post).second) {
            throw std::runtime_error(source + ": " + pre + " -> " + post +
                                     " is connected twice. Weights and .h5 connectivity are stored per "
                                     "pair of groups, so each pair can have one connection only.");
        }
        connections.push_back({nameOfCall[i], pre, post, calls_[i].pre_type});
    }
    return connections;
}

void requireSameConnections(const std::vector<Connection>& expected,
                            const std::vector<Connection>& actual, const std::string& source) {
    bool same = expected.size() == actual.size();
    for (size_t i = 0; same && i < expected.size(); ++i) {
        same = expected[i].name == actual[i].name && expected[i].pre_group == actual[i].pre_group &&
               expected[i].post_group == actual[i].post_group;
    }
    if (!same) {
        throw std::runtime_error(source + " made different connections when it was run with CARLsim "
                                 "than in the dry run. It must make the same sim.connect calls every time.");
    }
}

void requireBaselineWeights(const std::string& source, const std::vector<Connection>& connections,
                            const std::map<std::string, float>& baseline) {
    std::set<std::string> known;
    std::string missing;
    for (const auto& c : connections) {
        known.insert(c.name);
        if (!baseline.count(c.name)) missing += (missing.empty() ? "" : ", ") + c.name;
    }
    std::string unknown;
    for (const auto& entry : baseline) {
        if (!known.count(entry.first)) unknown += (unknown.empty() ? "" : ", ") + entry.first;
    }
    if (!missing.empty()) {
        throw std::runtime_error(source + ": no baseline weight for " + missing +
                                 " (every connection in the region's ConnectionSetup.cpp needs one)");
    }
    if (!unknown.empty()) {
        throw std::runtime_error(source + ": baseline weight for " + unknown +
                                 ", which is not a connection in the region's ConnectionSetup.cpp (misspelled?)");
    }
}

std::vector<std::string> connectionNames(const std::vector<Connection>& connections) {
    std::vector<std::string> names;
    names.reserve(connections.size());
    for (const auto& c : connections) names.push_back(c.name);
    return names;
}

}  // namespace hippomodel
