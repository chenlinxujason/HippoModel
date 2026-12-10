#include "hippomodel/loss/DGEvaluator.h"

#include "hippomodel/analysis/Correlation.h"
#include "hippomodel/analysis/FiringRate.h"
#include "hippomodel/analysis/PSD.h"
#include "hippomodel/network/DGNetworkBuilder.h"
#include "hippomodel/optimizer/ProgressiveEI.h"
#include "hippomodel/optimizer/DGCorrelationGuidance.h"

#include <algorithm>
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

std::pair<int, int> recordingWindow(SpikeMonitor* monitor) {
    const auto spikes2D = monitor->getSpikeVector2D();
    bool isRelative = false;
    for (const auto& neuronSpikes : spikes2D) {
        if (!neuronSpikes.empty()) {
            isRelative = neuronSpikes.back() <= monitor->getRecordingTotalTime();
            break;
        }
    }

    if (isRelative) {
        const int recordingLength = monitor->getRecordingTotalTime();
        return {std::max(0, recordingLength - 10000), recordingLength};
    }

    const int stopTime = monitor->getRecordingStopTime();
    return {std::max<int>(monitor->getRecordingLastStartTime(), stopTime - 10000), stopTime};
}

}  // namespace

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

    ctx_->sim->runNetwork(5, 0);

    ctx_->mon_dg_gc->startRecording();
    ctx_->mon_dg_mc->startRecording();
    ctx_->mon_dg_bc->startRecording();
    ctx_->mon_dg_aac->startRecording();
    ctx_->mon_dg_bccck->startRecording();
    ctx_->mon_dg_hicap->startRecording();
    ctx_->mon_dg_hipp->startRecording();
    ctx_->mon_dg_mopp->startRecording();
    ctx_->mon_dg_tml->startRecording();
    ctx_->sim->runNetwork(10, 0);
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

    const bool lowActivity = mean_rates_["DG_GC"] <= 0.05f;
    if (publish_ei) {
        if (lowActivity) {
            ::opt::ProgressiveEI::UpdateFiringRate("DG_GC", mean_rates_["DG_GC"]);
            std::cout << "[EI Logic] Low DG_GC activity detected ("
                      << mean_rates_["DG_GC"]
                      << "Hz). Modifying ONLY DG_GC connections." << std::endl;
        } else {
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
    if (dataset_) dataset_->validateParams(params);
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

    const auto window = recordingWindow(ctx_->mon_dg_gc);
    const int T0_MS = window.first;
    const int T1_MS = window.second;
    const int T0_sec = T0_MS / 1000;
    const int T1_sec = T1_MS / 1000;
    const std::vector<int> noSelection;

    bool correlationValid = false;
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
        ctx_->config.correlation.dv_ymax_mm,
        &correlationValid);

    if (!std::isfinite(result.corr_mean_abs)) result.corr_mean_abs = 1.0;
    result.corr_mean_abs = std::max(0.0, std::min(1.0, result.corr_mean_abs));
    result.corr_error = 100.0 * std::abs(
        result.corr_mean_abs - ctx_->config.correlation.target_mean_abs_corr) /
        ctx_->config.correlation.target_mean_abs_corr;

    ::opt::DGCorrelationGuidance::Update(
        result.corr_mean_abs,
        ctx_->config.correlation.target_mean_abs_corr);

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

    // Preserve unmodified ratios before the existing loss code clamps them.
    const std::vector<double> rawRatios = {
        result.theta_ratio, result.beta_ratio, result.gamma_ratio, result.two_hz_ratio};

    auto percentageError = [](double& ratio, double target) {
        if (!std::isfinite(ratio)) return 100.0;
        ratio = std::max(0.0, std::min(1.0, ratio));
        return 100.0 * std::abs(ratio - target) / target;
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
        std::cout << "DGGC corr=" << result.corr_mean_abs
                  << " window=[" << T0_sec << "," << T1_sec << ")s, "
                  << ", betaRatio=" << result.beta_ratio
                  << ", gammaRatio=" << result.gamma_ratio
                  << std::endl;
    }

    const double FRError = std::accumulate(allErrors.begin(), allErrors.end(), 0.0) /
                           static_cast<double>(allErrors.size());
    const double OscError = result.beta_error + result.gamma_error;
    result.total_loss = 6.0 * FRError + result.corr_error + OscError;

    for (const auto& entry : ctx_->file_generators) {
        entry.second->rewind(static_cast<int>(ctx_->sim->getSimTime()));
    }

    if (dataset_) dataset_->append(result, rawRatios, correlationValid,
                                  T0_MS, T1_MS, ctx_->sim->getSimTime());
    last_result_ = result;
    if (logger_ != nullptr) logger_->cache(result);
    return result.total_loss;
}

}  // namespace hippomodel::DG
