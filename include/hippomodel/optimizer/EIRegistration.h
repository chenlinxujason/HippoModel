#pragma once

// NEW (2026-12-09): Excitatory/inhibitory inputs of every postsynaptic group for ProgressiveEI,
// made from the connection list. Replaces the hand-written index lists in spec.ei_registrations.
//
// Rule (the same as the former lists in all three regions): for each postsynaptic group, in the
// order in which it first appears as a target in <Region>ConnectionSetup.cpp, the excitatory
// indices are the positions of its incoming connections from groups created as
// EXCITATORY_NEURON, and the inhibitory indices those from INHIBITORY_NEURON groups, ascending.
// Indices are positions in the connection list (= the optimizer's parameter vector).

#include "hippomodel/network/ConnectionRecorder.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace hippomodel {

struct EIRegistration {
    std::string neuron_type;
    std::vector<int> exc_indices;
    std::vector<int> inh_indices;
};

inline std::vector<EIRegistration> deriveEIRegistrations(const std::vector<Connection>& connections) {
    std::vector<EIRegistration> registrations;
    for (size_t i = 0; i < connections.size(); ++i) {
        const Connection& c = connections[i];
        if (c.pre_type == Connection::PreType::Unknown) {
            throw std::runtime_error("Cannot tell whether " + c.pre_group + " (connection " + c.name +
                                     ") is excitatory or inhibitory. Create it with EXCITATORY_NEURON or "
                                     "INHIBITORY_NEURON, and build the network before deriving EI groups.");
        }
        EIRegistration* target = nullptr;
        for (auto& r : registrations) {
            if (r.neuron_type == c.post_group) target = &r;
        }
        if (!target) {
            registrations.push_back({c.post_group, {}, {}});
            target = &registrations.back();
        }
        auto& indices = c.pre_type == Connection::PreType::Excitatory ? target->exc_indices : target->inh_indices;
        indices.push_back(static_cast<int>(i));
    }
    return registrations;
}

// Prints the groups by connection name, e.g. "[EI] DG_GC excitatory: LEC_DGGC MEC_DGGC ...".
inline void printEIRegistrations(const std::vector<EIRegistration>& registrations,
                                 const std::vector<Connection>& connections) {
    for (const auto& r : registrations) {
        std::cout << "[EI] " << r.neuron_type << " excitatory:";
        for (int i : r.exc_indices) std::cout << ' ' << connections[i].name;
        std::cout << " | inhibitory:";
        for (int i : r.inh_indices) std::cout << ' ' << connections[i].name;
        std::cout << '\n';
    }
    std::cout.flush();
}

}  // namespace hippomodel
