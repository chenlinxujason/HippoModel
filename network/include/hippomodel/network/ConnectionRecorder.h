#pragma once

// NEW (2026-12-09): The list of connections comes from one place, <Region>ConnectionSetup.cpp.
//
// <Region>ConnectionSetup.cpp keeps its lines exactly as before, for example
//
//     connectionIDs["LEC_DGGC"] = sim.connect(EC_LEC, DG_GC, myConn, 1.0, 0.11, SYN_FIXED);
//
// but its `sim` is a ConnectionRecorder instead of a CARLsim. The recorder passes every
// call on to CARLsim::connect unchanged and notes which groups it connected. After the
// function returns, finish() pairs each call with the name it was stored under in
// connectionIDs. The result, in the order of the lines, is the connection list that the
// rest of the code uses: which connections to load from the .h5 file, which baseline
// weights must exist, and the order of the optimizer's scaling factors.
//
// Dry run: a recorder made from a list of group names does not call CARLsim at all. It
// gives group i the fake ID i and returns made-up connection IDs. It is used to read the
// connection list before CARLsim exists (to load the .h5 file, check the weights, ...).

#include <map>
#include <string>
#include <vector>

class CARLsim;
class ConnectionGenerator;

namespace hippomodel {

struct Connection {
    // Excitatory or inhibitory presynaptic group (from createGroup / createSpikeGeneratorGroup).
    // A dry run cannot know it and leaves it Unknown.
    enum class PreType { Unknown, Excitatory, Inhibitory };

    std::string name;        // the key in connectionIDs["..."], e.g. "LEC_DGGC"
    std::string pre_group;   // CARLsim group name, e.g. "EC_LEC"
    std::string post_group;  // CARLsim group name, e.g. "DG_GC"
    PreType pre_type = PreType::Unknown;
};

class ConnectionRecorder {
public:
    // Records the calls and forwards them to sim.connect.
    explicit ConnectionRecorder(CARLsim& sim);
    // Dry run: group ID i stands for group_names[i]; nothing is sent to CARLsim.
    explicit ConnectionRecorder(std::vector<std::string> group_names);

    // Same arguments and result as CARLsim::connect(int, int, ConnectionGenerator*, float, float, bool).
    short int connect(int grpIdPre, int grpIdPost, ConnectionGenerator* conn,
                      float mulSynFast, float mulSynSlow, bool synWtType);

    // Pairs connectionIDs (name -> connection ID) with the recorded calls and returns the
    // connections in the order of the calls. Throws unless every call was stored under
    // exactly one name, every name holds the result of one call, and no two connections
    // join the same pair of groups. `source` names the file in error messages.
    std::vector<Connection> finish(const std::map<std::string, int>& connectionIDs,
                                   const std::string& source) const;

private:
    struct Call {
        short int id;
        int pre;
        int post;
        Connection::PreType pre_type;
    };

    std::string groupName(int grpId) const;

    CARLsim* sim_ = nullptr;
    std::vector<std::string> dry_run_groups_;
    std::vector<Call> calls_;
};

// Runs a <Region>ConnectionSetup.cpp function without CARLsim and returns its connections.
// `groups` are the group names the function may look up in group_ids.
template <class ConnectFunction>
std::vector<Connection> listConnections(const std::vector<std::string>& groups,
                                        ConnectFunction connect, const std::string& source);

// Throws unless both lists have the same names, groups and order (the dry run and the real
// network must agree).
void requireSameConnections(const std::vector<Connection>& expected,
                            const std::vector<Connection>& actual, const std::string& source);

// Connection names in list order (the optimizer's parameter order).
std::vector<std::string> connectionNames(const std::vector<Connection>& connections);

// Throws unless `baseline` has exactly one weight per connection: no missing and no unknown names.
// `source` names the file in error messages, e.g. "DGBaselineWeights.cpp".
void requireBaselineWeights(const std::string& source, const std::vector<Connection>& connections,
                            const std::map<std::string, float>& baseline);

}  // namespace hippomodel

#include "hippomodel/network/ConnectionRecorder.inl"
