#pragma once

#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>

namespace hippomodel {

struct RuntimePaths {
    std::string connectivity_h5;
    std::string weights_file;  // Fixed-weight run only: optimizer export for this region.
    std::string output_dir;
    std::string target_psd_file;
    // "auto", "1/N", or a positive integer denominator, configured per region.
    std::string network_scale = "auto";
};

struct RuntimeInputSource {
    std::string file;
    std::optional<float> poisson_rate_hz;  // DG EC groups only, mutually exclusive with file.
};

struct RuntimeInputs {
    std::map<std::string, RuntimeInputSource> sources;
};

struct SimulationConfig {
    int seed = -1;
    int num_gpus = 0;
    int integration_step = 0;
    // NEW (2026-12-06, simulation mode option): The builders formerly selected GPU_MODE for every run.
    // Keeping GPU as the default lets existing configurations run as before.
    std::string mode = "GPU";
};

struct OptimizerConfig {
    int max_iterations = 0;
    double tolerance = std::numeric_limits<double>::quiet_NaN();
    // Rebuild-simplex trigger (hippomodel/optimizer/NMRebuildSimplex.h): with rebuild_simplex_trigger ON, the simplex is rebuilt
    // when the best loss improves by less than rebuild_improvement_below_percent over the last
    // rebuild_K_iterations NM iterations. With OFF, the three settings are not read.
    bool rebuild_simplex_trigger = true;
    double rebuild_improvement_below_percent = 1.0;
    int rebuild_K_iterations = 12;
    double rebuild_jitter_sigma = 0.3;  // rebuilt vertex = best * exp(Normal(0, rebuild_jitter_sigma))
    // As written in the TOML file (absent: not in the file); parsed only when ON. A blank value is an error when ON.
    std::optional<std::string> rebuild_improvement_below_percent_text;
    std::optional<std::string> rebuild_K_iterations_text;
    std::optional<std::string> rebuild_jitter_sigma_text;
};

struct CorrelationConfig {
    double target_mean_abs_corr = std::numeric_limits<double>::quiet_NaN();
    double dv_ymin_mm = std::numeric_limits<double>::quiet_NaN();
    double dv_ymax_mm = std::numeric_limits<double>::quiet_NaN();
    int n_slices = 0;
    int bin_ms = 0;
    int n_shuffle = 0;
};

struct OscillationConfig {
    double target_theta = std::numeric_limits<double>::quiet_NaN();
    double target_beta = std::numeric_limits<double>::quiet_NaN();
    double target_gamma = std::numeric_limits<double>::quiet_NaN();
    double target_two_hz = std::numeric_limits<double>::quiet_NaN();

    double theta_f1_hz = std::numeric_limits<double>::quiet_NaN();
    double theta_f2_hz = std::numeric_limits<double>::quiet_NaN();
    double beta_f1_hz = std::numeric_limits<double>::quiet_NaN();
    double beta_f2_hz = std::numeric_limits<double>::quiet_NaN();
    double gamma_f1_hz = std::numeric_limits<double>::quiet_NaN();
    double gamma_f2_hz = std::numeric_limits<double>::quiet_NaN();
    double ref_f1_hz = std::numeric_limits<double>::quiet_NaN();
    double ref_f2_hz = std::numeric_limits<double>::quiet_NaN();
    double low_f1_hz = std::numeric_limits<double>::quiet_NaN();
    double low_f2_hz = std::numeric_limits<double>::quiet_NaN();

    double weight_low_freq = std::numeric_limits<double>::quiet_NaN();
    double weight_theta = std::numeric_limits<double>::quiet_NaN();
    double weight_gamma = std::numeric_limits<double>::quiet_NaN();
    double weight_default = std::numeric_limits<double>::quiet_NaN();
};

// NEW (2026-12-06, evaluation time): [loss.<Region>] sets both durations in whole seconds (1 to 100000 each).
struct EvaluationTimeConfig {
    int run_time_s = -1;      // Run_Time: simulated before the recording starts (settling)
    int measure_time_s = -1;  // Measure_Time: recording used for firing rates, correlation and PSD
};

struct RegionLossConfig {
    std::map<std::string, double> firing_rate_targets;
    std::map<std::string, std::pair<double, double>> firing_rate_bounds;
    CorrelationConfig correlation;
    OscillationConfig oscillation;
    EvaluationTimeConfig evaluation_time;  // NEW (2026-12-06, evaluation time)
};

// Optional DG dataset collection; an empty directory preserves the original workflow.
struct DatasetConfig {
    std::string directory;
    // Legacy TOML option; 0 means absent. Output metadata uses the resolved
    // RuntimeConfig::network_scale_denominator instead.
    int scale_denominator = 0;
    std::string weights_file; // Nonempty: evaluate this named CSV, without NM.
};

struct RunOnlyConfig {
    // NOTE (2026-12-07): The command selects the workflow and fixed-weight runs require an explicit duration.
    // bool enabled = false;
    // int run_time_s = 40;
    int run_time_s = 0;
    // "baseline", "optimized" (regional weights_file), or "compiled" (legacy C++ factors).
    std::string weights;
    std::map<std::string, std::set<std::string>> recorded_groups;
    // NEW (2026-12-09): every group named in [run.spike_monitor.<Region>], DEFAULT or NULL, so the
    // runner can reject misspelled names of either kind.
    std::map<std::string, std::set<std::string>> configured_groups;
};

struct RuntimeConfig {
    RunOnlyConfig run_only;
    DatasetConfig dataset;
    std::string source_config_path;
    std::string selected_region;
    // Resolved by runtimeConfigForRegion(); N labels a network of scale 1/N.
    // This labels outputs only. The HDF5 file determines the actual network.
    int network_scale_denominator = 0;
    RuntimePaths paths;
    RuntimeInputs inputs;
    SimulationConfig simulation;
    OptimizerConfig optimizer;
    CorrelationConfig correlation;
    OscillationConfig oscillation;
    std::map<std::string, double> firing_rate_targets;
    std::map<std::string, std::pair<double, double>> firing_rate_bounds;
    EvaluationTimeConfig evaluation_time;  // NEW (2026-12-06): of the selected region

    std::map<std::string, RuntimePaths> region_paths;
    std::map<std::string, RuntimeInputs> region_inputs;
    std::map<std::string, RegionLossConfig> region_loss;
};

enum class Workflow { Optimize, Run };
// NOTE (2026-12-07): The command supplies the workflow before runner settings are parsed.
// RuntimeConfig loadRuntimeConfigFromFile(const std::string& config_path);
RuntimeConfig loadRuntimeConfigFromFile(const std::string& config_path,
                                        Workflow workflow = Workflow::Optimize);
RuntimeConfig runtimeConfigForRegion(RuntimeConfig cfg, const std::string& region_name,
                                     Workflow workflow = Workflow::Optimize);
void validateRuntimeConfig(const RuntimeConfig& cfg, Workflow workflow = Workflow::Optimize);

}  // namespace hippomodel
