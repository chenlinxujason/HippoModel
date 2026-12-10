#include "hippomodel/analysis/Correlation.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <random>
#include <unordered_map>
#include <vector>

namespace hippomodel {
namespace {

bool isSelectedNeuron(const std::vector<int>& selected, int neuronId) {
    return std::binary_search(selected.begin(), selected.end(), neuronId);
}

// Pearson Correlation Coefficient (zero lag)
double pearsonCorrZeroLag(const std::vector<float>& a, const std::vector<float>& b) {
    const int L = static_cast<int>(a.size());
    if (static_cast<int>(b.size()) != L || L <= 2) {
        return std::numeric_limits<double>::quiet_NaN();
    }

    double ma = 0.0;
    double mb = 0.0;
    for (int i = 0; i < L; ++i) {
        ma += a[i];
        mb += b[i];
    }
    ma /= static_cast<double>(L);
    mb /= static_cast<double>(L);

    double num = 0.0;
    double da = 0.0;
    double db = 0.0;
    for (int i = 0; i < L; ++i) {
        const double xa = static_cast<double>(a[i]) - ma;
        const double xb = static_cast<double>(b[i]) - mb;
        num += xa * xb;
        da += xa * xa;
        db += xb * xb;
    }

    const double den = std::sqrt(da * db);
    if (den <= 0.0) {
        return std::numeric_limits<double>::quiet_NaN();
    }
    return num / den;
}

}  // namespace

// Shuffle active neurons, split them into K groups, bin spikes, calculate
// mean absolute zero-lag correlation across all group pairs, then average
// the result across shuffles.
double dvSliceCorrMeanAbsZeroLagRandom(
    SpikeMonitor* mon,
    const std::vector<float>& dv_mm,
    const std::vector<int>& selectedNeuronIds,
    int K,
    int bin_ms,
    int T0_ms,
    int T1_ms,
    int nShuffle,
    double dv_ymin_mm,
    double dv_ymax_mm,
    bool* measurement_valid)
{
    if (measurement_valid) *measurement_valid = false;
    if (!mon || dv_mm.empty() || T1_ms <= T0_ms || bin_ms <= 0) return 1.0;
    if (nShuffle <= 0) return 1.0;

    const int nbins = static_cast<int>(std::ceil((T1_ms - T0_ms) / static_cast<double>(bin_ms)));
    if (nbins <= 2) return 1.0;

    const auto spikes2D = mon->getSpikeVector2D();

    std::vector<int> activeNids;
    activeNids.reserve(spikes2D.size());

    std::unordered_map<int, std::vector<int>> binsByNid;
    binsByNid.reserve(spikes2D.size());

    for (int nid = 0; nid < static_cast<int>(spikes2D.size()); ++nid) {
        if (nid >= static_cast<int>(dv_mm.size())) break;
        if (!selectedNeuronIds.empty() && !isSelectedNeuron(selectedNeuronIds, nid)) continue;

        const double y = static_cast<double>(dv_mm[nid]);
        if (y < dv_ymin_mm || y >= dv_ymax_mm) continue;

        std::vector<int> bins;
        bins.reserve(64);

        for (int t_ms : spikes2D[nid]) {
            if (t_ms < T0_ms || t_ms >= T1_ms) continue;
            const int b = (t_ms - T0_ms) / bin_ms;
            if (b >= 0 && b < nbins) bins.push_back(b);
        }

        if (!bins.empty()) {
            activeNids.push_back(nid);
            binsByNid.emplace(nid, std::move(bins));
        }
    }

    const int M = static_cast<int>(activeNids.size());
    if (M < 2 || K <= 1) return 1.0;
    K = std::min(K, M);

    auto computeOneShuffle = [&](int seed) -> double {
        std::vector<int> perm = activeNids;
        std::mt19937 rng(static_cast<std::uint32_t>(seed));
        std::shuffle(perm.begin(), perm.end(), rng);

        const int base = M / K;
        const int extra = M % K;
        std::vector<std::vector<float>> X(K, std::vector<float>(nbins, 0.0f));

        int idx = 0;
        for (int g = 0; g < K; ++g) {
            const int ng = base + ((g < extra) ? 1 : 0);
            if (ng <= 0) continue;

            for (int t = 0; t < ng; ++t) {
                const int nid = perm[idx++];
                const auto it = binsByNid.find(nid);
                if (it == binsByNid.end()) continue;
                for (int b : it->second) X[g][b] += 1.0f;
            }
        }

        double sum = 0.0;
        int cnt = 0;
        for (int i = 0; i < K; ++i) {
            for (int j = i + 1; j < K; ++j) {
                const double r = pearsonCorrZeroLag(X[i], X[j]);
                if (std::isfinite(r)) {
                    sum += std::abs(r);
                    ++cnt;
                }
            }
        }

        if (cnt == 0) return std::numeric_limits<double>::quiet_NaN();
        return sum / static_cast<double>(cnt);
    };

    double acc = 0.0;
    int nOK = 0;
    for (int ss = 1; ss <= nShuffle; ++ss) {
        const double mr = computeOneShuffle(ss);
        if (std::isfinite(mr)) {
            acc += mr;
            ++nOK;
        }
    }

    if (nOK == 0) return 1.0;
    if (measurement_valid) *measurement_valid = true;
    return acc / static_cast<double>(nOK);
}

}  // namespace hippomodel
