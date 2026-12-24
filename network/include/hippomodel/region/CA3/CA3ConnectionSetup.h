#pragma once

#include "hippomodel/network/ConnectionRecorder.h"

#include <map>
#include <string>

class ConnectionGenerator;

namespace hippomodel::CA3 {

// Makes the CA3 connections. In the network, `sim` forwards to CARLsim; in a dry run it only
// records the connections (see listCA3Connections() in CA3NetworkBuilder.h).
void connectCA3Network(ConnectionRecorder& sim,
                       ConnectionGenerator* myConn,
                       const std::map<std::string, int>& group_ids,
                       std::map<std::string, int>& connectionIDs);

}  // namespace hippomodel::CA3
