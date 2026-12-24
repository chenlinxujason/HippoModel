#include "hippomodel/io/NetworkDescriptors.h"
#include "hippomodel/loss/DGEvaluator.h"

#include "hippomodel/analysis/Correlation.h"
#include "hippomodel/analysis/FiringRate.h"
#include "hippomodel/analysis/PSD.h"
#include "hippomodel/io/TrainingOutput.h"
#include "hippomodel/network/DGNetworkBuilder.h"
#include "hippomodel/optimizer/ProgressiveEI.h"
#include "hippomodel/optimizer/DGCorrelationGuidance.h"

#include <algorithm>
#include <filesystem>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <cmath>
#include <fstream>
#include <iostream>
#include <numeric>
#include <utility>

namespace hippomodel::DG {
namespace {

const std::vector<std::string>& orderedOutputGroups() {
    static const std::vector<std::string> groups = {"DG_GC", "DG_MC", "DG_BC", "DG_AAC", "DG_BCCCK", "DG_HICAP", "DG_HIPP", "DG_MOPP", "DG_TML"};
    return groups;
}

// ADDED: save one row for every completed objective evaluation.
// This executable has one DG evaluator. The function-local writer lives for this process.
class TrainingCsvWriter {
public:
    explicit TrainingCsvWriter(const DGNetworkContext& ctx)
        : names_(connectionNames(ctx.connections)) {  // NOTE (2026-12-09): formerly ctx.spec.optimized_connection_order (same order)
        directory_ = createTrainingOutputDirectory(ctx.config);
        std::ofstream metadata;
        metadata.exceptions(std::ios::failbit | std::ios::badbit);
        metadata.open(directory_ / "metadata.csv");
        metadata.imbue(std::locale::classic());
        metadata << "key,value\n";
        auto setting = [&](const std::string& key, const auto& value) {
            std::ostringstream text;
            text.imbue(std::locale::classic());
            // NOTE (2026-12-11, readable numbers)
            // setprecision(17) wrote 0.3 as 0.29999999999999999. Write the shortest form that reads back
            // as exactly the same number (0.3, 0.66), as in the config. Integers and text are unchanged.
            // text << std::setprecision(17) << value;
            using T = std::decay_t<decltype(value)>;
            if constexpr (std::is_floating_point_v<T>) {
                for (int digits = std::numeric_limits<T>::digits10; ; ++digits) {
                    std::ostringstream candidate;
                    candidate.imbue(std::locale::classic());
                    candidate << std::setprecision(digits) << value;
                    std::istringstream back(candidate.str());
                    back.imbue(std::locale::classic());
                    T parsed{};
                    back >> parsed;
                    if (parsed == value || digits >= std::numeric_limits<T>::max_digits10) {
                        text << candidate.str();
                        break;
                    }
                }
            } else {
                text << value;
            }
            metadata << key << ",\"";
            for (const char ch : text.str()) {
                if (ch == '"') metadata << '"';
                metadata << ch;
            }
            metadata << "\"\n";
        };
        const auto& cfg = ctx.config;
        // NOTE (2026-12-06, training metadata reduced)
        // The old file mixed many run settings with the targets. Keep the training
        // targets and the two durations that identify the measurement protocol.
        // setting("schema_version", 1);
        // setting("scale_denominator", cfg.network_scale_denominator);
        // setting("network_scale_setting", cfg.paths.network_scale);
        // setting("parameter_kind", "pathway_scaling_factor");
        // setting("feature_policy", "existing_evaluator_outputs_after_original_clamping");
        // setting("state_policy", "continuous_5s_settle_10s_record");
        // setting("integration_step", cfg.simulation.integration_step);
        // setting("simulation_seed", cfg.simulation.seed);
        // setting("connectivity_h5", std::filesystem::absolute(cfg.paths.connectivity_h5).string());
        // for (const auto& item : cfg.inputs.sources)
        //     setting("input_" + item.first, std::filesystem::absolute(item.second.file).string());
        // for (const auto& item : ctx.connectivity.loc_y)
        //     setting("neuron_count_" + item.first, item.second.size());
        // const auto& corr = cfg.correlation;
        // setting("n_slices", corr.n_slices);
        // setting("bin_ms", corr.bin_ms);
        // setting("n_shuffle", corr.n_shuffle);
        // setting("dv_ymin_mm", corr.dv_ymin_mm);
        // setting("dv_ymax_mm", corr.dv_ymax_mm);
        // const auto& osc = cfg.oscillation;
        // setting("theta_f1", osc.theta_f1_hz); setting("theta_f2", osc.theta_f2_hz);
        // setting("beta_f1", osc.beta_f1_hz); setting("beta_f2", osc.beta_f2_hz);
        // setting("gamma_f1", osc.gamma_f1_hz); setting("gamma_f2", osc.gamma_f2_hz);
        // setting("ref_f1", osc.ref_f1_hz); setting("ref_f2", osc.ref_f2_hz);
        // setting("low_f1", osc.low_f1_hz); setting("low_f2", osc.low_f2_hz);
        setting("loss_definition", "population_relative_error_sum_v1");
        for (const auto& item : cfg.firing_rate_targets) setting("target_" + item.first, item.second);
        // NEW (2026-12-06, measurement time)
        // Record both durations so runs can be checked before pooling. SBI reads only target_*.
        for (const auto& [group, input] : cfg.inputs.sources) {
            if (input.poisson_rate_hz) setting("poisson_rate_hz_" + group, *input.poisson_rate_hz);
        }
        setting("run_time_s", cfg.evaluation_time.run_time_s);
        setting("measure_time_s", cfg.evaluation_time.measure_time_s);
        setting("rebuild_simplex_trigger", cfg.optimizer.rebuild_simplex_trigger ? "ON" : "OFF");
        if (cfg.optimizer.rebuild_simplex_trigger) {
            setting("rebuild_improvement_below_percent", cfg.optimizer.rebuild_improvement_below_percent);
            setting("rebuild_K_iterations", cfg.optimizer.rebuild_K_iterations);
            setting("rebuild_jitter_sigma", cfg.optimizer.rebuild_jitter_sigma);
        }
        // for (const auto& item : cfg.firing_rate_bounds) {
        //     setting("fr_lower_" + item.first, item.second.first);
        //     setting("fr_upper_" + item.first, item.second.second);
        // }
        // setting("target_corr", corr.target_mean_abs_corr);
        setting("target_corr", cfg.correlation.target_mean_abs_corr);  // Read the correlation target directly from the configuration.
        const auto& osc = cfg.oscillation;                              // Use the configured targets for all four frequency bands.
        setting("target_theta", osc.target_theta); setting("target_beta", osc.target_beta);
        setting("target_gamma", osc.target_gamma); setting("target_two_hz", osc.target_two_hz);

        // NEW (2026-12-11, network descriptors for SBI)
        // Counts of the network that was built (neurons and type per group, synapses per connection);
        // keys and meaning in include/hippomodel/io/NetworkDescriptors.h (shared with CA3/CA1).
        // Training folders made before this were completed with scripts/sbi/generate_metadata.py.
        writeNetworkDescriptors(ctx, setting);
        metadata.close();

        csv_.exceptions(std::ios::failbit | std::ios::badbit);
        csv_.open(directory_ / "evaluations.csv");
        csv_.imbue(std::locale::classic());
        csv_ << std::setprecision(17);
        // NOTE (2026-12-06, training metadata reduced)
        // The old header included six run and diagnostic fields unused in training.
        // The pathway weights now immediately follow eval_id.
        // csv_ << "eval_id,simulation_seed,sim_time_ms,window_start_ms,window_stop_ms,finite_features,corr_at_boundary";
        csv_ << "eval_id";
        for (const auto& name : names_) csv_ << ",w_" << name;
        for (const auto& group : orderedOutputGroups()) csv_ << ",fr_" << group;
        csv_ << ",corr_DG_GC,theta_ratio,beta_ratio,gamma_ratio,two_hz_ratio,total_loss";
        for (const auto& group : orderedOutputGroups()) csv_ << ",fr_error_" << group;
        csv_ << ",corr_error,theta_error,beta_error,gamma_error,two_hz_error\n";
        csv_.flush();
        std::cout << "[Training data] " << (directory_ / "evaluations.csv") << std::endl;
    }

    // NOTE (2026-12-06, training metadata reduced)
    // The old row included timing, seed and diagnostic fields. Write the evaluation
    // ID, weights, measured features, loss and individual error terms.
    // void append(const DGNetworkContext& ctx, const EvaluationResult& r, int t0, int t1) {
    // A missing GC measurement is nan in the training row. The loss uses its 1.0 fallback.
    void append(const EvaluationResult& r, bool corrValid) {
        if (r.params.size() != names_.size())
            throw std::runtime_error("Training CSV: parameter count does not match DG connection order.");
        // bool finite = std::isfinite(r.corr_mean_abs) && std::isfinite(r.theta_ratio)
        //            && std::isfinite(r.beta_ratio) && std::isfinite(r.gamma_ratio)
        //            && std::isfinite(r.two_hz_ratio);
        // for (const auto& g : orderedOutputGroups()) finite = finite && std::isfinite(r.mean_firing_rates.at(g));
        // // Existing correlation code also returns 1.0 for unavailable measurements.
        // // Flag that ambiguity; do not alter the correlation calculation or NM loss.
        // csv_ << ++eval_id_ << ',' << ctx.config.simulation.seed << ',' << ctx.sim->getSimTime()
        //      << ',' << t0 << ',' << t1 << ',' << finite << ',' << (r.corr_mean_abs == 1.0);
        csv_ << ++eval_id_;
        for (double v : r.params) csv_ << ',' << v;
        for (const auto& g : orderedOutputGroups()) csv_ << ',' << r.mean_firing_rates.at(g);
        // csv_ << ',' << r.corr_mean_abs << ',' << r.theta_ratio << ',' << r.beta_ratio
        //      << ',' << r.gamma_ratio << ',' << r.two_hz_ratio << ',' << r.total_loss;
        csv_ << ',' << (corrValid ? r.corr_mean_abs : std::numeric_limits<double>::quiet_NaN())
             << ',' << r.theta_ratio << ',' << r.beta_ratio
             << ',' << r.gamma_ratio << ',' << r.two_hz_ratio << ',' << r.total_loss;
        for (const auto& g : orderedOutputGroups()) csv_ << ',' << r.firing_rate_errors.at(g);
        csv_ << ',' << r.corr_error << ',' << r.theta_error << ',' << r.beta_error
             << ',' << r.gamma_error << ',' << r.two_hz_error << '\n';
        csv_.flush();
    }

private:
    std::filesystem::path directory_;
    std::vector<std::string> names_;
    std::ofstream csv_;
    size_t eval_id_ = 0;
};

// NOTE (2026-12-06, training metadata reduced)
// The writer previously needed the window endpoints for timing columns.
// Pass correlation validity so the writer can mark missing measurements.
// void saveTrainingSample(const DGNetworkContext& ctx, const EvaluationResult& r, int t0, int t1) {
void saveTrainingSample(const DGNetworkContext& ctx, const EvaluationResult& r, bool corrValid) {
    try {
        static TrainingCsvWriter writer(ctx);
        // writer.append(ctx, r, t0, t1);
        writer.append(r, corrValid);
    } catch (const std::exception& error) {
        throw std::runtime_error("DG training CSV failed under " + ctx.config.paths.output_dir +
                                 ": " + error.what());
    }
}
// END ADDED CSV logging.

// -----------------------------------------------------------------------------
// NOTE (2026-12-06, first-evaluation recording window)
// The last spike of the first active neuron could make an absolute timestamp
// look relative. That shifted the analysis window on the first evaluation.
// std::pair<int, int> recordingWindow(SpikeMonitor* monitor) {
//     const auto spikes2D = monitor->getSpikeVector2D();
//     bool isRelative = false;
//     for (const auto& neuronSpikes : spikes2D) {
//         if (!neuronSpikes.empty()) {
//             isRelative = neuronSpikes.back() <= monitor->getRecordingTotalTime();
//             break;
//         }
//     }
//
//     if (isRelative) {
//         const int recordingLength = monitor->getRecordingTotalTime();
//         return {std::max(0, recordingLength - 10000), recordingLength};
//     }
//
//     const int stopTime = monitor->getRecordingStopTime();
//     return {std::max<int>(monitor->getRecordingLastStartTime(), stopTime - 10000), stopTime};
// }
//
// Use the monitor's absolute start and stop times for the whole recording (Measure_Time).
// -----------------------------------------------------------------------------

// NOTE (2026-12-06, evaluation time): the old 10 s window covered the entire fixed 10 s recording.
// A longer recording would lose its earlier samples from analysis, so the window now spans 1000 * Measure_Time ms.
std::pair<int, int> recordingWindow(SpikeMonitor* monitor, int measureSeconds) {
    const int stopTime = monitor->getRecordingStopTime();
    // OLD line (kept for reference): window = last 10 s of the recording.
    // return {std::max<int>(monitor->getRecordingLastStartTime(), stopTime - 10000), stopTime};
    return {std::max<int>(monitor->getRecordingLastStartTime(), stopTime - 1000 * measureSeconds), stopTime};
}

}  // namespace

// NOTE (2026-12-06, input coverage check): the DG input check moved to src/io/InputCoverage.cpp for use by all three regions.
DGEvaluator::DGEvaluator(std::unique_ptr<DGNetworkContext> context, OptimizationLogger* logger)
    : ctx_(std::move(context)), logger_(logger) {
    loadTargetPSD(ctx_->config.paths.target_psd_file);
}

void DGEvaluator::loadTargetPSD(const std::string& filename) {
    target_psd_.clear();
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "[ERROR] Could not open target PSD file: " << filename << std::endl;
        return;
    }
    double value;
    while (file >> value) target_psd_.push_back(value);
    std::cout << "[INIT] Loaded target PSD with " << target_psd_.size() << " bins." << std::endl;
}

void DGEvaluator::measureFiringRates(const std::vector<double>& params, bool publish_ei) {
    scaleDGWeights(*ctx_, params);

    // NOTE (2026-12-06, evaluation time): Run_Time in [loss.DG] replaces the fixed 10 s settle.
    // ctx_->sim->runNetwork(10, 0); // 5 sec for resting, can change to 10
    ctx_->sim->runNetwork(ctx_->config.evaluation_time.run_time_s, 0);  // NEW: Run_Time

    ctx_->mon_dg_gc->startRecording();
    ctx_->mon_dg_mc->startRecording();
    ctx_->mon_dg_bc->startRecording();
    ctx_->mon_dg_aac->startRecording();
    ctx_->mon_dg_bccck->startRecording();
    ctx_->mon_dg_hicap->startRecording();
    ctx_->mon_dg_hipp->startRecording();
    ctx_->mon_dg_mopp->startRecording();
    ctx_->mon_dg_tml->startRecording();

    // NOTE (2026-12-06, evaluation time): Measure_Time in [loss.DG] replaces the fixed recording duration.
    // ctx_->sim->runNetwork(10, 0); // 10 sec for measurment
    ctx_->sim->runNetwork(ctx_->config.evaluation_time.measure_time_s, 0);  // NEW: Measure_Time
    ctx_->mon_dg_gc->stopRecording();
    ctx_->mon_dg_mc->stopRecording();
    ctx_->mon_dg_bc->stopRecording();
    ctx_->mon_dg_aac->stopRecording();
    ctx_->mon_dg_bccck->stopRecording();
    ctx_->mon_dg_hicap->stopRecording();
    ctx_->mon_dg_hipp->stopRecording();
    ctx_->mon_dg_mopp->stopRecording();
    ctx_->mon_dg_tml->stopRecording();

    firing_rates_.clear();
    mean_rates_.clear();
    firing_rates_["DG_GC"] = ctx_->mon_dg_gc->getAllFiringRates();
    mean_rates_["DG_GC"] = meanFiringRate(firing_rates_["DG_GC"]);
    firing_rates_["DG_MC"] = ctx_->mon_dg_mc->getAllFiringRates();
    mean_rates_["DG_MC"] = meanFiringRate(firing_rates_["DG_MC"]);
    firing_rates_["DG_BC"] = ctx_->mon_dg_bc->getAllFiringRates();
    mean_rates_["DG_BC"] = meanFiringRate(firing_rates_["DG_BC"]);
    firing_rates_["DG_AAC"] = ctx_->mon_dg_aac->getAllFiringRates();
    mean_rates_["DG_AAC"] = meanFiringRate(firing_rates_["DG_AAC"]);
    firing_rates_["DG_BCCCK"] = ctx_->mon_dg_bccck->getAllFiringRates();
    mean_rates_["DG_BCCCK"] = meanFiringRate(firing_rates_["DG_BCCCK"]);
    firing_rates_["DG_HICAP"] = ctx_->mon_dg_hicap->getAllFiringRates();
    mean_rates_["DG_HICAP"] = meanFiringRate(firing_rates_["DG_HICAP"]);
    firing_rates_["DG_HIPP"] = ctx_->mon_dg_hipp->getAllFiringRates();
    mean_rates_["DG_HIPP"] = meanFiringRate(firing_rates_["DG_HIPP"]);
    firing_rates_["DG_MOPP"] = ctx_->mon_dg_mopp->getAllFiringRates();
    mean_rates_["DG_MOPP"] = meanFiringRate(firing_rates_["DG_MOPP"]);
    firing_rates_["DG_TML"] = ctx_->mon_dg_tml->getAllFiringRates();
    mean_rates_["DG_TML"] = meanFiringRate(firing_rates_["DG_TML"]);

    // -------------------------------------------------------------------------
    // NOTE (2026-12-06, stale firing rates in EI)
    // When DG_GC activity was low, only its rate reached ProgressiveEI.
    // Other populations kept rates from an earlier candidate.
    // const bool lowActivity = mean_rates_["DG_GC"] <= 0.05f;
    // if (publish_ei) {
    //     if (lowActivity) {
    //         ::opt::ProgressiveEI::UpdateFiringRate("DG_GC", mean_rates_["DG_GC"]);
    //         std::cout << "[EI Logic] Low DG_GC activity detected ("
    //                   << mean_rates_["DG_GC"]
    //                   << "Hz). Modifying ONLY DG_GC connections." << std::endl;
    //     } else {
    //         ::opt::ProgressiveEI::UpdateFiringRate("DG_GC", mean_rates_["DG_GC"]);
    //         ::opt::ProgressiveEI::UpdateFiringRate("DG_MC", mean_rates_["DG_MC"]);
    //         ::opt::ProgressiveEI::UpdateFiringRate("DG_BC", mean_rates_["DG_BC"]);
    //         ::opt::ProgressiveEI::UpdateFiringRate("DG_AAC", mean_rates_["DG_AAC"]);
    //         ::opt::ProgressiveEI::UpdateFiringRate("DG_BCCCK", mean_rates_["DG_BCCCK"]);
    //         ::opt::ProgressiveEI::UpdateFiringRate("DG_HICAP", mean_rates_["DG_HICAP"]);
    //         ::opt::ProgressiveEI::UpdateFiringRate("DG_HIPP", mean_rates_["DG_HIPP"]);
    //         ::opt::ProgressiveEI::UpdateFiringRate("DG_MOPP", mean_rates_["DG_MOPP"]);
    //         ::opt::ProgressiveEI::UpdateFiringRate("DG_TML", mean_rates_["DG_TML"]);
    //     }
    // }
    //
    // Publish each population's current rate even when principal-cell activity is low.
    // -------------------------------------------------------------------------
    if (publish_ei) {
        ::opt::ProgressiveEI::UpdateFiringRate("DG_GC", mean_rates_["DG_GC"]);
        ::opt::ProgressiveEI::UpdateFiringRate("DG_MC", mean_rates_["DG_MC"]);
        ::opt::ProgressiveEI::UpdateFiringRate("DG_BC", mean_rates_["DG_BC"]);
        ::opt::ProgressiveEI::UpdateFiringRate("DG_AAC", mean_rates_["DG_AAC"]);
        ::opt::ProgressiveEI::UpdateFiringRate("DG_BCCCK", mean_rates_["DG_BCCCK"]);
        ::opt::ProgressiveEI::UpdateFiringRate("DG_HICAP", mean_rates_["DG_HICAP"]);
        ::opt::ProgressiveEI::UpdateFiringRate("DG_HIPP", mean_rates_["DG_HIPP"]);
        ::opt::ProgressiveEI::UpdateFiringRate("DG_MOPP", mean_rates_["DG_MOPP"]);
        ::opt::ProgressiveEI::UpdateFiringRate("DG_TML", mean_rates_["DG_TML"]);
    }
    std::cout << "[measureFRs]"
              << " DGGC=" << mean_rates_["DG_GC"]
              << " DGMC=" << mean_rates_["DG_MC"]
              << " DGBC=" << mean_rates_["DG_BC"]
              << " DGAAC=" << mean_rates_["DG_AAC"]
              << " DGBCCCK=" << mean_rates_["DG_BCCCK"]
              << " DGHICAP=" << mean_rates_["DG_HICAP"]
              << " DGHIPP=" << mean_rates_["DG_HIPP"]
              << " DGMOPP=" << mean_rates_["DG_MOPP"]
              << " DGTML=" << mean_rates_["DG_TML"]
              << std::endl;
}

double DGEvaluator::objective(const std::vector<double>& params, bool output) {
    measureFiringRates(params, true);

    EvaluationResult result;
    result.params = params;

    for (const auto& group : orderedOutputGroups()) {
        const double mean = mean_rates_.at(group);
        const double target = ctx_->config.firing_rate_targets.at(group);
        const double error = absoluteRelativeError(mean, target);
        result.mean_firing_rates[group] = mean;
        result.firing_rate_errors[group] = error;
        result.ordered_mean_firing_rates.push_back(mean);
        result.ordered_firing_rate_errors.push_back(error);
    }

    const auto window = recordingWindow(ctx_->mon_dg_gc, ctx_->config.evaluation_time.measure_time_s);
    const int T0_MS = window.first;
    const int T1_MS = window.second;
    const int T0_sec = T0_MS / 1000;
    const int T1_sec = T1_MS / 1000;
    const std::vector<int> noSelection;

    bool corrMeasurementValid = false;  // Distinguish a measured value of 1.0 from the loss fallback.
    result.corr_mean_abs = dvSliceCorrMeanAbsZeroLagRandom(
        ctx_->mon_dg_gc,
        ctx_->connectivity.loc_y.at("DG_GC"),
        noSelection,
        ctx_->config.correlation.n_slices,
        ctx_->config.correlation.bin_ms,
        T0_MS,
        T1_MS,
        ctx_->config.correlation.n_shuffle,
        ctx_->config.correlation.dv_ymin_mm,
        // NOTE (2026-12-06, correlation measurement status)
        // The old call returned the same value for a missing measurement and a
        // measured correlation of 1.0. Request the measurement status as well.
        //     ctx_->config.correlation.dv_ymax_mm);
        ctx_->config.correlation.dv_ymax_mm,
        &corrMeasurementValid);  // Set by the correlation routine when a measurement is available.

    if (!std::isfinite(result.corr_mean_abs)) result.corr_mean_abs = 1.0;
    result.corr_mean_abs = std::max(0.0, std::min(1.0, result.corr_mean_abs));
    result.corr_error = absoluteRelativeError(result.corr_mean_abs, ctx_->config.correlation.target_mean_abs_corr);

    // -------------------------------------------------------------------------
    // NOTE (2026-12-06, correlation fallback fed to guidance)
    // The old update treated the 1.0 loss fallback as a measured correlation
    // when choosing how to adjust mossy-cell weights.
    // ::opt::DGCorrelationGuidance::Update(
    //     result.corr_mean_abs,
    //     ctx_->config.correlation.target_mean_abs_corr);
    // Update guidance for a measurement and clear it otherwise. The loss still uses 1.0
    // when no measurement is available, and the training CSV records nan.
    // -------------------------------------------------------------------------
    if (corrMeasurementValid && std::isfinite(result.corr_mean_abs)) {
        ::opt::DGCorrelationGuidance::Update(
            result.corr_mean_abs,
            ctx_->config.correlation.target_mean_abs_corr);
    } else {
        // Also forget the previous candidate's correlation, so an unmeasurable evaluation
        // gives NO correlation vote (instead of a stale vote from an earlier candidate).
        ::opt::DGCorrelationGuidance::Clear();
    }

    std::vector<double> x_global;
    double fs = 1000.0 / static_cast<double>(ctx_->config.correlation.bin_ms);
    buildGlobalPopulationTimeSeries(
        ctx_->mon_dg_gc,
        ctx_->connectivity.loc_y.at("DG_GC"),
        noSelection,
        ctx_->config.correlation.n_slices,
        ctx_->config.correlation.bin_ms,
        T0_MS,
        T1_MS,
        x_global,
        fs,
        ctx_->config.correlation.dv_ymin_mm,
        ctx_->config.correlation.dv_ymax_mm);

    const auto& osc = ctx_->config.oscillation;
    result.theta_ratio = rhythmRatio(x_global, fs, osc.theta_f1_hz, osc.theta_f2_hz, osc.ref_f1_hz, osc.ref_f2_hz);
    result.beta_ratio = rhythmRatio(x_global, fs, osc.beta_f1_hz, osc.beta_f2_hz, osc.ref_f1_hz, osc.ref_f2_hz);
    result.gamma_ratio = rhythmRatio(x_global, fs, osc.gamma_f1_hz, osc.gamma_f2_hz, osc.ref_f1_hz, osc.ref_f2_hz);
    result.two_hz_ratio = rhythmRatio(x_global, fs, osc.low_f1_hz, osc.low_f2_hz, osc.ref_f1_hz, osc.ref_f2_hz);

    result.theta_error = bandPowerError(result.theta_ratio, osc.target_theta);
    result.beta_error = bandPowerError(result.beta_ratio, osc.target_beta);
    result.gamma_error = bandPowerError(result.gamma_ratio, osc.target_gamma);
    result.two_hz_error = bandPowerError(result.two_hz_ratio, osc.target_two_hz);

    std::vector<double> simPSD;
    computeNormalizedPSD(x_global, fs, simPSD, 1024);
    double calculatedMSE = psdWeightedNMSE(
        simPSD,
        target_psd_,
        fs,
        1024,
        osc.ref_f2_hz,
        osc.low_f1_hz,
        osc.low_f2_hz,
        osc.theta_f1_hz,
        osc.theta_f2_hz,
        osc.gamma_f1_hz,
        osc.gamma_f2_hz,
        osc.weight_low_freq,
        osc.weight_theta,
        osc.weight_gamma,
        osc.weight_default);
    (void)calculatedMSE;

    if (output) {
        std::cout << "DGGC corr=" << result.corr_mean_abs
                  << " window=[" << T0_sec << "," << T1_sec << ")s, "
                  << ", betaRatio=" << result.beta_ratio
                  << ", gammaRatio=" << result.gamma_ratio
                  << std::endl;
    }

    const double FRError = result.firingRateLoss();
    const double OscError = result.oscillationLoss();
    result.total_loss = FRError + result.corr_error + OscError;
    // result.total_loss = 6.0 * FRError + result.corr_error + OscError;
    // result.total_loss = 10.0 * FRError + result.corr_error + OscError;

    for (const auto& entry : ctx_->file_generators) {
        entry.second->rewind(static_cast<int>(ctx_->sim->getSimTime()));
    }

    last_result_ = result;
    if (logger_ != nullptr) logger_->cache(result);
    // NOTE (2026-12-06, training metadata reduced)
    // The old call supplied the analysis window for timing columns. Record one row
    // per completed objective evaluation with the correlation measurement status.
    // saveTrainingSample(*ctx_, result, T0_MS, T1_MS);  // ADDED: save this evaluation.
    saveTrainingSample(*ctx_, result, corrMeasurementValid);  // save this evaluation (weights, features, loss terms).
    return result.total_loss;
}

}  // namespace hippomodel::DG
