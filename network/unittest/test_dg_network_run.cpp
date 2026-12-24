// Integration test: build the DG network from the small example data and run evaluations
// with the same code as the optimizer (buildDGNetwork + DGEvaluator::objective), in CPU mode.
// Checks that every evaluation produces finite outputs and exactly one training-CSV row.

#include "TestHelpers.h"

#include "hippomodel/config/RuntimeConfig.h"
#include "hippomodel/loss/DGEvaluator.h"
#include "hippomodel/network/DGNetworkBuilder.h"
#include "hippomodel/region/DG/DGLoadConnectivity.h"

#include "make_example_DG_data.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>

using namespace hippomodel::unittest;

namespace {

std::vector<std::vector<std::string>> readCsv(const std::filesystem::path& path) {
    std::vector<std::vector<std::string>> rows;
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        std::vector<std::string> cells;
        std::stringstream ss(line);
        std::string cell;
        while (std::getline(ss, cell, ',')) cells.push_back(cell);
        rows.push_back(cells);
    }
    return rows;
}

}  // namespace

TEST(DGNetworkRun, EvaluationsAreFiniteAndEachIsRecorded) {
    const auto dir = makeTempDir("dg_network");
    ASSERT_EQ(hippomodel::examples::makeExampleDGData((dir / "data").string(), 42u), 0);
    const auto configPath = writeExampleConfig("optimize", dir / "data", dir / "run");
    auto cfg = hippomodel::runtimeConfigForRegion(hippomodel::loadRuntimeConfigFromFile(configPath.string()), "DG");
    ASSERT_EQ(cfg.simulation.mode, "CPU");
    const auto& groups = hippomodel::DG::dgConnectivityGroups();
    EXPECT_NO_THROW(hippomodel::requireMatchingInputSizes(cfg, groups));
    for (const auto& [name, input] : cfg.inputs.sources) {
        ASSERT_EQ(input.poisson_rate_hz, 2.0f);
        EXPECT_FALSE(std::filesystem::exists(dir / "data" / ("spk_" + name + ".dat")));
    }
    // Mixing a file and a Poisson group must still validate the file's grid.
    auto mixed = cfg;
    auto& lec = mixed.inputs.sources.at("EC_LEC");
    lec.poisson_rate_hz.reset();
    lec.file = (dir / "lec.dat").string();
    const auto writeGrid = [&](int count) {
        const int header[] = {0, 0, count, 1, 1};
        std::ofstream out(lec.file, std::ios::binary);
        out.write(reinterpret_cast<const char*>(header), sizeof(header));
    };
    writeGrid(460);
    EXPECT_NO_THROW(hippomodel::requireMatchingInputSizes(mixed, groups));
    writeGrid(660);
    EXPECT_THROW(hippomodel::requireMatchingInputSizes(mixed, groups), std::runtime_error);

    const auto names = hippomodel::connectionNames(hippomodel::DG::listDGConnections());
    const std::vector<double> x0(names.size(), 1.0);
    hippomodel::DG::DGEvaluator evaluator(hippomodel::DG::buildDGNetwork(cfg, x0));

    // Two evaluations: the baseline and one with every scaling factor at 0.8.
    const double loss0 = evaluator.objective(x0, false);
    const auto result0 = evaluator.lastResult();
    const double loss1 = evaluator.objective(std::vector<double>(x0.size(), 0.8), false);
    const auto result1 = evaluator.lastResult();

    for (const auto* result : {&result0, &result1}) {
        EXPECT_TRUE(std::isfinite(result->total_loss));
        EXPECT_GE(result->total_loss, 0.0);
        const auto& rates = result->ordered_firing_rate_errors;
        ASSERT_EQ(rates.size(), 9u);
        double expectedFR = 0;
        for (const auto& [name, target] : cfg.firing_rate_targets) {
            const double expected = std::abs(result->mean_firing_rates.at(name) - target) / target;
            EXPECT_NEAR(result->firing_rate_errors.at(name), expected, 1e-12) << name;
            expectedFR += expected;
        }
        const double corr = cfg.correlation.target_mean_abs_corr;
        const double beta = cfg.oscillation.target_beta;
        const double expectedCorr = std::abs(result->corr_mean_abs - corr) / corr;
        const double expectedOsc = std::abs(result->beta_ratio - beta) / beta;
        EXPECT_NEAR(result->corr_error, expectedCorr, 1e-12);
        EXPECT_NEAR(result->beta_error, expectedOsc, 1e-12);
        EXPECT_NEAR(result->total_loss, expectedFR + expectedCorr + expectedOsc, 1e-10);
        ASSERT_EQ(result->mean_firing_rates.size(), 9u);
        for (const auto& entry : result->mean_firing_rates) {
            EXPECT_TRUE(std::isfinite(entry.second)) << entry.first;
            EXPECT_GE(entry.second, 0.0) << entry.first;
        }
    }
    EXPECT_DOUBLE_EQ(result0.total_loss, loss0);
    EXPECT_DOUBLE_EQ(result1.total_loss, loss1);
    EXPECT_GT(result0.mean_firing_rates.at("DG_GC"), 0.0) << "granule cells should fire with the example input";

    // One CSV row per evaluation: weights (w_*) and features, in the optimizer's order.
    const auto csv = readCsv(dir / "run" / "optimize" / "DG_training_scale5000" / "evaluations.csv");
    ASSERT_EQ(csv.size(), 3u) << "header + 2 evaluations";
    const auto& header = csv[0];
    ASSERT_EQ(csv[1].size(), header.size()) << "row 1 width";
    ASSERT_EQ(csv[2].size(), header.size()) << "row 2 width";
    std::vector<std::string> weightColumns;
    for (const auto& h : header) if (h.rfind("w_", 0) == 0) weightColumns.push_back(h.substr(2));
    EXPECT_EQ(weightColumns, names);
    const auto col = [&](const std::string& name) {
        return static_cast<size_t>(std::find(header.begin(), header.end(), name) - header.begin());
    };
    ASSERT_LT(col("total_loss"), header.size());
    ASSERT_LT(col("w_LEC_DGGC"), header.size());
    EXPECT_NEAR(std::stod(csv[1][col("total_loss")]), loss0, 1e-9 * std::max(1.0, loss0));
    EXPECT_NEAR(std::stod(csv[2][col("total_loss")]), loss1, 1e-9 * std::max(1.0, loss1));
    EXPECT_DOUBLE_EQ(std::stod(csv[2][col("w_LEC_DGGC")]), 0.8);

    // metadata.csv holds the targets the SBI scripts read.
    const std::string meta = readText(dir / "run" / "optimize" / "DG_training_scale5000" / "metadata.csv");
    EXPECT_NE(meta.find("target_DG_GC"), std::string::npos);
    EXPECT_NE(meta.find("target_corr"), std::string::npos);

    std::filesystem::remove_all(dir);
}
