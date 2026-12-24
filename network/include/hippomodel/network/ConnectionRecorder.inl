#pragma once

// Template part of ConnectionRecorder.h.

#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace hippomodel {

template <class ConnectFunction>
std::vector<Connection> listConnections(const std::vector<std::string>& groups,
                                        ConnectFunction connect, const std::string& source) {
    ConnectionRecorder recorder(groups);
    std::map<std::string, int> groupIds;
    for (size_t i = 0; i < groups.size(); ++i) groupIds[groups[i]] = static_cast<int>(i);
    std::map<std::string, int> connectionIDs;
    try {
        // No generator: a dry run never reaches CARLsim.
        connect(recorder, nullptr, groupIds, connectionIDs);
    } catch (const std::out_of_range&) {
        throw std::runtime_error(source + " uses a group name that is not in the group table of the "
                                 "region's LoadConnectivity.cpp file (group_ids.at failed)");
    }
    return recorder.finish(connectionIDs, source);
}

}  // namespace hippomodel
