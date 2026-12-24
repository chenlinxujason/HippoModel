#include "hippomodel/analysis/PSD.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <iostream>
#include <limits>
#include <vector>

namespace hippomodel {
namespace {

bool isSelectedNeuron(const std::vector<int>& selected, int neuronId) {
    return std::binary_search(selected.begin(), selected.end(), neuronId);
}

void fft(std::vector<std::complex<double>>& a) {
    const int n = static_cast<int>(a.size());
    for (int i = 1, j = 0; i < n; ++i) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i], a[j]);
    }

    for (int len = 2; len <= n; len <<= 1) {
        const double angle = -2.0 * M_PI / static_cast<double>(len);
        const std::complex<double> wlen(std::cos(angle), std::sin(angle));
        for (int i = 0; i < n; i += len) {
            std::complex<double> w(1.0, 0.0);
            for (int j = 0; j < len / 2; ++j) {
                const std::complex<double> u = a[i + j];
                const std::complex<double> v = a[i + j + len / 2] * w;
                a[i + j] = u + v;
                a[i + j + len / 2] = u - v;
                w *= wlen;
            }
        }
    }
}

std::vector<double> hannWindow(int n) {
    std::vector<double> w(n);
    if (n <= 1) {
        if (n == 1) w[0] = 1.0;
        return w;
    }
    for (int i = 0; i < n; ++i) {
        w[i] = 0.5 * (1.0 - std::cos(2.0 * M_PI * i / static_cast<double>(n - 1)));
    }
    return w;
}

}  // namespace

// Build slice population counts per bin, then sum across slices.
void buildGlobalPopulationTimeSeries(
    SpikeMonitor* mon,
    const std::vector<float>& dv_mm,
    const std::vector<int>& selectedNeuronIds,
    int N_slices,
    int bin_ms,
    int T0_ms,
    int T1_ms,
    std::vector<double>& x_global,
    double& fs_hz,
    double dv_ymin_mm,
    double dv_ymax_mm)
{
    x_global.clear();
    fs_hz = 1000.0 / static_cast<double>(bin_ms);

    if (!mon || dv_mm.empty() || T1_ms <= T0_ms || bin_ms <= 0) return;

    const int nbins = static_cast<int>(std::ceil((T1_ms - T0_ms) / static_cast<double>(bin_ms)));
    if (nbins <= 2) return;

    std::vector<std::vector<float>> X(N_slices, std::vector<float>(nbins, 0.0f));
    const double dy = (dv_ymax_mm - dv_ymin_mm) / static_cast<double>(N_slices);
    const auto spikes2D = mon->getSpikeVector2D();

    for (int nid = 0; nid < static_cast<int>(spikes2D.size()); ++nid) {
        if (nid >= static_cast<int>(dv_mm.size())) break;
        if (!selectedNeuronIds.empty() && !isSelectedNeuron(selectedNeuronIds, nid)) continue;

        const double y = static_cast<double>(dv_mm[nid]);
        if (y < dv_ymin_mm || y >= dv_ymax_mm) continue;

        int s = static_cast<int>((y - dv_ymin_mm) / dy);
        if (s < 0) s = 0;
        if (s >= N_slices) s = N_slices - 1;

        for (int t_ms : spikes2D[nid]) {
            if (t_ms < T0_ms || t_ms >= T1_ms) continue;
            const int b = (t_ms - T0_ms) / bin_ms;
            if (b >= 0 && b < nbins) X[s][b] += 1.0f;
        }
    }

    x_global.assign(nbins, 0.0);
    for (int b = 0; b < nbins; ++b) {
        double sum = 0.0;
        for (int s = 0; s < N_slices; ++s) sum += static_cast<double>(X[s][b]);
        x_global[b] = sum;
    }
}

// Calculate band-power ratio from the Welch one-sided PSD.
double rhythmRatio(
    const std::vector<double>& x,
    double fs_hz,
    double target_f1_hz,
    double target_f2_hz,
    double ref_f1_hz,
    double ref_f2_hz)
{
    if (static_cast<int>(x.size()) < 8 || fs_hz <= 0.0) {
        return std::numeric_limits<double>::quiet_NaN();
    }

    std::vector<double> xs = x;
    double mean = 0.0;
    for (double value : xs) mean += value;
    mean /= static_cast<double>(xs.size());
    for (double& value : xs) value -= mean;

    const int n = static_cast<int>(xs.size());
    const int nperseg = std::min(std::max(64, n / 4), n);
    const int noverlap = nperseg / 2;
    const int step = nperseg - noverlap;

    int nfft = 1024;
    while (nfft < nperseg) nfft <<= 1;

    const auto window = hannWindow(nperseg);
    double windowPower = 0.0;
    for (double value : window) windowPower += value * value;

    const int kmax = nfft / 2;
    std::vector<double> P(kmax + 1, 0.0);
    int nsegs = 0;

    for (int start = 0; start + nperseg <= n; start += step) {
        std::vector<std::complex<double>> buffer(nfft, 0.0);
        for (int i = 0; i < nperseg; ++i) {
            buffer[i] = std::complex<double>(xs[start + i] * window[i], 0.0);
        }

        fft(buffer);

        for (int k = 0; k <= kmax; ++k) {
            const double magnitudeSquared = std::norm(buffer[k]);
            P[k] += magnitudeSquared / (fs_hz * windowPower);
        }
        ++nsegs;
    }

    if (nsegs == 0) return std::numeric_limits<double>::quiet_NaN();
    for (double& value : P) value /= static_cast<double>(nsegs);
    for (int k = 1; k < kmax; ++k) P[k] *= 2.0;

    auto integrateBand = [&](double f1, double f2) {
        double area = 0.0;
        for (int k = 0; k < kmax; ++k) {
            const double fk = (fs_hz * k) / static_cast<double>(nfft);
            const double fk1 = (fs_hz * (k + 1)) / static_cast<double>(nfft);
            if (fk1 < f1 || fk > f2) continue;

            const double a = std::max(fk, f1);
            const double b = std::min(fk1, f2);
            if (b <= a) continue;

            const double pk = P[k];
            const double pk1 = P[k + 1];
            const double Pa = pk + (a - fk) * (pk1 - pk) / (fk1 - fk);
            const double Pb = pk + (b - fk) * (pk1 - pk) / (fk1 - fk);
            area += 0.5 * (Pa + Pb) * (b - a);
        }
        return area;
    };

    const double nyquist = fs_hz / 2.0;
    const double totalArea = integrateBand(0.0, nyquist);
    if (totalArea > 0.0) {
        for (double& value : P) value /= totalArea;
    }

    const double ref1 = std::max(ref_f1_hz, 0.0);
    const double ref2 = std::min(ref_f2_hz, nyquist);
    const double target1 = std::max(target_f1_hz, 0.0);
    const double target2 = std::min(target_f2_hz, nyquist);

    if (ref2 <= ref1 || target2 <= target1) {
        return std::numeric_limits<double>::quiet_NaN();
    }

    const double referencePower = integrateBand(ref1, ref2);
    const double targetPower = integrateBand(target1, target2);
    if (referencePower <= 0.0) return std::numeric_limits<double>::quiet_NaN();
    return targetPower / referencePower;
}

void computeNormalizedPSD(
    const std::vector<double>& x,
    double fs_hz,
    std::vector<double>& P_out,
    int forced_nfft)
{
    if (x.size() < 8 || fs_hz <= 0.0) return;

    const int kmax = forced_nfft / 2;
    P_out.assign(kmax + 1, 0.0);

    std::vector<double> xs = x;
    double mean = 0.0;
    for (double value : xs) mean += value;
    mean /= static_cast<double>(xs.size());
    for (double& value : xs) value -= mean;

    const int n = static_cast<int>(xs.size());
    // -------------------------------------------------------------------------
    // NOTE (2026-12-06, PSD buffer overflow)
    // A 10 s signal with 2 ms bins yielded a 1,250-sample segment for a
    // 1,024-element FFT buffer. Copying the segment overran the buffer.
    // const int nperseg = std::min(std::max(64, n / 4), n);
    // Cap the segment length at forced_nfft for any configured recording duration.
    // A 10 s recording with 5 ms bins gives 2,000 samples and a 500-sample segment.
    // -------------------------------------------------------------------------
    const int nperseg = std::min(std::min(std::max(64, n / 4), n), forced_nfft);
    const int noverlap = nperseg / 2;
    const int step = nperseg - noverlap;

    const auto window = hannWindow(nperseg);
    double windowPower = 0.0;
    for (double value : window) windowPower += value * value;

    int nsegs = 0;
    for (int start = 0; start + nperseg <= n; start += step) {
        std::vector<std::complex<double>> buffer(forced_nfft, 0.0);
        for (int i = 0; i < nperseg; ++i) {
            buffer[i] = std::complex<double>(xs[start + i] * window[i], 0.0);
        }

        fft(buffer);

        for (int k = 0; k <= kmax; ++k) {
            P_out[k] += std::norm(buffer[k]) / (fs_hz * windowPower);
        }
        ++nsegs;
    }

    if (nsegs == 0) return;
    for (double& value : P_out) value /= static_cast<double>(nsegs);
    for (int k = 1; k < kmax; ++k) P_out[k] *= 2.0;

    const double df = fs_hz / static_cast<double>(forced_nfft);
    double totalArea = 0.0;
    for (int k = 0; k < static_cast<int>(P_out.size()) - 1; ++k) {
        totalArea += 0.5 * (P_out[k] + P_out[k + 1]) * df;
    }
    if (totalArea > 0.0) {
        for (double& value : P_out) value /= totalArea;
    }
}


double psdWeightedNMSE(
    const std::vector<double>& simPSD,
    const std::vector<double>& targetPSD,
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
    double weight_default)
{
    if (simPSD.size() != targetPSD.size() || simPSD.empty()) {
        std::cerr << "[ERROR] PSD Length Mismatch! Check nfft." << std::endl;
        return 1e6;
    }

    const double eps = 1e-12;
    const int kmax = nfft / 2;
    const double df = fs_hz / static_cast<double>(nfft);

    std::vector<double> f_lin(kmax + 1, 0.0);
    for (int k = 0; k <= kmax; ++k) {
        f_lin[k] = k * df;
    }

    auto interp1Linear = [](const std::vector<double>& x,
                            const std::vector<double>& y,
                            double xq) -> double {
        if (x.empty() || y.empty() || x.size() != y.size()) return 0.0;
        if (xq <= x.front()) return y.front();
        if (xq >= x.back()) return y.back();

        auto it = std::lower_bound(x.begin(), x.end(), xq);
        int i1 = static_cast<int>(it - x.begin());
        int i0 = i1 - 1;

        double x0 = x[i0], x1 = x[i1];
        double y0 = y[i0], y1 = y[i1];
        if (x1 <= x0) return y0;

        double t = (xq - x0) / (x1 - x0);
        return y0 + t * (y1 - y0);
    };

    const double fmin = std::max(0.001, df);
    const double fmax = std::min(ref_f2_hz, fs_hz / 2.0);
    const int nLogPts = 200;

    if (fmax <= fmin) {
        std::cerr << "[ERROR] Invalid log-frequency range." << std::endl;
        return 1e6;
    }

    double logf_min = std::log10(fmin);
    double logf_max = std::log10(fmax);
    double numerator = 0.0;
    double denominator = 0.0;

    for (int i = 0; i < nLogPts; ++i) {
        double t = (nLogPts == 1) ? 0.0 : static_cast<double>(i) / static_cast<double>(nLogPts - 1);
        double freq = std::pow(10.0, logf_min + t * (logf_max - logf_min));

        double simVal = interp1Linear(f_lin, simPSD, freq);
        double targetVal = interp1Linear(f_lin, targetPSD, freq);
        double weight = weight_default;

        if (freq >= low_f1_hz && freq <= low_f2_hz) {
            weight = weight_low_freq;
        } else if (freq >= theta_f1_hz && freq <= theta_f2_hz) {
            weight = weight_theta;
        } else if (freq >= gamma_f1_hz && freq <= gamma_f2_hz) {
            weight = weight_gamma;
        }

        double diff = simVal - targetVal;
        numerator += weight * diff * diff;
        denominator += targetVal * targetVal;
    }

    if (!std::isfinite(denominator) || denominator <= eps) {
        std::cerr << "[ERROR] NMSE denominator is invalid." << std::endl;
        return 1e6;
    }

    return numerator / (denominator + eps);
}

}  // namespace hippomodel
