#pragma once

// NOTE (2026-12-10, rebuild simplex) Simplex rebuilds use the simulation seed to sample around the best vertex.
// Rebuild-simplex trigger for the Nelder-Mead optimizers (NelderMead.h, NelderMead_AllEI.h, NelderMead_BestEI.h),
// set in [optimizer] of hippomodel_optimization.toml:
//   rebuild_simplex_trigger = "ON" | "OFF"
//   rebuild_improvement_below_percent = x
//   rebuild_K_iterations = K
//   rebuild_jitter_sigma = sigma
// When the best loss has improved by less than x% over the last K NM iterations, the next NM iteration
// rebuilds the simplex: the best vertex is kept and every other vertex is replaced by
//   best * exp(z) per scaling factor, clipped to its bounds, with z drawn independently
//   from a normal distribution with mean 0 and standard deviation sigma,
// and evaluated. The rebuild counts as one NM iteration, and the K-iteration window starts again after it.
// The stopping rule is unchanged (best loss <= tolerance, or max_iterations).

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <deque>
#include <initializer_list>
#include <iterator>
#include <random>
#include <vector>

static const double kNMRebuildJitterSigma = 0.3;   // default sigma: one SD is x1.35 (+35%) up or x0.74 (-26%) down

struct NMRebuildOptions {
    bool enabled = false;
    double improvement_below_percent = 1.0;   // x
    int k_iterations = 12;             // K
    double jitter_sigma = kNMRebuildJitterSigma;   // rebuilt vertex = best * exp(N(0, jitter_sigma))
    std::uint64_t seed = 0;                 // random generator for the rebuilt vertices
};

// Exact sign of a*b + c*d + e*f + ... for doubles given as pairs {a, b, c, d, ...} (no overflow or
// underflow assumed). Each product is split exactly into p + err with std::fma, and the terms are summed
// into a nonoverlapping floating-point expansion (Shewchuk's Grow-Expansion with Two-Sum), whose largest
// nonzero component has the sign of the exact sum. Requires IEEE double arithmetic (no -ffast-math).
inline int nmExactSignOfSum(std::initializer_list<double> pairs) {
    std::vector<double> terms;
    for (auto it = pairs.begin(); it != pairs.end() && std::next(it) != pairs.end(); it += 2) {
        const double p = it[0] * it[1];
        terms.push_back(p);
        terms.push_back(std::fma(it[0], it[1], -p));   // exact rounding error of the product
    }
    std::vector<double> expansion;                     // increasing magnitude, nonoverlapping
    for (double q : terms) {
        std::vector<double> next;
        for (double e : expansion) {
            const double s = q + e;                    // Two-Sum: s + err == q + e exactly
            const double bv = s - q;
            const double err = (q - (s - bv)) + (e - bv);
            if (err != 0.0) next.push_back(err);
            q = s;
        }
        if (q != 0.0) next.push_back(q);
        expansion.swap(next);
    }
    if (expansion.empty()) return 0;
    return expansion.back() > 0.0 ? 1 : -1;
}

// Keeps the best loss after each NM iteration since the start (or the last rebuild).
class NMStallDetector {
public:
    explicit NMStallDetector(const NMRebuildOptions* options)
        : enabled_(options && options->enabled && options->k_iterations >= 1),
          percent_(options ? options->improvement_below_percent : 0.0),
          window_(options ? options->k_iterations : 0) {}

    bool enabled() const { return enabled_; }

    // Call with the best loss after the initial simplex, and again after every rebuild.
    void reset(double best) { history_.assign(1, best); }

    // Call with the best loss after every NM iteration. True when the best loss improved by less than
    // percent_ % over the last window_ iterations (a loss that is not finite never triggers).
    bool stalled(double best) {
        if (!enabled_) return false;
        history_.push_back(best);
        if (history_.size() <= static_cast<size_t>(window_)) return false;
        while (history_.size() > static_cast<size_t>(window_) + 1) history_.pop_front();
        const double old = history_.front();
        if (!std::isfinite(old) || !std::isfinite(best) || old == 0.0) return false;
        // "Less than x%": (old - best) / |old| < x / 100, i.e. 100*old - 100*best - x*|old| < 0, evaluated
        // exactly for the stored double values (no rounding decides the result; see nmExactSignOfSum).
        return nmExactSignOfSum({100.0, old, 100.0, -best, percent_, -std::abs(old)}) < 0;
    }

private:
    bool enabled_;
    double percent_;
    int window_;
    std::deque<double> history_;
};

// One rebuilt vertex in x-space: each positive factor of the best point times exp(N(0, sigma)),
// clipped to [L, U]. A factor <= 0 (not used by the hippocampus bounds) is jittered additively.
inline std::vector<double> nmRebuildVertex(const std::vector<double>& best, const std::vector<double>& L,
                                           const std::vector<double>& U, std::mt19937_64& rng,
                                           double sigma = kNMRebuildJitterSigma) {
    if (!std::isfinite(sigma) || sigma <= 0.0) sigma = kNMRebuildJitterSigma;   // the config already requires sigma > 0
    std::normal_distribution<double> normal(0.0, sigma);
    std::vector<double> x(best.size());
    for (size_t j = 0; j < best.size(); ++j) {
        const double step = normal(rng);
        x[j] = (best[j] > 0.0) ? best[j] * std::exp(step) : best[j] + step;
        x[j] = std::max(L[j], std::min(U[j], x[j]));
    }
    return x;
}
