#pragma once

#include <carlsim.h>

#include <vector>

namespace hippomodel {

void buildGlobalPopulationTimeSeries(
    SpikeMonitor* mon,
    const std::vector<float>& dv_mm,
    const std::vector<int>& selectedNeuronIds,
    int n_slices,
    int bin_ms,
    int t0_ms,
    int t1_ms,
    std::vector<double>& x_global,
    double& fs_hz,
    double dv_ymin_mm,
    double dv_ymax_mm);

double rhythmRatio(
    const std::vector<double>& x,
    double fs_hz,
    double target_f1_hz,
    double target_f2_hz,
    double ref_f1_hz,
    double ref_f2_hz);

void computeNormalizedPSD(
    const std::vector<double>& x,
    double fs_hz,
    std::vector<double>& psd,
    int nfft = 1024);

double psdWeightedNMSE(
    const std::vector<double>& sim_psd,
    const std::vector<double>& target_psd,
    double fs_hz,
    int nfft,
    double ref_f2_hz,
    double low_f1_hz,
    double low_f2_hz,
    double theta_f1_hz,
    double theta_f2_hz,
    double gamma_f1_hz,
    double gamma_f2_hz,
    double weight_low_freq,
    double weight_theta,
    double weight_gamma,
    double weight_default);

}  // namespace hippomodel
