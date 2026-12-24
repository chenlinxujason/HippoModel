// DGConnectionGenerator: weights, distance-dependent delays, the 1-20 ms delay limit and
// the seeded 0/+1 ms jitter of repeated synapses.

#include "hippomodel/io/ConnectivityData.h"
#include "hippomodel/network/DGConnectionGenerator.h"

#include <carlsim.h>
#include <gtest/gtest.h>

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace {

class DGConnectionGeneratorTest : public ::testing::Test {
protected:
    void SetUp() override {
        sim_ = std::make_unique<CARLsim>("unittest_connection_generator", CPU_MODE, SILENT, 0, 42);
        ec_ = sim_->createSpikeGeneratorGroup("EC_LEC", 2, EXCITATORY_NEURON);
        gc_ = sim_->createGroup("DG_GC", 3, EXCITATORY_NEURON);
        mc_ = sim_->createGroup("DG_MC", 2, EXCITATORY_NEURON);

        // Global ids: EC_LEC 0-1, DG_GC 2-4, DG_MC 5-6. Locations in mm.
        data_.id_offset = {{"EC_LEC", 0}, {"DG_GC", 2}, {"DG_MC", 5}};
        data_.loc_x = {{"EC_LEC", {0.0f, 0.0f}}, {"DG_GC", {-0.5f, 0.5f, 0.0f}}, {"DG_MC", {0.0f, 0.0f}}};
        data_.loc_y = {{"EC_LEC", {0.0f, 5.0f}}, {"DG_GC", {2.72f, 0.0f, 9.0f}}, {"DG_MC", {0.0f, 10.0f}}};
        // Divergence uses LOCAL ids. EC 0 -> GC 0 twice (a repeated synapse) and GC 1 once.
        data_.divergence["EC_LEC"]["DG_GC"] = {{0, {0, 0, 1}}, {1, {2}}};
        data_.divergence["DG_GC"]["DG_MC"] = {{2, {0}}};

        weights_["EC_LEC"]["DG_GC"] = 0.5f;
        weights_["DG_GC"]["DG_MC"] = 2.0f;
    }

    struct Synapse { float weight; float delay; bool connected; };
    Synapse connect(hippomodel::DG::DGConnectionGenerator& gen, int src, int i, int dest, int j) {
        Synapse s{0.0f, 0.0f, false};
        float maxWt = 0.0f;
        gen.connect(sim_.get(), src, i, dest, j, s.weight, maxWt, s.delay, s.connected);
        return s;
    }

    std::unique_ptr<CARLsim> sim_;
    int ec_ = -1, gc_ = -1, mc_ = -1;
    hippomodel::ConnectivityData data_;
    std::map<std::string, std::map<std::string, float>> weights_;
};

}  // namespace

TEST_F(DGConnectionGeneratorTest, WeightAndInfrapyramidalScaling) {
    hippomodel::DG::DGConnectionGenerator gen(data_, weights_, 1u);
    // GC 0 sits in the infrapyramidal blade (x <= 0): EC input is scaled by 1.19.
    EXPECT_FLOAT_EQ(connect(gen, ec_, 0, gc_, 0).weight, 0.5f * 1.19f);
    EXPECT_FLOAT_EQ(connect(gen, ec_, 0, gc_, 1).weight, 0.5f);
    EXPECT_FLOAT_EQ(connect(gen, gc_, 2, mc_, 0).weight, 2.0f);
    EXPECT_TRUE(connect(gen, ec_, 0, gc_, 1).connected);
}

TEST_F(DGConnectionGeneratorTest, DelayIsDistanceOverVelocity) {
    hippomodel::DG::DGConnectionGenerator gen(data_, weights_, 1u);
    // EC_LEC (0, 5) -> GC 2 (0, 9): 4 mm / 1.36 m/s = 2.94 ms -> 2 ms (not repeated)
    EXPECT_FLOAT_EQ(connect(gen, ec_, 1, gc_, 2).delay, 2.0f);
}

TEST_F(DGConnectionGeneratorTest, DelayIsLimitedToOneToTwentyMs) {
    hippomodel::DG::DGConnectionGenerator gen(data_, weights_, 1u);
    // 0.5 mm / 1.36 m/s = 0.37 ms -> raised to the CARLsim minimum of 1 ms
    EXPECT_FLOAT_EQ(connect(gen, ec_, 0, gc_, 1).delay, 1.0f);
    // GC (0, 9) -> MC (0, 0): 9 mm / 0.27 m/s = 33 ms -> capped at CARLsim's MAX_SYN_DELAY = 20 ms
    EXPECT_FLOAT_EQ(connect(gen, gc_, 2, mc_, 0).delay, 20.0f);
}

TEST_F(DGConnectionGeneratorTest, RepeatedSynapsesGetZeroOrOneMsJitter) {
    // EC 0 -> GC 0 appears twice: base delay 2.77 mm / 1.36 m/s = 2.03 ms -> 2 ms, plus 0 or 1 ms.
    std::set<float> seen;
    for (std::uint32_t seed = 1; seed <= 50; ++seed) {
        hippomodel::DG::DGConnectionGenerator gen(data_, weights_, seed);
        const float d = connect(gen, ec_, 0, gc_, 0).delay;
        EXPECT_TRUE(d == 2.0f || d == 3.0f) << "delay " << d;
        seen.insert(d);
    }
    EXPECT_EQ(seen.size(), 2u) << "jitter should produce both 0 and +1 ms over 50 seeds";
}

TEST_F(DGConnectionGeneratorTest, SameSeedGivesSameDelays) {
    hippomodel::DG::DGConnectionGenerator a(data_, weights_, 7u);
    hippomodel::DG::DGConnectionGenerator b(data_, weights_, 7u);
    for (int k = 0; k < 20; ++k)
        EXPECT_FLOAT_EQ(connect(a, ec_, 0, gc_, 0).delay, connect(b, ec_, 0, gc_, 0).delay);
}
