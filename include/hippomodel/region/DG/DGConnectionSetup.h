#pragma once

#include "hippomodel/network/ConnectionRecorder.h"

#include <map>
#include <string>

class ConnectionGenerator;

namespace hippomodel::DG {

// Makes the DG connections. In the network, `sim` forwards to CARLsim; in a dry run it only
// records the connections (see listDGConnections() in DGNetworkBuilder.h).
void connectDGNetwork(ConnectionRecorder& sim,
                      ConnectionGenerator* myConn,
                      const std::map<std::string, int>& group_ids,
                      std::map<std::string, int>& connectionIDs);

}  // namespace hippomodel::DG
