// From the project root (no CARLsim/GPU needed):
// g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Iinclude tests/network_scale_test.cpp src/config/RuntimeConfig.cpp src/optimizer/OptimizationLogger.cpp -o /tmp/network_scale_test
// /tmp/network_scale_test config/hippomodel_optimization.toml "$(mktemp -d)"
#include "hippomodel/config/RuntimeConfig.h"
#include "hippomodel/io/TrainingOutput.h"
#include "hippomodel/optimizer/EvaluationDataset.h"
#include "hippomodel/optimizer/OptimizationLogger.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
namespace fs = std::filesystem;
using hippomodel::RuntimeConfig;
int checks = 0;

void check(bool passed, const std::string& description) {
    if (!passed) throw std::runtime_error("FAILED: " + description);
    ++checks;
}

template <typename Action>
void expectError(Action action, const std::string& description) {
    try {
        action();
    } catch (const std::runtime_error& error) {
        check(std::string(error.what()).size() > 0, description + " has an error message");
        return;
    }
    throw std::runtime_error("FAILED: accepted " + description);
}

std::string readFile(const fs::path& path) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("Cannot read test file: " + path.string());
    return std::string(std::istreambuf_iterator<char>(input), {});
}

void writeFile(const fs::path& path, const std::string& text) {
    std::ofstream output;
    output.exceptions(std::ios::failbit | std::ios::badbit);
    output.open(path);
    output << text;
    output.close();
}

// Preserve the real configuration's loss/input settings while varying only the
// scale inputs. Remove optional dataset settings to isolate each fixture.
std::string withScale(const std::string& source, const std::string& region,
                      const std::string& filename, const std::string& rawSetting) {
    std::istringstream input(source);
    std::ostringstream output;
    std::string line;
    std::string section;
    bool found = false;
    while (std::getline(input, line)) {
        if (!line.empty() && line.front() == '[') {
            section = line;
            if (section == "[paths." + region + "]") {
                found = true;
                output << line << '\n' << "connectivity_h5 = \"" << filename << "\"\n";
                if (!rawSetting.empty()) output << "network_scale = " << rawSetting << '\n';
                continue;
            }
        }
        if (section == "[dataset]") continue;
        if (section == "[paths." + region + "]" &&
            (line.rfind("connectivity_h5", 0) == 0 || line.rfind("network_scale", 0) == 0)) continue;
        output << line << '\n';
    }
    if (!found) throw std::runtime_error("Missing test fixture paths section for " + region);
    return output.str();
}

struct Fixture {
    std::string base;
    fs::path root;
    int number = 0;

    RuntimeConfig load(const std::string& filename, const std::string& setting,
                       const std::string& region = "DG", const std::string& legacy = "") {
        const auto path = root / ("case_" + std::to_string(++number) + ".toml");
        auto source = withScale(base, region, filename, setting);
        if (!legacy.empty()) source += "\n[dataset]\nscale_denominator = " + legacy + "\n";
        writeFile(path, source);
        return hippomodel::runtimeConfigForRegion(hippomodel::loadRuntimeConfigFromFile(path.string()), region);
    }
};
}  // namespace

int main(int argc, char** argv) {
    try {
        if (argc != 3) throw std::runtime_error("Usage: network_scale_test CONFIG.toml EMPTY_TEST_DIRECTORY");
        const fs::path root = fs::absolute(argv[2]);
        if (fs::exists(root) && !fs::is_empty(root))
            throw std::runtime_error("Test directory must be empty: " + root.string());
        fs::create_directories(root);
        auto base = withScale(readFile(argv[1]), "DG", "CA1_ECscale2_data_divergence_scale300.h5", "\"auto\"");
        base = withScale(base, "CA3", "CA1EC_scale2_DGMC_scale5_data_divergence_scale10.h5", "\"auto\"");
        base = withScale(base, "CA1", "CA1EC_scale2_DGMC_scale5_data_divergence_scale10.h5", "\"auto\"");
        Fixture fixture{base, root};

        auto cfg = fixture.load("CA1_ECscale2_data_divergence_scale300.h5", "\"auto\"");
        check(cfg.network_scale_denominator == 300, "DG scale300 automatic resolution");
        cfg = hippomodel::runtimeConfigForRegion(cfg, "CA3");
        check(cfg.network_scale_denominator == 10, "switch DG to CA3");
        cfg = hippomodel::runtimeConfigForRegion(cfg, "CA1");
        check(cfg.network_scale_denominator == 10, "switch CA3 to CA1");
        cfg = hippomodel::runtimeConfigForRegion(cfg, "DG");
        check(cfg.network_scale_denominator == 300, "switch back to DG");

        const std::vector<std::pair<std::string, int>> automatic = {
            {"CA1_ECscale2_data_divergence_scale400.h5", 400},
            {"CA1_ECscale2_data_divergence_scale500.h5", 500},
            {"CA1EC_scale2_DGMC_scale5_data_divergence_scale10.h5", 10},
            {"scale400/CA1_ECscale2_data_divergence_scale500.h5", 500},
            {"scale500.hdf5", 500}, {"network_scale1.h5", 1}};
        for (const auto& item : automatic) {
            check(fixture.load(item.first, "\"auto\"").network_scale_denominator == item.second,
                  "automatic suffix " + item.first);
        }
        check(fixture.load("network_scale500.h5", "").network_scale_denominator == 500,
              "omitted network_scale defaults to automatic");
        for (const std::string setting : {"\"1/500\"", "500", "\"500\""}) {
            check(fixture.load("unlabelled.h5", setting).network_scale_denominator == 500,
                  "manual setting " + setting);
        }
        check(fixture.load("network_scale500.h5", "\"1/400\"").network_scale_denominator == 400,
              "manual fraction takes precedence over filename");

        for (const std::string filename : {"network.h5", "ECscale2.h5", "scale400/network.h5",
                "network_scale0.h5", "network_scale-500.h5", "network_scale500x.h5",
                "network_scale500_backup.h5", "network_scale999999999999999999999.h5"}) {
            expectError([&] { fixture.load(filename, "\"auto\""); }, "invalid automatic filename " + filename);
        }
        for (const std::string setting : {"\"\"", "\"AUTO\"", "\"2/500\"", "\"1/0\"", "\"1/-500\"",
                "\"1/500.5\"", "\"1/500x\"", "\"1/999999999999999999999\"", "0", "-500", "0.002",
                "auto", "1/500", "true"}) {
            expectError([&] { fixture.load("network_scale500.h5", setting); }, "invalid setting " + setting);
        }
        cfg = fixture.load("network_scale500.h5", "\"auto\"", "DG", "500");
        check(cfg.network_scale_denominator == 500, "matching legacy dataset scale");
        check(hippomodel::runtimeConfigForRegion(cfg, "CA3").network_scale_denominator == 10,
              "unused DG legacy scale does not override CA3");
        for (const std::string legacy : {"400", "0", "-500"}) {
            expectError([&] { fixture.load("network_scale500.h5", "\"auto\"", "DG", legacy); },
                        "conflicting or nonpositive legacy scale " + legacy);
        }

        for (const std::string region : {"DG", "CA3", "CA1"}) {
            for (int scale : {400, 500}) {
                cfg = fixture.load("network_scale" + std::to_string(scale) + ".h5", "\"auto\"", region);
                cfg.paths.output_dir = (root / (region + "_" + std::to_string(scale))).string();
                hippomodel::OptimizationLogger logger(cfg.paths.output_dir, region, cfg.network_scale_denominator);
                logger.reset();
                const std::string label = "scale" + std::to_string(scale);
                const std::vector<std::string> expected = {
                    "nelder_mead_output(" + region + "," + label + ").txt",
                    region + "_FR_and_Error(" + label + ").txt", region + "_Corr_and_Error(" + label + ").txt",
                    region + "_betaR_and_Error(" + label + ").txt", region + "_gammaR_and_Error(" + label + ").txt"};
                for (const auto& name : expected)
                    check(fs::is_regular_file(fs::path(cfg.paths.output_dir) / name), "logger filename " + name);
            }
        }
        for (int scale : {400, 500}) {
            cfg = fixture.load("network_scale" + std::to_string(scale) + ".h5", "\"auto\"");
            cfg.paths.output_dir = (root / "training").string();
            const auto expected = root / "training" / ("DG_training_scale" + std::to_string(scale));
            check(hippomodel::trainingOutputDirectory(cfg) == expected, "scale-specific training path");
            hippomodel::requireNewTrainingOutputDirectory(cfg);
            check(hippomodel::createTrainingOutputDirectory(cfg) == expected, "create training directory");
            writeFile(expected / "evaluations.csv", "existing training results\n");
            writeFile(root / "training" / "existing_log.txt", "existing optimization log\n");
            expectError([&] { hippomodel::requireNewTrainingOutputDirectory(cfg); }, "preflight existing directory");
            expectError([&] { hippomodel::createTrainingOutputDirectory(cfg); }, "repeated directory creation");
            check(readFile(expected / "evaluations.csv") == "existing training results\n", "existing CSV preserved");
            check(readFile(root / "training" / "existing_log.txt") == "existing optimization log\n", "preflight preserves files");
        }
        cfg.paths.output_dir = (root / "occupied").string();
        fs::create_directories(cfg.paths.output_dir);
        const auto occupied = hippomodel::trainingOutputDirectory(cfg);
        writeFile(occupied, "regular file\n");
        expectError([&] { hippomodel::requireNewTrainingOutputDirectory(cfg); }, "file at training path");
        fs::remove(occupied);
        fs::create_symlink(root / "absent_target", occupied);
        expectError([&] { hippomodel::requireNewTrainingOutputDirectory(cfg); }, "dangling symlink at training path");

        cfg = fixture.load("network_scale500.h5", "\"auto\"");
        cfg.dataset.directory = (root / "optional_dataset").string();
        {
            hippomodel::EvaluationDataset recorder(cfg, {"example"}, {0.1}, {2.0}, {{"example", 1.0f}});
        }
        check(readFile(root / "optional_dataset" / "metadata.json").find("\"scale_denominator\":500") != std::string::npos,
              "optional dataset metadata uses canonical scale without legacy override");
        std::cout << "PASS: " << checks << " network-scale, output-name, directory, and metadata checks.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
