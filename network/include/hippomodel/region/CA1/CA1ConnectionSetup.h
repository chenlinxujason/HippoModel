#pragma once

#include "hippomodel/network/ConnectionRecorder.h"

#include <map>
#include <string>

class ConnectionGenerator;

namespace hippomodel::CA1 {

// Makes the CA1 connections. In the network, `sim` forwards to CARLsim; in a dry run it only
// records the connections (see listCA1Connections() in CA1NetworkBuilder.h).
void connectCA1Network(ConnectionRecorder& sim,
                       ConnectionGenerator* myConn,
                       const std::map<std::string, int>& group_ids,
                       std::map<std::string, int>& connectionIDs);

}  // namespace hippomodel::CA1
