// The connection list of each region comes from <Region>ConnectionSetup.cpp (NEW 2026-12-09).
// These tests check it against the lists of the former <Region>RegionSpec.cpp, which they keep
// frozen below: the optimizer's parameter order and the excitatory/inhibitory registrations must
// not change unless the connections change. When you add or remove a connection, update the
// frozen lists here on purpose.

#include "hippomodel/network/CA1NetworkBuilder.h"
#include "hippomodel/network/CA3NetworkBuilder.h"
#include "hippomodel/network/DGNetworkBuilder.h"
#include "hippomodel/optimizer/EIRegistration.h"
#include "hippomodel/region/CA1/CA1BaselineWeights.h"
#include "hippomodel/region/CA1/CA1LoadConnectivity.h"
#include "hippomodel/region/CA3/CA3BaselineWeights.h"
#include "hippomodel/region/CA3/CA3LoadConnectivity.h"
#include "hippomodel/region/DG/DGBaselineWeights.h"
#include "hippomodel/region/DG/DGLoadConnectivity.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

// Former DGRegionSpec.cpp (before 2026-12-09): optimized_connection_order and ei_registrations.
const std::vector<std::string> kDGOrder = {
        "LEC_DGGC", "MEC_DGGC", "DGMC_DGGC", "DGAAC_DGGC", "DGBC_DGGC",
        "DGBCCCK_DGGC", "DGHICAP_DGGC", "DGHIPP_DGGC", "DGMOPP_DGGC", "DGTML_DGGC",
        "DGGC_DGMC", "DGMC_DGMC", "DGAAC_DGMC", "DGTML_DGMC", "LEC_DGAAC",
        "MEC_DGAAC", "DGGC_DGAAC", "DGMC_DGAAC", "DGBC_DGAAC", "DGBCCCK_DGAAC",
        "DGHICAP_DGAAC", "DGHIPP_DGAAC", "DGMOPP_DGAAC", "DGTML_DGAAC", "LEC_DGBC",
        "MEC_DGBC", "DGGC_DGBC", "DGMC_DGBC", "DGBC_DGBC", "DGBCCCK_DGBC",
        "DGHICAP_DGBC", "DGHIPP_DGBC", "DGMOPP_DGBC", "DGTML_DGBC", "LEC_DGBCCCK",
        "MEC_DGBCCCK", "DGAAC_DGBCCCK", "DGBC_DGBCCCK", "DGBCCCK_DGBCCCK", "DGHICAP_DGBCCCK",
        "DGHIPP_DGBCCCK", "DGMOPP_DGBCCCK", "DGTML_DGBCCCK", "LEC_DGHICAP", "MEC_DGHICAP",
        "DGGC_DGHICAP", "DGMC_DGHICAP", "DGBC_DGHICAP", "DGBCCCK_DGHICAP", "DGHICAP_DGHICAP",
        "DGHIPP_DGHICAP", "DGMOPP_DGHICAP", "DGTML_DGHICAP", "DGGC_DGHIPP", "DGMC_DGHIPP",
        "DGTML_DGHIPP", "LEC_DGMOPP", "MEC_DGMOPP", "DGHIPP_DGMOPP", "DGMOPP_DGMOPP",
        "DGTML_DGMOPP", "LEC_DGTML", "MEC_DGTML", "DGHICAP_DGTML", "DGHIPP_DGTML",
        "DGMOPP_DGTML", "DGTML_DGTML",
};
const std::vector<hippomodel::EIRegistration> kDGEI = {
        {"DG_GC", {0,1,2}, {3,4,5,6,7,8,9}},
        {"DG_MC", {10,11}, {12,13}},
        {"DG_AAC", {14,15,16,17}, {18,19,20,21,22,23}},
        {"DG_BC", {24,25,26,27}, {28,29,30,31,32,33}},
        {"DG_BCCCK", {34,35}, {36,37,38,39,40,41,42}},
        {"DG_HICAP", {43,44,45,46}, {47,48,49,50,51,52}},
        {"DG_HIPP", {53,54}, {55}},
        {"DG_MOPP", {56,57}, {58,59,60}},
        {"DG_TML", {61,62}, {63,64,65,66}},
};

// Former CA3RegionSpec.cpp (before 2026-12-09): optimized_connection_order and ei_registrations.
const std::vector<std::string> kCA3Order = {
        "LEC_CA3PC", "MEC_CA3PC", "DGGC_CA3PC", "CA3PC_CA3PC", "CA3AAC_CA3PC",
        "CA3BC_CA3PC", "CA3BCCCK_CA3PC", "CA3BisC_CA3PC", "CA3MFA_CA3PC", "CA3OLM_CA3PC",
        "CA3TL_CA3PC", "LEC_CA3AAC", "MEC_CA3AAC", "DGGC_CA3AAC", "CA3PC_CA3AAC",
        "CA3BCCCK_CA3AAC", "CA3BisC_CA3AAC", "CA3OLM_CA3AAC", "CA3TL_CA3AAC", "LEC_CA3BC",
        "MEC_CA3BC", "DGGC_CA3BC", "CA3PC_CA3BC", "CA3BC_CA3BC", "CA3BCCCK_CA3BC",
        "CA3BisC_CA3BC", "CA3MFA_CA3BC", "CA3OLM_CA3BC", "CA3TL_CA3BC", "DGGC_CA3BCCCK",
        "CA3PC_CA3BCCCK", "CA3BC_CA3BCCCK", "CA3BCCCK_CA3BCCCK", "CA3BisC_CA3BCCCK", "CA3MFA_CA3BCCCK",
        "CA3OLM_CA3BCCCK", "CA3TL_CA3BCCCK", "DGGC_CA3BisC", "CA3PC_CA3BisC", "CA3BC_CA3BisC",
        "CA3BCCCK_CA3BisC", "CA3BisC_CA3BisC", "CA3MFA_CA3BisC", "CA3OLM_CA3BisC", "CA3TL_CA3BisC",
        "DGGC_CA3MFA", "CA3PC_CA3MFA", "CA3BC_CA3MFA", "CA3BCCCK_CA3MFA", "CA3BisC_CA3MFA",
        "CA3MFA_CA3MFA", "CA3OLM_CA3MFA", "CA3TL_CA3MFA", "CA3PC_CA3OLM", "CA3BisC_CA3OLM",
        "CA3OLM_CA3OLM", "CA3TL_CA3OLM", "CA3PC_CA3TL", "CA3BisC_CA3TL", "CA3OLM_CA3TL",
        "CA3TL_CA3TL",
};
const std::vector<hippomodel::EIRegistration> kCA3EI = {
        {"CA3_PC", {0,1,2,3}, {4,5,6,7,8,9,10}},
        {"CA3_AAC", {11,12,13,14}, {15,16,17,18}},
        {"CA3_BC", {19,20,21,22}, {23,24,25,26,27,28}},
        {"CA3_BCCCK", {29,30}, {31,32,33,34,35,36}},
        {"CA3_BisC", {37,38}, {39,40,41,42,43,44}},
        {"CA3_MFA", {45,46}, {47,48,49,50,51,52}},
        {"CA3_OLM", {53}, {54,55,56}},
        {"CA3_TL", {57}, {58,59,60}},
};

// Former CA1RegionSpec.cpp (before 2026-12-09): optimized_connection_order and ei_registrations.
const std::vector<std::string> kCA1Order = {
        "LEC3_CA1PC", "MEC3_CA1PC", "CA3PC_CA1PC", "CA1PC_CA1PC", "CA1AAC_CA1PC",
        "CA1BC_CA1PC", "CA1BCCCK_CA1PC", "CA1BisC_CA1PC", "CA1NG_CA1PC", "CA1OLM_CA1PC",
        "CA1TL_CA1PC", "LEC3_CA1AAC", "MEC3_CA1AAC", "CA3PC_CA1AAC", "CA1PC_CA1AAC",
        "CA1BC_CA1AAC", "CA1BCCCK_CA1AAC", "CA1BisC_CA1AAC", "CA1NG_CA1AAC", "CA1OLM_CA1AAC",
        "CA1TL_CA1AAC", "LEC3_CA1BC", "MEC3_CA1BC", "CA3PC_CA1BC", "CA1PC_CA1BC",
        "CA1BC_CA1BC", "CA1BCCCK_CA1BC", "CA1BisC_CA1BC", "CA1NG_CA1BC", "CA1OLM_CA1BC",
        "CA1TL_CA1BC", "LEC3_CA1BCCCK", "MEC3_CA1BCCCK", "CA3PC_CA1BCCCK", "CA1PC_CA1BCCCK",
        "CA1BC_CA1BCCCK", "CA1BCCCK_CA1BCCCK", "CA1BisC_CA1BCCCK", "CA1NG_CA1BCCCK", "CA1OLM_CA1BCCCK",
        "CA1TL_CA1BCCCK", "CA3PC_CA1BisC", "CA1PC_CA1BisC", "CA1BC_CA1BisC", "CA1BCCCK_CA1BisC",
        "CA1BisC_CA1BisC", "CA1TL_CA1BisC", "LEC3_CA1NG", "MEC3_CA1NG", "CA1NG_CA1NG",
        "CA1OLM_CA1NG", "CA3PC_CA1OLM", "CA1PC_CA1OLM", "CA1BisC_CA1OLM", "CA1TL_CA1OLM",
        "CA3PC_CA1TL", "CA1PC_CA1TL", "CA1BisC_CA1TL", "CA1TL_CA1TL",
};
const std::vector<hippomodel::EIRegistration> kCA1EI = {
        {"CA1_PC", {0,1,2,3}, {4,5,6,7,8,9,10}},
        {"CA1_AAC", {11,12,13,14}, {15,16,17,18,19,20}},
        {"CA1_BC", {21,22,23,24}, {25,26,27,28,29,30}},
        {"CA1_BCCCK", {31,32,33,34}, {35,36,37,38,39,40}},
        {"CA1_BisC", {41,42}, {43,44,45,46}},
        {"CA1_NG", {47,48}, {49,50}},
        {"CA1_OLM", {51,52}, {53,54}},
        {"CA1_TL", {55,56}, {57,58}},
};

// Groups created with EXCITATORY_NEURON in the <Region>ModelSetup.cpp files (a dry run cannot ask CARLsim).
const std::set<std::string> kExcitatory = {"EC_LEC", "EC_MEC", "EC_LEC3", "EC_MEC3", "DG_GC", "DG_MC", "CA3_PC", "CA1_PC"};

void expectConsistent(const std::vector<hippomodel::Connection>& connections,
                      const std::vector<hippomodel::ConnectivityGroup>& groups,
                      const std::map<std::string, float>& baseline,
                      const std::vector<std::string>& frozenOrder,
                      const std::vector<hippomodel::EIRegistration>& frozenEI) {
    EXPECT_EQ(hippomodel::connectionNames(connections), frozenOrder);
    std::set<std::string> groupNames;
    for (const auto& g : groups) groupNames.insert(g.name);
    for (const auto& c : connections) {
        EXPECT_TRUE(groupNames.count(c.pre_group)) << c.name << ": unknown pre group " << c.pre_group;
        EXPECT_TRUE(groupNames.count(c.post_group)) << c.name << ": unknown post group " << c.post_group;
        ASSERT_TRUE(baseline.count(c.name)) << c.name << " has no baseline weight";
        EXPECT_GT(baseline.at(c.name), 0.0f) << c.name;
    }
    EXPECT_NO_THROW(hippomodel::requireBaselineWeights("test", connections, baseline));

    auto typed = connections;
    for (auto& c : typed) {
        c.pre_type = kExcitatory.count(c.pre_group) ? hippomodel::Connection::PreType::Excitatory
                                                    : hippomodel::Connection::PreType::Inhibitory;
    }
    const auto ei = hippomodel::deriveEIRegistrations(typed);
    ASSERT_EQ(ei.size(), frozenEI.size());
    for (size_t i = 0; i < ei.size(); ++i) {
        EXPECT_EQ(ei[i].neuron_type, frozenEI[i].neuron_type);
        EXPECT_EQ(ei[i].exc_indices, frozenEI[i].exc_indices) << ei[i].neuron_type;
        EXPECT_EQ(ei[i].inh_indices, frozenEI[i].inh_indices) << ei[i].neuron_type;
    }
}

}  // namespace

TEST(Connections, DGMatchesTheFormerRegionSpec) {
    expectConsistent(hippomodel::DG::listDGConnections(), hippomodel::DG::dgConnectivityGroups(),
                     hippomodel::DG::DGBaselineWeights(), kDGOrder, kDGEI);
}

TEST(Connections, CA3MatchesTheFormerRegionSpec) {
    expectConsistent(hippomodel::CA3::listCA3Connections(), hippomodel::CA3::ca3ConnectivityGroups(),
                     hippomodel::CA3::CA3BaselineWeights(), kCA3Order, kCA3EI);
}

TEST(Connections, CA1MatchesTheFormerRegionSpec) {
    expectConsistent(hippomodel::CA1::listCA1Connections(), hippomodel::CA1::ca1ConnectivityGroups(),
                     hippomodel::CA1::CA1BaselineWeights(), kCA1Order, kCA1EI);
}

TEST(Connections, BaselineWeightsMustMatchTheConnections) {
    const auto connections = hippomodel::DG::listDGConnections();
    auto baseline = hippomodel::DG::DGBaselineWeights();
    EXPECT_NO_THROW(hippomodel::requireBaselineWeights("test", connections, baseline));
    auto missing = baseline;
    missing.erase("DGTML_DGTML");
    EXPECT_THROW(hippomodel::requireBaselineWeights("test", connections, missing), std::runtime_error);
    auto unknown = baseline;
    unknown["LEC_DGXX"] = 1.0f;
    EXPECT_THROW(hippomodel::requireBaselineWeights("test", connections, unknown), std::runtime_error);
}

// The scaling-factor text in each <Region>BaselineWeights.cpp holds one number per connection.
TEST(Connections, OptimizedScalingFactorTextHasOneNumberPerConnection) {
    auto count = [](const std::string& text) {
        size_t n = 0;
        for (size_t i = 0; i < text.size(); ++i)
            if ((text[i] >= '0' && text[i] <= '9') && (i == 0 || !(text[i - 1] >= '0' && text[i - 1] <= '9') && text[i - 1] != '.')) ++n;
        return n;
    };
    EXPECT_EQ(count(hippomodel::DG::DGOptimizedScalingFactors()), hippomodel::DG::listDGConnections().size());
    EXPECT_EQ(count(hippomodel::CA3::CA3OptimizedScalingFactors()), hippomodel::CA3::listCA3Connections().size());
    EXPECT_EQ(count(hippomodel::CA1::CA1OptimizedScalingFactors()), hippomodel::CA1::listCA1Connections().size());
}

// The recorder pairs connectionIDs with the sim.connect calls and rejects mistakes.
namespace {
void connectExample(hippomodel::ConnectionRecorder& sim, ConnectionGenerator* gen,
                    const std::map<std::string, int>& g, std::map<std::string, int>& connectionIDs, int variant) {
    if (variant == 0 || variant == 1 || variant == 2)
        connectionIDs["A_B"] = sim.connect(g.at("A"), g.at("B"), gen, 1.0, 0.0, false);
    if (variant == 0) connectionIDs["B_A"] = sim.connect(g.at("B"), g.at("A"), gen, 1.0, 0.0, false);
    if (variant == 1) sim.connect(g.at("B"), g.at("A"), gen, 1.0, 0.0, false);  // result not stored
    if (variant == 2) connectionIDs["A_B2"] = sim.connect(g.at("A"), g.at("B"), gen, 1.0, 0.0, false);  // same pair
    if (variant == 3) connectionIDs["A_C"] = sim.connect(g.at("A"), g.at("C"), gen, 1.0, 0.0, false);  // unknown group
}
}  // namespace

TEST(Connections, RecorderChecksTheConnectLines) {
    using hippomodel::listConnections;
    const std::vector<std::string> groups = {"A", "B"};
    auto run = [&](int variant) {
        return listConnections(groups, [variant](hippomodel::ConnectionRecorder& sim, ConnectionGenerator* gen,
                                                  const std::map<std::string, int>& g, std::map<std::string, int>& ids) {
            connectExample(sim, gen, g, ids, variant);
        }, "example");
    };
    const auto ok = run(0);
    ASSERT_EQ(ok.size(), 2u);
    EXPECT_EQ(ok[0].name, "A_B");
    EXPECT_EQ(ok[0].pre_group, "A");
    EXPECT_EQ(ok[0].post_group, "B");
    EXPECT_EQ(ok[1].name, "B_A");
    EXPECT_EQ(ok[0].pre_type, hippomodel::Connection::PreType::Unknown);
    for (int variant : {1, 2, 3}) EXPECT_THROW(run(variant), std::runtime_error) << variant;
}

TEST(Connections, EIRegistrationNeedsKnownGroupTypes) {
    EXPECT_THROW(hippomodel::deriveEIRegistrations(hippomodel::DG::listDGConnections()), std::runtime_error);
}
