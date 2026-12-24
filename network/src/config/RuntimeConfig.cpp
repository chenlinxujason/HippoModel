#include "hippomodel/config/RuntimeConfig.h"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <vector>

namespace hippomodel {
namespace {

std::string trim(std::string value) {
    auto notSpace = [](unsigned char ch) { return !std::isspace(ch); };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), notSpace));
    value.erase(std::find_if(value.rbegin(), value.rend(), notSpace).base(), value.end());
    return value;
}

std::string stripInlineComment(const std::string& line) {
    bool inString = false;
    std::string out;
    for (char c : line) {
        if (c == '"') inString = !inString;
        if (!inString && c == '#') break;
        out.push_back(c);
    }
    return out;
}

std::string unquote(std::string value) {
    value = trim(value);
    if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
        return value.substr(1, value.size() - 2);
    }
    return value;
}

double parseDouble(const std::string& value) {
    try {
        size_t pos = 0;
        const std::string clean = trim(value);
        const double result = std::stod(clean, &pos);
        if (pos != clean.size()) throw std::runtime_error("");
        return result;
    } catch (...) {
        throw std::runtime_error("Invalid numeric value: " + value);
    }
}

int parseInt(const std::string& value) {
    try {
        size_t pos = 0;
        const std::string clean = trim(value);
        const int result = std::stoi(clean, &pos);
        if (pos != clean.size()) throw std::runtime_error("");
        return result;
    } catch (...) {
        throw std::runtime_error("Invalid integer value: " + value);
    }
}

int parseScaleDenominator(const std::string& value, const std::string& setting) {
    const bool digitsOnly = !value.empty() &&
        std::all_of(value.begin(), value.end(), [](char ch) {
            return ch >= '0' && ch <= '9';
        });
    int denominator = 0;
    if (digitsOnly) {
        const auto parsed = std::from_chars(
            value.data(), value.data() + value.size(), denominator);
        if (parsed.ec == std::errc{} && parsed.ptr == value.data() + value.size() &&
            denominator > 0) {
            return denominator;
        }
    }
    throw std::runtime_error(
        setting + ": invalid scale denominator '" + value +
        "'; expected a positive decimal integer no larger than " +
        std::to_string(std::numeric_limits<int>::max()) + ".");
}

std::string parseNetworkScaleSetting(const std::string& value, const std::string& setting) {
    const bool quoted = value.size() >= 2 && value.front() == '"' && value.back() == '"';
    const std::string text = quoted ? value.substr(1, value.size() - 2) : value;
    if (quoted && text == "auto") return text;
    if (quoted && text.rfind("1/", 0) == 0) {
        parseScaleDenominator(text.substr(2), setting);
        return text;
    }
    // Bare integers are valid TOML. Fractions and "auto" must be quoted strings.
    try {
        parseScaleDenominator(text, setting);
        return text;
    } catch (const std::runtime_error&) {
        throw std::runtime_error(
            setting + ": invalid value '" + value +
            "'; use \"auto\", \"1/500\", or a positive integer such as 500.");
    }
}

int resolveNetworkScaleDenominator(const RuntimePaths& paths, const std::string& region) {
    const std::string setting = "[paths." + region + "].network_scale";
    if (paths.connectivity_h5.empty()) {
        throw std::runtime_error("connectivity_h5 is required for region " + region);
    }
    if (paths.network_scale != "auto") {
        const std::string denominator = paths.network_scale.rfind("1/", 0) == 0
            ? paths.network_scale.substr(2) : paths.network_scale;
        return parseScaleDenominator(denominator, setting);
    }

    // Use only the basename's final scale token. Earlier ECscale2 / DGMC_scale5
    // tokens and scale-like parent directory names are not network-size labels.
    const auto filename = std::filesystem::path(paths.connectivity_h5).filename();
    const std::string stem = filename.stem().string();
    const auto position = stem.rfind("scale");
    const bool standalone = position != std::string::npos &&
        (position == 0 || stem[position - 1] == '_');
    if (!standalone) {
        throw std::runtime_error(
            "Cannot infer " + setting + " from connectivity_h5 '" + paths.connectivity_h5 +
            "': the filename must end in _scaleN (or be scaleN) before its extension. "
            "Set network_scale = \"1/N\" explicitly for other filenames.");
    }
    return parseScaleDenominator(
        stem.substr(position + 5), setting + " inferred from '" + filename.string() +
        "' (automatic mode requires a final _scaleN suffix)");
}

std::vector<std::string> splitDot(const std::string& value) {
    std::vector<std::string> parts;
    std::string part;
    std::istringstream input(value);
    while (std::getline(input, part, '.')) parts.push_back(part);
    return parts;
}

// NEW (2026-12-09): firing-rate keys name the group by rule instead of a fixed table, so a new
// neuron type needs no change here. In [loss.<Region>], targetMean<Region><Type>, lower<Region><Type>
// and upper<Region><Type> refer to the group <Region>_<Type>, e.g. targetMeanDGGC -> DG_GC,
// upperCA3BisC -> CA3_BisC. The optimizer checks later that the group exists in the network.
std::string groupFromLossKey(const std::string& region, const std::string& key, const std::string& token) {
    if (token.size() <= region.size() || token.compare(0, region.size(), region) != 0) {
        throw std::runtime_error("[loss." + region + "]." + key + ": expected the group name after the prefix, "
                                 "written as " + region + "<Type> for group " + region + "_<Type> (e.g. " +
                                 key.substr(0, key.size() - token.size()) + region + "PC)");
    }
    return region + "_" + token.substr(region.size());
}

const std::set<std::string>& knownRegions() {
    static const std::set<std::string> regions = {"DG", "CA3", "CA1"};
    return regions;
}

void requireKnownRegion(const std::string& region, const std::string& section) {
    if (!knownRegions().count(region)) {
        throw std::runtime_error("Unknown region in [" + section + "]: " + region + " (use DG, CA3 or CA1)");
    }
}

void validateSimulationParameters(const RuntimeConfig& cfg) {
    if (cfg.simulation.seed < 0 || cfg.simulation.num_gpus <= 0 || cfg.simulation.integration_step <= 0) {
        throw std::runtime_error("Invalid simulation settings");
    }
}

void validateSimulationMode(const RuntimeConfig& cfg) {
    // NEW (2026-12-06, simulation mode option): reject misspelled modes before building the network.
    if (cfg.simulation.mode != "GPU" && cfg.simulation.mode != "CPU") {
        throw std::runtime_error("[simulation] mode must be \"GPU\" or \"CPU\", got: " + cfg.simulation.mode);
    }
}


void assignLossValue(RegionLossConfig& loss, const std::string& region, const std::string& key, const std::string& value) {
    if (key.rfind("targetMean", 0) == 0) {
        loss.firing_rate_targets[groupFromLossKey(region, key, key.substr(10))] = parseDouble(value);
        return;
    }

    if (key.rfind("lower", 0) == 0 || key.rfind("upper", 0) == 0) {
        const bool isLower = key.rfind("lower", 0) == 0;
        auto& bounds = loss.firing_rate_bounds[groupFromLossKey(region, key, key.substr(5))];
        if (isLower) bounds.first = parseDouble(value);
        else bounds.second = parseDouble(value);
        return;
    }

    // NOTE (2026-12-06, Title_Case keys): former ALL-CAPS loss keys now use Title_Case. The parser rejects
    // the old spellings. Each commented comparison below gives the spelling to migrate.
    // NEW: Run_Time and Measure_Time (seconds per evaluation, see EvaluationTimeConfig).
    if (key == "Run_Time") {
        loss.evaluation_time.run_time_s = parseInt(value);
        return;
    }
    if (key == "Measure_Time") {
        loss.evaluation_time.measure_time_s = parseInt(value);
        return;
    }
    if (key == "targetGCcorr" || key == "targetCA3PCcorr" || key == "targetCA1PCcorr") {
        loss.correlation.target_mean_abs_corr = parseDouble(value);
    // } else if (key == "DV_YMIN_MM") {  // OLD key name (2026-12-06), see NOTE above
    } else if (key == "DV_Ymin_Mm") {
        loss.correlation.dv_ymin_mm = parseDouble(value);
    // } else if (key == "DV_YMAX_MM") {  // OLD key name (2026-12-06), see NOTE above
    } else if (key == "DV_Ymax_Mm") {
        loss.correlation.dv_ymax_mm = parseDouble(value);
    // } else if (key == "N_SLICES") {  // OLD key name (2026-12-06), see NOTE above
    } else if (key == "N_Slices") {
        loss.correlation.n_slices = parseInt(value);
    // } else if (key == "BIN_MS") {  // OLD key name (2026-12-06), see NOTE above
    } else if (key == "Bin_Ms") {
        loss.correlation.bin_ms = parseInt(value);
    } else if (key == "nShuffle") {
        loss.correlation.n_shuffle = parseInt(value);
    } else if (key == "targetGCTheta" || key == "targetCA3PCTheta" || key == "targetCA1PCTheta") {
        loss.oscillation.target_theta = parseDouble(value);
    } else if (key == "targetGCBeta" || key == "targetCA3PCBeta" || key == "targetCA1PCBeta") {
        loss.oscillation.target_beta = parseDouble(value);
    } else if (key == "targetGCGamma" || key == "targetCA3PCGamma" || key == "targetCA1PCGamma") {
        loss.oscillation.target_gamma = parseDouble(value);
    } else if (key == "targetGCTwoHz" || key == "targetCA3PCTwoHz" || key == "targetCA1PCTwoHz") {
        loss.oscillation.target_two_hz = parseDouble(value);
    // } else if (key == "THETA_F1") {  // OLD key name (2026-12-06), see NOTE above
    } else if (key == "Theta_F1") {
        loss.oscillation.theta_f1_hz = parseDouble(value);
    // } else if (key == "THETA_F2") {  // OLD key name (2026-12-06), see NOTE above
    } else if (key == "Theta_F2") {
        loss.oscillation.theta_f2_hz = parseDouble(value);
    // } else if (key == "BETA_F1") {  // OLD key name (2026-12-06), see NOTE above
    } else if (key == "Beta_F1") {
        loss.oscillation.beta_f1_hz = parseDouble(value);
    // } else if (key == "BETA_F2") {  // OLD key name (2026-12-06), see NOTE above
    } else if (key == "Beta_F2") {
        loss.oscillation.beta_f2_hz = parseDouble(value);
    // } else if (key == "GAMMA_F1") {  // OLD key name (2026-12-06), see NOTE above
    } else if (key == "Gamma_F1") {
        loss.oscillation.gamma_f1_hz = parseDouble(value);
    // } else if (key == "GAMMA_F2") {  // OLD key name (2026-12-06), see NOTE above
    } else if (key == "Gamma_F2") {
        loss.oscillation.gamma_f2_hz = parseDouble(value);
    // } else if (key == "REF_F1") {  // OLD key name (2026-12-06), see NOTE above
    } else if (key == "Ref_F1") {
        loss.oscillation.ref_f1_hz = parseDouble(value);
    // } else if (key == "REF_F2") {  // OLD key name (2026-12-06), see NOTE above
    } else if (key == "Ref_F2") {
        loss.oscillation.ref_f2_hz = parseDouble(value);
    // } else if (key == "LOW_F1") {  // OLD key name (2026-12-06), see NOTE above
    } else if (key == "Low_F1") {
        loss.oscillation.low_f1_hz = parseDouble(value);
    // } else if (key == "LOW_F2") {  // OLD key name (2026-12-06), see NOTE above
    } else if (key == "Low_F2") {
        loss.oscillation.low_f2_hz = parseDouble(value);
    // } else if (key == "WEIGHT_LOW_FREQ") {  // OLD key name (2026-12-06), see NOTE above
    } else if (key == "Weight_Low_Freq") {
        loss.oscillation.weight_low_freq = parseDouble(value);
    // } else if (key == "WEIGHT_THETA") {  // OLD key name (2026-12-06), see NOTE above
    } else if (key == "Weight_Theta") {
        loss.oscillation.weight_theta = parseDouble(value);
    // } else if (key == "WEIGHT_GAMMA") {  // OLD key name (2026-12-06), see NOTE above
    } else if (key == "Weight_Gamma") {
        loss.oscillation.weight_gamma = parseDouble(value);
    // } else if (key == "WEIGHT_DEFAULT") {  // OLD key name (2026-12-06), see NOTE above
    } else if (key == "Weight_Default") {
        loss.oscillation.weight_default = parseDouble(value);
    } else {
        throw std::runtime_error("Unknown key in loss section: " + key);
    }
}

}  // namespace

// NOTE (2026-12-09): One file per workflow. hippomodel_optimize_<Region> reads
// config/hippomodel_optimization.toml and hippomodel_run_<Region> reads config/hippomodel_run.toml.
// Each command rejects the other command's sections, so a wrong --config fails with a clear message.
// The run settings moved from [run_only] / [run_only.spike_monitor.<Region>] to [run] /
// [run.spike_monitor.<Region>].
RuntimeConfig loadRuntimeConfigFromFile(const std::string& config_path, Workflow workflow) {
    std::ifstream input(config_path);
    if (!input.is_open()) {
        throw std::runtime_error("Unable to open configuration file: " + config_path);
    }

    const bool run = workflow == Workflow::Run;
    const std::string thisFile = run ? "hippomodel_run.toml" : "hippomodel_optimization.toml";
    const std::string otherFile = run ? "hippomodel_optimization.toml" : "hippomodel_run.toml";
    const auto belongsElsewhere = [&](const std::string& what) {
        return std::runtime_error(config_path + ": " + what + " is not used by this command; it belongs in " +
                                  otherFile + " (this command reads a file like " + thisFile + ")");
    };

    RuntimeConfig cfg;
    cfg.source_config_path = config_path;
    std::string section;
    std::string line;
    int lineNumber = 0;
    std::set<std::string> seenSections;
    std::set<std::string> seenKeys;

    while (std::getline(input, line)) {
        ++lineNumber;
        line = trim(stripInlineComment(line));
        if (line.empty()) continue;

        if (line.front() == '[' && line.back() == ']') {
            section = trim(line.substr(1, line.size() - 2));
            if (!seenSections.insert(section).second) {
                throw std::runtime_error("Section [" + section + "] appears twice in " + config_path);
            }
            const auto fields = splitDot(section);
            const std::string head = fields.empty() ? "" : fields[0];
            if (head == "run_only") {
                throw std::runtime_error("[" + section + "] was renamed: use [run] and [run.spike_monitor.<Region>] "
                                         "in hippomodel_run.toml");
            }
            if (head == "run") {
                if (!run) throw belongsElsewhere("[" + section + "]");
                if (section != "run" &&
                    (fields.size() != 3 || fields[1] != "spike_monitor" || section.back() == '.')) {
                    throw std::runtime_error("Unknown run section: [" + section + "]");
                }
                if (fields.size() == 3) requireKnownRegion(fields[2], section);
            } else if (head == "optimizer" || head == "loss" || head == "dataset") {
                if (run) throw belongsElsewhere("[" + section + "]");
                if (head == "loss" && fields.size() == 2) requireKnownRegion(fields[1], section);
            } else if ((head == "paths" && fields.size() == 2) || (head == "inputs" && fields.size() == 3)) {
                requireKnownRegion(fields[1], section);
            }
            continue;
        }

        const size_t equals = line.find('=');
        if (equals == std::string::npos) {
            throw std::runtime_error("Invalid TOML assignment at line " + std::to_string(lineNumber));
        }

        const std::string key = trim(line.substr(0, equals));
        const std::string value = trim(line.substr(equals + 1));
        const auto parts = splitDot(section);
        if (!seenKeys.insert(section + "\n" + key).second) {
            throw std::runtime_error("[" + section + "]." + key + " is set twice in " + config_path);
        }

        if (parts.size() == 2 && parts[0] == "paths") {
            RuntimePaths& paths = cfg.region_paths[parts[1]];
            if (key == "connectivity_h5") paths.connectivity_h5 = unquote(value);
            else if (key == "weights_file") {
                if (!run) throw belongsElsewhere("[" + section + "].weights_file");
                paths.weights_file = unquote(value);
                if (trim(paths.weights_file).empty())
                    throw std::runtime_error("[" + section + "].weights_file cannot be empty");
            }
            else if (key == "network_scale") {
                paths.network_scale = parseNetworkScaleSetting(value, "[" + section + "].network_scale");
            }
            else if (run && (key == "output_dir" || key == "target_psd_file")) {
                throw belongsElsewhere("[" + section + "]." + key);
            }
            else if (key == "output_dir") paths.output_dir = unquote(value);
            else if (key == "target_psd_file") paths.target_psd_file = unquote(value);
            else throw std::runtime_error("Unknown key in [" + section + "]: " + key);
        } else if (parts.size() == 3 && parts[0] == "inputs") {
            auto& input = cfg.region_inputs[parts[1]].sources[parts[2]];
            if (!input.file.empty() || input.poisson_rate_hz)
                throw std::runtime_error("Specify exactly one input source in [" + section + "]");
            if (key == "file") {
                input.file = unquote(value);
                if (input.file.empty()) throw std::runtime_error("Empty file path in [" + section + "]");
            } else if (key == "poisson_rate_hz" && parts[1] == "DG" &&
                       (parts[2] == "EC_LEC" || parts[2] == "EC_MEC")) {
                const double hz = parseDouble(value);
                if (!std::isfinite(hz) || hz < 0 || hz > 1000)
                    throw std::runtime_error("[" + section + "].poisson_rate_hz must be in [0, 1000] Hz");
                input.poisson_rate_hz = static_cast<float>(hz);
            } else {
                throw std::runtime_error("Unsupported input key in [" + section + "]: " + key);
            }
        } else if (section == "run") {
            if (key == "run_time") {
                cfg.run_only.run_time_s = parseInt(value);
                if (cfg.run_only.run_time_s < 1 || cfg.run_only.run_time_s > 100000)
                    throw std::runtime_error("[run].run_time must be from 1 to 100000 seconds");
            } else if (key == "weights") {
                cfg.run_only.weights = unquote(value);
                if (cfg.run_only.weights != "baseline" && cfg.run_only.weights != "optimized" &&
                    cfg.run_only.weights != "compiled")
                    throw std::runtime_error("[run].weights must be \"baseline\", \"optimized\" or \"compiled\", not " + value);
            } else {
                throw std::runtime_error("Unknown key in [run]: " + key);
            }
        } else if (parts.size() == 3 && parts[0] == "run") {
            // The group names are checked against the network's groups when the run starts.
            cfg.run_only.configured_groups[parts[2]].insert(key);
            auto& recorded = cfg.run_only.recorded_groups[parts[2]];
            if (value == "\"DEFAULT\"") recorded.insert(key);
            else if (value == "\"NULL\"") recorded.erase(key);
            else throw std::runtime_error("[" + section + "]." + key + " must be \"DEFAULT\" or \"NULL\"");
        } else if (section == "dataset") {
            if (key == "directory") cfg.dataset.directory = unquote(value);
            else if (key == "scale_denominator") {
                cfg.dataset.scale_denominator = parseScaleDenominator(value, "[dataset].scale_denominator");
            }
            else if (key == "weights_file") cfg.dataset.weights_file = unquote(value);
            else throw std::runtime_error("Unknown key in [dataset]: " + key);
        } else if (section == "simulation") {
            if (key == "seed") cfg.simulation.seed = parseInt(value);
            else if (key == "num_gpus") cfg.simulation.num_gpus = parseInt(value);
            else if (key == "integration_step") cfg.simulation.integration_step = parseInt(value);
            else if (key == "mode") cfg.simulation.mode = unquote(value);  // NEW (2026-12-06): read the backend from [simulation]
            else throw std::runtime_error("Unknown key in [simulation]: " + key);
        } else if (section == "optimizer") {
            if (key == "max_iterations") cfg.optimizer.max_iterations = parseInt(value);
            else if (key == "tolerance") cfg.optimizer.tolerance = parseDouble(value);
            else if (key == "rebuild_simplex_trigger") {
                const std::string text = unquote(value);
                if (text == "ON" || text == "on" || text == "On") cfg.optimizer.rebuild_simplex_trigger = true;
                else if (text == "OFF" || text == "off" || text == "Off") cfg.optimizer.rebuild_simplex_trigger = false;
                else throw std::runtime_error("[optimizer] rebuild_simplex_trigger must be \"ON\" or \"OFF\", not " + value);
            }
            else if (key == "rebuild_improvement_below_percent") cfg.optimizer.rebuild_improvement_below_percent_text = value;
            else if (key == "rebuild_K_iterations") cfg.optimizer.rebuild_K_iterations_text = value;
            else if (key == "rebuild_jitter_sigma") cfg.optimizer.rebuild_jitter_sigma_text = value;
            else throw std::runtime_error("Unknown key in [optimizer]: " + key);
        } else if (parts.size() == 2 && parts[0] == "loss") {
            assignLossValue(cfg.region_loss[parts[1]], parts[1], key, value);
        } else {
            throw std::runtime_error("Unknown or unsupported TOML section: [" + section + "]");
        }
    }

    return cfg;
}

// Rebuild-simplex trigger: the three settings are read from their TOML text only when rebuild_simplex_trigger is ON
// (defaults 1.0, 12 and 0.3); with OFF they are not read, whatever they contain.
static void resolveRebuildSettings(OptimizerConfig& optimizer) {
    if (!optimizer.rebuild_simplex_trigger) return;
    // Parse errors name the setting, e.g. "[optimizer] rebuild_K_iterations: Invalid integer value: 2.5".
    const auto named = [](const char* key, auto parse) {
        try {
            return parse();
        } catch (const std::exception& error) {
            throw std::runtime_error(std::string("[optimizer] ") + key + ": " + error.what());
        }
    };
    if (optimizer.rebuild_improvement_below_percent_text)
        optimizer.rebuild_improvement_below_percent = named("rebuild_improvement_below_percent",
            [&] { return parseDouble(*optimizer.rebuild_improvement_below_percent_text); });
    if (optimizer.rebuild_K_iterations_text)
        optimizer.rebuild_K_iterations = named("rebuild_K_iterations",
            [&] { return parseInt(*optimizer.rebuild_K_iterations_text); });
    if (optimizer.rebuild_jitter_sigma_text)
        optimizer.rebuild_jitter_sigma = named("rebuild_jitter_sigma",
            [&] { return parseDouble(*optimizer.rebuild_jitter_sigma_text); });
}

RuntimeConfig runtimeConfigForRegion(RuntimeConfig cfg, const std::string& region_name, Workflow workflow) {
    cfg.selected_region = region_name;

    const auto pathsIt = cfg.region_paths.find(region_name);
    if (pathsIt == cfg.region_paths.end()) {
        throw std::runtime_error("Missing [paths." + region_name + "] section");
    }
    cfg.paths = pathsIt->second;
    cfg.network_scale_denominator = resolveNetworkScaleDenominator(cfg.paths, region_name);

    const auto inputsIt = cfg.region_inputs.find(region_name);
    if (inputsIt == cfg.region_inputs.end()) {
        throw std::runtime_error("Missing [inputs." + region_name + ".<group>] sections");
    }
    cfg.inputs = inputsIt->second;

    // NOTE (2026-12-07): Run-only uses the network and simulation settings.
    // NOTE (2026-12-07): Select validation from the executable.
    // if (cfg.run_only.enabled) {
    if (workflow == Workflow::Run) {
        validateRuntimeConfig(cfg, workflow);
        return cfg;
    }

    const auto lossIt = cfg.region_loss.find(region_name);
    if (lossIt == cfg.region_loss.end()) {
        throw std::runtime_error("Missing [loss." + region_name + "] section");
    }
    cfg.firing_rate_targets = lossIt->second.firing_rate_targets;
    cfg.firing_rate_bounds = lossIt->second.firing_rate_bounds;
    cfg.correlation = lossIt->second.correlation;
    cfg.oscillation = lossIt->second.oscillation;
    cfg.evaluation_time = lossIt->second.evaluation_time;  // NEW (2026-12-06, evaluation time)

    resolveRebuildSettings(cfg.optimizer);
    validateRuntimeConfig(cfg, workflow);
    return cfg;
}

void validateRuntimeConfig(const RuntimeConfig& cfg, Workflow workflow) {
    if (cfg.network_scale_denominator <= 0) {
        throw std::runtime_error("Network scale must be resolved to a positive denominator before use.");
    }
    // NOTE (2026-12-07): Select validation from the executable.
    // if (cfg.run_only.enabled) {
    if (workflow == Workflow::Run) {
        if (cfg.run_only.run_time_s <= 0)
            throw std::runtime_error("Fixed-weight runs require [run].run_time in seconds");
        if (cfg.run_only.weights.empty())
            throw std::runtime_error("Fixed-weight runs require [run].weights (baseline, optimized or compiled)");
        if (cfg.run_only.weights == "optimized" && cfg.paths.weights_file.empty())
            throw std::runtime_error("Optimized runs require [paths." + cfg.selected_region +
                                     "].weights_file pointing to the optimizer's best scaling factors");
        validateSimulationParameters(cfg);
        validateSimulationMode(cfg);
        return;
    }
    if (cfg.dataset.scale_denominator < 0) {
        throw std::runtime_error("Legacy dataset scale_denominator must be positive when specified.");
    }
    if (cfg.selected_region == "DG" && cfg.dataset.scale_denominator > 0 &&
        cfg.dataset.scale_denominator != cfg.network_scale_denominator) {
        throw std::runtime_error(
            "[dataset].scale_denominator (" + std::to_string(cfg.dataset.scale_denominator) +
            ") conflicts with the resolved DG network scale 1/" +
            std::to_string(cfg.network_scale_denominator) +
            ". Remove the legacy dataset scale_denominator entry and use "
            "[paths.DG].network_scale as the single scale setting.");
    }
    if (!cfg.dataset.weights_file.empty() && cfg.dataset.directory.empty()) {
        throw std::runtime_error("Dataset weights_file requires directory.");
    }
    if ((!cfg.dataset.directory.empty() || !cfg.dataset.weights_file.empty()) && cfg.selected_region != "DG") {
        throw std::runtime_error("Dataset recording/evaluation is currently implemented for DG only.");
    }
    if (cfg.paths.connectivity_h5.empty()) {
        throw std::runtime_error("connectivity_h5 is required for region " + cfg.selected_region);
    }
    if (cfg.paths.output_dir.empty()) {
        throw std::runtime_error("output_dir is required for region " + cfg.selected_region);
    }
    if (cfg.paths.target_psd_file.empty()) {
        throw std::runtime_error("target_psd_file is required for region " + cfg.selected_region);
    }
    if (cfg.firing_rate_targets.empty() || cfg.firing_rate_bounds.empty()) {
        throw std::runtime_error("Firing-rate targets and bounds are required in [loss." + cfg.selected_region + "]");
    }
    if (cfg.firing_rate_targets.size() != cfg.firing_rate_bounds.size()) {
        throw std::runtime_error("Every firing-rate target must have one lower and upper bound");
    }
    for (const auto& target : cfg.firing_rate_targets) {
        const auto boundsIt = cfg.firing_rate_bounds.find(target.first);
        if (boundsIt == cfg.firing_rate_bounds.end()) {
            throw std::runtime_error("Missing firing-rate bounds for " + target.first);
        }
        const auto bounds = boundsIt->second;
        if (!std::isfinite(bounds.first) || !std::isfinite(bounds.second) ||
            bounds.first <= 0.0 || bounds.first >= bounds.second) {
            throw std::runtime_error("Invalid firing-rate bounds for " + target.first +
                                     ": expected finite 0 < lower < upper in Hz");
        }
        if (!std::isfinite(target.second) || target.second <= 0.0) {
            throw std::runtime_error("Firing-rate target must be finite and positive for " + target.first);
        }
        if (target.second < bounds.first || target.second > bounds.second) {
            std::cerr << "Warning: " << target.first << " target " << target.second
                      << " Hz is outside [" << bounds.first << ", " << bounds.second
                      << "] Hz. The loss uses the target. The band guides EI updates.\n";
        }
    }
    if (!std::isfinite(cfg.correlation.target_mean_abs_corr) ||
        !std::isfinite(cfg.correlation.dv_ymin_mm) ||
        !std::isfinite(cfg.correlation.dv_ymax_mm) ||
        cfg.correlation.n_slices <= 0 ||
        cfg.correlation.bin_ms <= 0 ||
        cfg.correlation.n_shuffle <= 0) {
        throw std::runtime_error("Missing or invalid correlation settings");
    }

    if (cfg.correlation.target_mean_abs_corr <= 0 || cfg.oscillation.target_beta <= 0)
        throw std::runtime_error("[loss." + cfg.selected_region +
                                 "] correlation and beta targets must be positive for relative error");
    if (cfg.oscillation.target_theta < 0 || cfg.oscillation.target_gamma < 0 || cfg.oscillation.target_two_hz < 0)
        throw std::runtime_error("[loss." + cfg.selected_region +
                                 "] diagnostic rhythm targets must be nonnegative");
    const std::vector<double> oscillationValues = {
        cfg.oscillation.target_theta,
        cfg.oscillation.target_beta,
        cfg.oscillation.target_gamma,
        cfg.oscillation.target_two_hz,
        cfg.oscillation.theta_f1_hz,
        cfg.oscillation.theta_f2_hz,
        cfg.oscillation.beta_f1_hz,
        cfg.oscillation.beta_f2_hz,
        cfg.oscillation.gamma_f1_hz,
        cfg.oscillation.gamma_f2_hz,
        cfg.oscillation.ref_f1_hz,
        cfg.oscillation.ref_f2_hz,
        cfg.oscillation.low_f1_hz,
        cfg.oscillation.low_f2_hz,
        cfg.oscillation.weight_low_freq,
        cfg.oscillation.weight_theta,
        cfg.oscillation.weight_gamma,
        cfg.oscillation.weight_default,
    };
    if (!std::all_of(oscillationValues.begin(), oscillationValues.end(),
                     [](double value) { return std::isfinite(value); })) {
        throw std::runtime_error("Missing oscillation settings");
    }
    validateSimulationParameters(cfg);
    // NEW (2026-12-06, evaluation time): both durations must be given in [loss.<Region>].
    if (cfg.evaluation_time.run_time_s <= 0 || cfg.evaluation_time.measure_time_s <= 0) {
        throw std::runtime_error("[loss." + cfg.selected_region + "] needs positive Run_Time and Measure_Time "
                                 "(seconds simulated before and during the recording of each evaluation)");
    }
    // Upper limit: one evaluation must stay far below the int millisecond range of the simulator clock.
    constexpr int kMaxEvaluationSeconds = 100000;
    if (cfg.evaluation_time.run_time_s > kMaxEvaluationSeconds ||
        cfg.evaluation_time.measure_time_s > kMaxEvaluationSeconds) {
        throw std::runtime_error("[loss." + cfg.selected_region + "] Run_Time and Measure_Time must be at most " +
                                 std::to_string(kMaxEvaluationSeconds) + " s");
    }
    validateSimulationMode(cfg);
    if (cfg.optimizer.max_iterations <= 0 ||
        !std::isfinite(cfg.optimizer.tolerance) ||
        cfg.optimizer.tolerance < 0.0) {
        throw std::runtime_error("Invalid optimizer settings");
    }
    // Rebuild-simplex trigger: the three settings are checked only when rebuild_simplex_trigger is ON.
    if (cfg.optimizer.rebuild_simplex_trigger) {
        if (!std::isfinite(cfg.optimizer.rebuild_improvement_below_percent) ||
            cfg.optimizer.rebuild_improvement_below_percent <= 0.0 ||
            cfg.optimizer.rebuild_improvement_below_percent > 100.0) {
            throw std::runtime_error("[optimizer] rebuild_improvement_below_percent must be above 0 and at most 100");
        }
        if (cfg.optimizer.rebuild_K_iterations < 1) {
            throw std::runtime_error("[optimizer] rebuild_K_iterations must be a whole number of at least 1");
        }
        if (!std::isfinite(cfg.optimizer.rebuild_jitter_sigma) || cfg.optimizer.rebuild_jitter_sigma <= 0.0) {
            throw std::runtime_error("[optimizer] rebuild_jitter_sigma must be above 0");
        }
    }
}

}  // namespace hippomodel
