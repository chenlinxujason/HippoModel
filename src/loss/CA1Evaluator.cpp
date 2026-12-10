#include "hippomodel/loss/CA1Evaluator.h"

#include "hippomodel/analysis/Correlation.h"
#include "hippomodel/analysis/FiringRate.h"
#include "hippomodel/analysis/PSD.h"
#include "hippomodel/network/CA1NetworkBuilder.h"
#include "hippomodel/optimizer/ProgressiveEI.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <numeric>
#include <utility>

namespace hippomodel::CA1 {
namespace {

const std::vector<std::string>& orderedOutputGroups() {
    static const std::vector<std::string> groups = {"CA1_PC", "CA1_BC", "CA1_AAC", "CA1_BCCCK", "CA1_BisC", "CA1_NG", "CA1_OLM", "CA1_TL"};
    return groups;
}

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
// Use the monitor's absolute recording times even when the first active neuron stops firing early.
// -----------------------------------------------------------------------------
// NOTE (2026-12-06, evaluation time): the old 10 s window covered the entire fixed 10 s recording.
// A longer recording would lose its earlier samples from analysis, so the window now spans 1000 * Measure_Time ms.
// std::pair<int, int> recordingWindow(SpikeMonitor* monitor) {
//     const int stopTime = monitor->getRecordingStopTime();
//     return {std::max<int>(monitor->getRecordingLastStartTime(), stopTime - 10000), stopTime};
// }
std::pair<int, int> recordingWindow(SpikeMonitor* monitor, int measureSeconds) {
    const int stopTime = monitor->getRecordingStopTime();
    return {std::max<int>(monitor->getRecordingLastStartTime(), stopTime - 1000 * measureSeconds), stopTime};
}

}  // namespace

CA1Evaluator::CA1Evaluator(std::unique_ptr<CA1NetworkContext> context, OptimizationLogger* logger)
    : ctx_(std::move(context)), logger_(logger) {
    loadTargetPSD(ctx_->config.paths.target_psd_file);
}

void CA1Evaluator::loadTargetPSD(const std::string& filename) {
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

void CA1Evaluator::measureFiringRates(const std::vector<double>& params, bool publish_ei) {
    scaleCA1Weights(*ctx_, params);

    // NOTE (2026-12-06, evaluation time): Run_Time in [loss.CA1] replaces three consecutive settling calls (2, 2 and 3 s).
    // ctx_->sim->runNetwork(2, 0);
    // ctx_->sim->runNetwork(2, 0);
    // ctx_->sim->runNetwork(3, 0);
    ctx_->sim->runNetwork(ctx_->config.evaluation_time.run_time_s, 0);  // NEW: Run_Time

    ctx_->mon_ca1_pc->startRecording();
    ctx_->mon_ca1_bc->startRecording();
    ctx_->mon_ca1_aac->startRecording();
    ctx_->mon_ca1_bccck->startRecording();
    ctx_->mon_ca1_bisc->startRecording();
    ctx_->mon_ca1_ng->startRecording();
    ctx_->mon_ca1_olm->startRecording();
    ctx_->mon_ca1_tl->startRecording();
    // NOTE (2026-12-06, evaluation time): Measure_Time in [loss.CA1] replaces the fixed recording duration.
    // ctx_->sim->runNetwork(10, 0);
    ctx_->sim->runNetwork(ctx_->config.evaluation_time.measure_time_s, 0);  // NEW: Measure_Time
    ctx_->mon_ca1_pc->stopRecording();
    ctx_->mon_ca1_bc->stopRecording();
    ctx_->mon_ca1_aac->stopRecording();
    ctx_->mon_ca1_bccck->stopRecording();
    ctx_->mon_ca1_bisc->stopRecording();
    ctx_->mon_ca1_ng->stopRecording();
    ctx_->mon_ca1_olm->stopRecording();
    ctx_->mon_ca1_tl->stopRecording();

    firing_rates_.clear();
    mean_rates_.clear();
    firing_rates_["CA1_PC"] = ctx_->mon_ca1_pc->getAllFiringRates();
    mean_rates_["CA1_PC"] = meanFiringRate(firing_rates_["CA1_PC"]);
    firing_rates_["CA1_BC"] = ctx_->mon_ca1_bc->getAllFiringRates();
    mean_rates_["CA1_BC"] = meanFiringRate(firing_rates_["CA1_BC"]);
    firing_rates_["CA1_AAC"] = ctx_->mon_ca1_aac->getAllFiringRates();
    mean_rates_["CA1_AAC"] = meanFiringRate(firing_rates_["CA1_AAC"]);
    firing_rates_["CA1_BCCCK"] = ctx_->mon_ca1_bccck->getAllFiringRates();
    mean_rates_["CA1_BCCCK"] = meanFiringRate(firing_rates_["CA1_BCCCK"]);
    firing_rates_["CA1_BisC"] = ctx_->mon_ca1_bisc->getAllFiringRates();
    mean_rates_["CA1_BisC"] = meanFiringRate(firing_rates_["CA1_BisC"]);
    firing_rates_["CA1_NG"] = ctx_->mon_ca1_ng->getAllFiringRates();
    mean_rates_["CA1_NG"] = meanFiringRate(firing_rates_["CA1_NG"]);
    firing_rates_["CA1_OLM"] = ctx_->mon_ca1_olm->getAllFiringRates();
    mean_rates_["CA1_OLM"] = meanFiringRate(firing_rates_["CA1_OLM"]);
    firing_rates_["CA1_TL"] = ctx_->mon_ca1_tl->getAllFiringRates();
    mean_rates_["CA1_TL"] = meanFiringRate(firing_rates_["CA1_TL"]);

    // -------------------------------------------------------------------------
    // NOTE (2026-12-06, stale firing rates in EI)
    // When CA1_PC activity was low, only its rate reached ProgressiveEI.
    // Other populations kept rates from an earlier candidate.
    // const bool lowActivity = mean_rates_["CA1_PC"] <= 0.04f;
    // if (publish_ei) {
    //     if (lowActivity) {
    //         ::opt::ProgressiveEI::UpdateFiringRate("CA1_PC", mean_rates_["CA1_PC"]);
    //         std::cout << "[EI Logic] Low CA1_PC activity detected ("
    //                   << mean_rates_["CA1_PC"]
    //                   << "Hz). Modifying ONLY CA1_PC connections." << std::endl;
    //     } else {
    //         ::opt::ProgressiveEI::UpdateFiringRate("CA1_PC", mean_rates_["CA1_PC"]);
    //         ::opt::ProgressiveEI::UpdateFiringRate("CA1_BC", mean_rates_["CA1_BC"]);
    //         ::opt::ProgressiveEI::UpdateFiringRate("CA1_AAC", mean_rates_["CA1_AAC"]);
    //         ::opt::ProgressiveEI::UpdateFiringRate("CA1_BCCCK", mean_rates_["CA1_BCCCK"]);
    //         ::opt::ProgressiveEI::UpdateFiringRate("CA1_BisC", mean_rates_["CA1_BisC"]);
    //         ::opt::ProgressiveEI::UpdateFiringRate("CA1_NG", mean_rates_["CA1_NG"]);
    //         ::opt::ProgressiveEI::UpdateFiringRate("CA1_OLM", mean_rates_["CA1_OLM"]);
    //         ::opt::ProgressiveEI::UpdateFiringRate("CA1_TL", mean_rates_["CA1_TL"]);
    //     }
    // }
    //
    // Publish each population's current rate even when principal-cell activity is low.
    // -------------------------------------------------------------------------
    if (publish_ei) {
        ::opt::ProgressiveEI::UpdateFiringRate("CA1_PC", mean_rates_["CA1_PC"]);
        ::opt::ProgressiveEI::UpdateFiringRate("CA1_BC", mean_rates_["CA1_BC"]);
        ::opt::ProgressiveEI::UpdateFiringRate("CA1_AAC", mean_rates_["CA1_AAC"]);
        ::opt::ProgressiveEI::UpdateFiringRate("CA1_BCCCK", mean_rates_["CA1_BCCCK"]);
        ::opt::ProgressiveEI::UpdateFiringRate("CA1_BisC", mean_rates_["CA1_BisC"]);
        ::opt::ProgressiveEI::UpdateFiringRate("CA1_NG", mean_rates_["CA1_NG"]);
        ::opt::ProgressiveEI::UpdateFiringRate("CA1_OLM", mean_rates_["CA1_OLM"]);
        ::opt::ProgressiveEI::UpdateFiringRate("CA1_TL", mean_rates_["CA1_TL"]);
    }
    std::cout << "[measureFRs]"
              << " CA1PC=" << mean_rates_["CA1_PC"]
              << " CA1BC=" << mean_rates_["CA1_BC"]
              << " CA1AAC=" << mean_rates_["CA1_AAC"]
              << " CA1BCCCK=" << mean_rates_["CA1_BCCCK"]
              << " CA1BisC=" << mean_rates_["CA1_BisC"]
              << " CA1NG=" << mean_rates_["CA1_NG"]
              << " CA1OLM=" << mean_rates_["CA1_OLM"]
              << " CA1TL=" << mean_rates_["CA1_TL"]
              << std::endl;
}

double CA1Evaluator::objective(const std::vector<double>& params, bool output) {
    measureFiringRates(params, true);

    EvaluationResult result;
    result.params = params;

    std::vector<double> allErrors;
    std::vector<double> allMeans;
    for (const auto& group : orderedOutputGroups()) {
        const double target = ctx_->config.firing_rate_targets.at(group);
        const auto bounds = ctx_->config.firing_rate_bounds.at(group);
        const double percentError = perNeuronPercentError(firing_rates_.at(group), target);
        const double penalty = firingRatePenalty(mean_rates_.at(group), bounds.first, bounds.second, percentError);

        result.mean_firing_rates[group] = mean_rates_.at(group);
        result.firing_rate_errors[group] = penalty;
        allMeans.push_back(mean_rates_.at(group));
        allErrors.push_back(penalty);
    }
    result.ordered_mean_firing_rates = allMeans;
    result.ordered_firing_rate_errors = allErrors;

    // const auto window = recordingWindow(ctx_->mon_ca1_pc);  // OLD (2026-12-06), see NOTE at recordingWindow
    const auto window = recordingWindow(ctx_->mon_ca1_pc, ctx_->config.evaluation_time.measure_time_s);
    const int T0_MS = window.first;
    const int T1_MS = window.second;
    const int T0_sec = T0_MS / 1000;
    const int T1_sec = T1_MS / 1000;
    const std::vector<int> noSelection;

    result.corr_mean_abs = dvSliceCorrMeanAbsZeroLagRandom(
        ctx_->mon_ca1_pc,
        ctx_->connectivity.loc_y.at("CA1_PC"),
        noSelection,
        ctx_->config.correlation.n_slices,
        ctx_->config.correlation.bin_ms,
        T0_MS,
        T1_MS,
        ctx_->config.correlation.n_shuffle,
        ctx_->config.correlation.dv_ymin_mm,
        ctx_->config.correlation.dv_ymax_mm);

    if (!std::isfinite(result.corr_mean_abs)) result.corr_mean_abs = 1.0;
    result.corr_mean_abs = std::max(0.0, std::min(1.0, result.corr_mean_abs));
    // NOTE (2026-12-06, zero-target division)
    // The old relative error divided by zero for a zero correlation target.
    // result.corr_error = 100.0 * std::abs(
    //     result.corr_mean_abs - ctx_->config.correlation.target_mean_abs_corr) /
    //     ctx_->config.correlation.target_mean_abs_corr;
    // Use 100 * abs(value) at zero and retain the relative error for every other target.
    result.corr_error = percentErrorSafe(result.corr_mean_abs, ctx_->config.correlation.target_mean_abs_corr);


    std::vector<double> x_global;
    double fs = 1000.0 / static_cast<double>(ctx_->config.correlation.bin_ms);
    buildGlobalPopulationTimeSeries(
        ctx_->mon_ca1_pc,
        ctx_->connectivity.loc_y.at("CA1_PC"),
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

    auto percentageError = [](double& ratio, double target) {
        if (!std::isfinite(ratio)) return 100.0;
        ratio = std::max(0.0, std::min(1.0, ratio));
        // NOTE (2026-12-06, zero-target division)
        // The old relative error divided by zero for a zero oscillation target.
        // return 100.0 * std::abs(ratio - target) / target;
        // Use 100 * abs(value) at zero and retain the relative error for every other target.
        return percentErrorSafe(ratio, target);
    };

    result.theta_error = percentageError(result.theta_ratio, osc.target_theta);
    result.beta_error = percentageError(result.beta_ratio, osc.target_beta);
    result.gamma_error = percentageError(result.gamma_ratio, osc.target_gamma);
    result.two_hz_error = percentageError(result.two_hz_ratio, osc.target_two_hz);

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
        std::cout << "CA1PC corr=" << result.corr_mean_abs
                  << " window=[" << T0_sec << "," << T1_sec << ")s, "
                  << ", betaRatio=" << result.beta_ratio
                  << ", gammaRatio=" << result.gamma_ratio
                  << std::endl;
    }

    const double FRError = std::accumulate(allErrors.begin(), allErrors.end(), 0.0) /
                           static_cast<double>(allErrors.size());
                           
    //const double OscError = result.beta_error + result.gamma_error;
    const double OscError = result.beta_error;
    result.total_loss = 6.0 * FRError + result.corr_error + OscError;

    for (const auto& entry : ctx_->file_generators) {
        entry.second->rewind(static_cast<int>(ctx_->sim->getSimTime()));
    }

    last_result_ = result;
    if (logger_ != nullptr) logger_->cache(result);
    return result.total_loss;
}

}  // namespace hippomodel::CA1
