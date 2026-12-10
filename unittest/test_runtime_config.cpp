// TOML configuration loading, including the [simulation] mode option.

#include "TestHelpers.h"

#include "hippomodel/config/RuntimeConfig.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace hippomodel::unittest;

TEST(RuntimeConfig, LoadsTheExampleConfig) {
    const auto dir = makeTempDir("config");
    const auto path = writeExampleConfig("optimize", dir / "data", dir / "run");
    auto cfg = hippomodel::runtimeConfigForRegion(hippomodel::loadRuntimeConfigFromFile(path.string()), "DG");

    EXPECT_EQ(cfg.selected_region, "DG");
    EXPECT_EQ(cfg.network_scale_denominator, 5000);           // from the _scale5000 file name
    EXPECT_EQ(cfg.simulation.mode, "CPU");
    EXPECT_EQ(cfg.simulation.seed, 42);
    EXPECT_EQ(cfg.optimizer.max_iterations, 3);
    EXPECT_EQ(cfg.firing_rate_targets.size(), 9u);
    EXPECT_EQ(cfg.firing_rate_bounds.size(), 9u);
    for (const auto& entry : cfg.firing_rate_bounds)
        EXPECT_LT(entry.second.first, entry.second.second) << entry.first;
    EXPECT_EQ(cfg.inputs.sources.size(), 2u);
    std::filesystem::remove_all(dir);
}

TEST(RuntimeConfig, ModeDefaultsToGPU) {
    const auto dir = makeTempDir("config");
    const auto path = writeExampleConfig("optimize", dir / "data", dir / "run");
    std::string text = readText(path);
    replaceAll(text, "mode = \"CPU\"", "");
    writeText(path, text);
    const auto cfg = hippomodel::runtimeConfigForRegion(hippomodel::loadRuntimeConfigFromFile(path.string()), "DG");
    EXPECT_EQ(cfg.simulation.mode, "GPU");
    std::filesystem::remove_all(dir);
}

TEST(RuntimeConfig, InvalidModeIsRejected) {
    const auto dir = makeTempDir("config");
    const auto path = writeExampleConfig("optimize", dir / "data", dir / "run");
    std::string text = readText(path);
    replaceAll(text, "mode = \"CPU\"", "mode = \"TPU\"");
    writeText(path, text);
    EXPECT_THROW(hippomodel::runtimeConfigForRegion(hippomodel::loadRuntimeConfigFromFile(path.string()), "DG"),
                 std::runtime_error);
    std::filesystem::remove_all(dir);
}

TEST(RuntimeConfig, UnknownKeyIsRejected) {
    const auto dir = makeTempDir("config");
    const auto path = writeExampleConfig("optimize", dir / "data", dir / "run");
    writeText(path, readText(path) + "\n[simulation]\nnot_a_key = 1\n");
    EXPECT_THROW(hippomodel::loadRuntimeConfigFromFile(path.string()), std::runtime_error);
    std::filesystem::remove_all(dir);
}

// Run_Time and Measure_Time (seconds per evaluation) come from [loss.<Region>] and are required.
TEST(RuntimeConfig, EvaluationTimesAreReadPerRegion) {
    const auto dir = makeTempDir("config");
    const auto path = writeExampleConfig("optimize", dir / "data", dir / "run");
    const auto cfg = hippomodel::runtimeConfigForRegion(hippomodel::loadRuntimeConfigFromFile(path.string()), "DG");
    EXPECT_EQ(cfg.evaluation_time.run_time_s, 25);
    EXPECT_EQ(cfg.evaluation_time.measure_time_s, 10);
    std::filesystem::remove_all(dir);
}

// Each region reads its own Run_Time / Measure_Time (the shipped three-region optimization configuration).
// NOTE (2026-12-09): reads config/hippomodel_optimization.toml (hippomodel.example.toml was removed).
TEST(RuntimeConfig, EvaluationTimesAreIndependentPerRegion) {
    const auto dir = makeTempDir("config");
    std::string text = readText(sourceDir() / "config" / "hippomodel_optimization.toml");
    // Give each [loss.<Region>] section its own pair of values.
    const std::vector<std::pair<std::string, std::pair<int, int>>> regions = {
        {"DG", {11, 3}}, {"CA3", {12, 4}}, {"CA1", {13, 5}}};
    const auto replaceLine = [&](size_t from, const std::string& key, const std::string& line) {
        const size_t at = text.find("\n" + key + " = ", from);
        ASSERT_NE(at, std::string::npos) << key;
        const size_t end = text.find('\n', at + 1);
        text.replace(at + 1, end - at - 1, line);
    };
    for (const auto& r : regions) {
        const std::string header = "[loss." + r.first + "]";
        const size_t start = text.find(header);
        ASSERT_NE(start, std::string::npos) << header;
        replaceLine(start, "Run_Time", "Run_Time = " + std::to_string(r.second.first));
        replaceLine(start, "Measure_Time", "Measure_Time = " + std::to_string(r.second.second));
    }
    const auto path = dir / "three_regions.toml";
    writeText(path, text);
    for (const auto& r : regions) {
        const auto cfg = hippomodel::runtimeConfigForRegion(hippomodel::loadRuntimeConfigFromFile(path.string()), r.first);
        EXPECT_EQ(cfg.evaluation_time.run_time_s, r.second.first) << r.first;
        EXPECT_EQ(cfg.evaluation_time.measure_time_s, r.second.second) << r.first;
    }
    std::filesystem::remove_all(dir);
}

TEST(RuntimeConfig, MissingOrNonPositiveEvaluationTimeIsRejected) {
    for (const std::string& edit : {std::string("Run_Time = 0"), std::string("Measure_Time = -5"), std::string(""),
                                    std::string("Run_Time = 100001"), std::string("Measure_Time = 2000000000")}) {
        const auto dir = makeTempDir("config");
        const auto path = writeExampleConfig("optimize", dir / "data", dir / "run");
        std::string text = readText(path);
        if (edit.empty()) {
            replaceAll(text, "Measure_Time = 10", "");        // key missing
        } else if (edit.rfind("Run_Time", 0) == 0) {
            replaceAll(text, "Run_Time = 25", edit);
        } else {
            replaceAll(text, "Measure_Time = 10", edit);
        }
        writeText(path, text);
        EXPECT_THROW(hippomodel::runtimeConfigForRegion(hippomodel::loadRuntimeConfigFromFile(path.string()), "DG"),
                     std::runtime_error) << "edit: '" << edit << "'";
        std::filesystem::remove_all(dir);
    }
}

TEST(RuntimeConfig, OldAllCapsKeysAreRejected) {
    const auto dir = makeTempDir("config");
    const auto path = writeExampleConfig("optimize", dir / "data", dir / "run");
    std::string text = readText(path);
    replaceAll(text, "N_Slices = ", "N_SLICES = ");
    writeText(path, text);
    EXPECT_THROW(hippomodel::loadRuntimeConfigFromFile(path.string()), std::runtime_error);
    std::filesystem::remove_all(dir);
}

// NEW (2026-12-09): the two shipped files load for every region under their own command.
TEST(RuntimeConfig, ShippedConfigFilesLoad) {
    using namespace hippomodel;
    for (const std::string region : {"DG", "CA3", "CA1"}) {
        SCOPED_TRACE(region);
        const auto opt = runtimeConfigForRegion(
            loadRuntimeConfigFromFile((sourceDir() / "config" / "hippomodel_optimization.toml").string()), region);
        EXPECT_FALSE(opt.firing_rate_targets.empty());
        const auto run = runtimeConfigForRegion(
            loadRuntimeConfigFromFile((sourceDir() / "config" / "hippomodel_run.toml").string(), Workflow::Run),
            region, Workflow::Run);
        EXPECT_GT(run.run_only.run_time_s, 0);
        EXPECT_EQ(run.run_only.weights, "baseline");
        EXPECT_FALSE(run.run_only.recorded_groups.at(region).empty());
    }
}

// NEW (2026-12-09): firing-rate keys name their group by rule: <prefix><Region><Type> -> <Region>_<Type>.
TEST(RuntimeConfig, FiringRateKeysResolveByRule) {
    using namespace hippomodel;
    const auto cfg = runtimeConfigForRegion(
        loadRuntimeConfigFromFile((sourceDir() / "config" / "hippomodel_optimization.toml").string()), "CA3");
    EXPECT_EQ(cfg.firing_rate_targets.count("CA3_BisC"), 1u);
    EXPECT_EQ(cfg.firing_rate_bounds.count("CA3_MFA"), 1u);
    const auto dir = makeTempDir("config");
    const auto path = writeExampleConfig("optimize", dir / "data", dir / "run");
    const auto original = readText(path);
    for (const std::string bad : {"targetMeanXYZ = 1.0", "upperDG = 2.0", "lowerCA3PC = 1.0"}) {
        std::string text = original;
        replaceAll(text, "[loss.DG]\n", "[loss.DG]\n" + bad + "\n");
        writeText(path, text);
        EXPECT_THROW(loadRuntimeConfigFromFile(path.string()), std::runtime_error) << bad;
    }
    std::filesystem::remove_all(dir);
}

TEST(RuntimeConfig, RunDefaultsAndRegionalMonitors) {
    const auto dir = makeTempDir("run");
    const auto path = dir / "run.toml";
    writeText(path, "");
    auto config = hippomodel::loadRuntimeConfigFromFile(path.string(), hippomodel::Workflow::Run);
    EXPECT_EQ(config.run_only.run_time_s, 0);
    EXPECT_TRUE(config.run_only.recorded_groups.empty());

    writeText(path, "[run]\nrun_time = 3\nweights = \"optimized\"\n"
                    "[run.spike_monitor.DG]\nEC_LEC = \"DEFAULT\"\nDG_GC = \"NULL\"\n"
                    "[run.spike_monitor.CA3]\nEC_LEC = \"NULL\"\n");
    config = hippomodel::loadRuntimeConfigFromFile(path.string(), hippomodel::Workflow::Run);
    EXPECT_EQ(config.run_only.run_time_s, 3);
    EXPECT_EQ(config.run_only.weights, "optimized");
    EXPECT_EQ(config.run_only.recorded_groups.at("DG"), std::set<std::string>{"EC_LEC"});
    EXPECT_TRUE(config.run_only.recorded_groups.at("CA3").empty());
    // Every configured name is kept, NULL ones too, so the runner can reject misspellings.
    EXPECT_EQ(config.run_only.configured_groups.at("DG"), (std::set<std::string>{"EC_LEC", "DG_GC"}));
    EXPECT_EQ(config.run_only.configured_groups.at("CA3"), std::set<std::string>{"EC_LEC"});
    std::filesystem::remove_all(dir);
}

// NEW (2026-12-09): each command rejects the other command's settings and the old [run_only] tables.
TEST(RuntimeConfig, CommandsRejectEachOthersSettings) {
    using namespace hippomodel;
    const auto dir = makeTempDir("workflow");
    const auto path = writeExampleConfig("optimize", dir / "data", dir / "run");
    const auto original = readText(path);
    EXPECT_NO_THROW(runtimeConfigForRegion(loadRuntimeConfigFromFile(path.string()), "DG"));
    EXPECT_THROW(loadRuntimeConfigFromFile(path.string(), Workflow::Run), std::runtime_error);

    for (const auto* settings : {"[run]\nrun_time = 2", "[run.spike_monitor.DG]\nDG_GC = \"DEFAULT\"",
                                 "[run_only]\nrun_time = 2"}) {
        SCOPED_TRACE(settings);
        writeText(path, original + "\n" + settings);
        EXPECT_THROW(loadRuntimeConfigFromFile(path.string(), Workflow::Optimize), std::runtime_error);
    }
    std::filesystem::remove_all(dir);
}

TEST(RuntimeConfig, RunRejectsInvalidSettings) {
    const auto dir = makeTempDir("run");
    const auto path = dir / "run.toml";
    for (const auto* text : {"[run]\nrun_time = 0", "[run]\nrun_time = 100001", "[run]\nrun_time = 1.5",
                             "[run]\nunknown = true", "[run.spike_monitor.X]", "[run.monitor.DG]",
                             "[run.spike_monitor.DG]\nDG_GC = \"yes\"", "[run]\nrun_time = 2\nrun_time = 3",
                             "[run_only]\nrun_time = 2", "[paths.DG]\noutput_dir = \".\"",
                             "[paths.DG]\ntarget_psd_file = \"x\"", "[run]\nweights = \"best\"", "[optimizer]\nmax_iterations = 3",
                             "[loss.DG]\nRun_Time = 2", "[dataset]\ndirectory = \"x\"", "[paths.XY]"}) {
        writeText(path, text);
        EXPECT_THROW(hippomodel::loadRuntimeConfigFromFile(path.string(), hippomodel::Workflow::Run),
                     std::runtime_error) << text;
    }
    std::filesystem::remove_all(dir);
}
