// Input-length check: every input spike file must cover one evaluation (Run_Time + Measure_Time).

#include "TestHelpers.h"

#include "hippomodel/io/InputCoverage.h"

#include <gtest/gtest.h>

#include <cstdio>
#include <stdexcept>
#include <string>
#include <vector>

using namespace hippomodel::unittest;

namespace {

// A CARLsim spike file with the given (time ms, neuron) events.
std::string writeSpikeFile(const std::filesystem::path& path, const std::vector<std::pair<int, int>>& events) {
    std::FILE* f = std::fopen(path.c_str(), "wb");
    const int signature = 206661989, grid[3] = {10, 1, 1};
    const float version = 0.2f;
    std::fwrite(&signature, sizeof(int), 1, f);
    std::fwrite(&version, sizeof(float), 1, f);
    std::fwrite(grid, sizeof(int), 3, f);
    for (const auto& e : events) { std::fwrite(&e.first, sizeof(int), 1, f); std::fwrite(&e.second, sizeof(int), 1, f); }
    std::fclose(f);
    return path.string();
}

hippomodel::RuntimeConfig configWith(const std::string& file, int runS, int measureS) {
    hippomodel::RuntimeConfig cfg;
    cfg.selected_region = "DG";
    cfg.inputs.sources["EC_LEC"].file = file;
    cfg.evaluation_time.run_time_s = runS;
    cfg.evaluation_time.measure_time_s = measureS;
    return cfg;
}

}  // namespace

TEST(InputCoverage, LastSpikeTimeIsTheLargestTimestamp) {
    const auto dir = makeTempDir("coverage");
    // not sorted on purpose: the largest time must be found anywhere in the file
    const auto f = writeSpikeFile(dir / "a.dat", {{5, 1}, {34999, 2}, {100, 3}});
    EXPECT_EQ(hippomodel::lastSpikeTimeMs(f), 34999);
    EXPECT_EQ(hippomodel::lastSpikeTimeMs(writeSpikeFile(dir / "empty.dat", {})), -1);
    std::filesystem::remove_all(dir);
}

TEST(InputCoverage, LongEnoughInputPasses) {
    const auto dir = makeTempDir("coverage");
    const auto f = writeSpikeFile(dir / "a.dat", {{0, 0}, {34999, 1}});   // 35 s of input
    EXPECT_NO_THROW(hippomodel::requireInputCoverage(configWith(f, 25, 10)));
    EXPECT_NO_THROW(hippomodel::requireInputCoverage(configWith(f, 10, 25)));
    std::filesystem::remove_all(dir);
}

TEST(InputCoverage, ShortInputIsRejected) {
    const auto dir = makeTempDir("coverage");
    const auto f = writeSpikeFile(dir / "a.dat", {{0, 0}, {24999, 1}});   // 25 s of input
    EXPECT_THROW(hippomodel::requireInputCoverage(configWith(f, 25, 10)), std::runtime_error);
    EXPECT_THROW(hippomodel::requireInputCoverage(configWith((dir / "missing.dat").string(), 25, 10)), std::runtime_error);
    std::filesystem::remove_all(dir);
}

TEST(InputCoverage, RejectsInvalidNeuronAndTruncatedSpikeRecord) {
    const auto dir = makeTempDir("coverage");
    const auto file = writeSpikeFile(dir / "bad.dat", {{1000, 10}});
    EXPECT_THROW(hippomodel::lastSpikeTimeMs(file), std::runtime_error);
    std::filesystem::resize_file(file, 24);
    EXPECT_THROW(hippomodel::lastSpikeTimeMs(file), std::runtime_error);
    std::filesystem::resize_file(file, 12);
    EXPECT_THROW(hippomodel::spikeNeuronCount(file), std::runtime_error);
    std::filesystem::remove_all(dir);
}
