// ProgressiveEI.h - excitatory-inhibitory balancing
#pragma once
#include <vector>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <functional>
#include <iostream>
#include <cmath>
#include <algorithm>
#include <stdexcept>

namespace opt {

struct EIResult {
    std::vector<double> x;
    double f;
    // NOTE (2026-12-06, EI convergence flag)
    // Record the band test from the evaluation that produced x. If its rates were in band,
    // Nelder-Mead skips that point as a future EI start.
    bool frWithinBands = false;
};

struct NeuronType {
    std::string name;
    double FiringRateLow = 0.0;
    double FiringRateHigh = 0.0;
    std::vector<int> ExcIndices; // indices in x[]
    std::vector<int> InhIndices; // indices in x[]
};

class ProgressiveEI {
public:
static void SetEIVertexIndex(int idx) { EIVertexIndex() = idx; }
static int  GetEIVertexIndex()        { return EIVertexIndex(); }

// These two for Gradient-based Operation shifted kernel
static const std::unordered_map<std::string, NeuronType>& GetTypes()       { return Types(); }
static const std::unordered_map<std::string, double>&     GetFiringRates() { return LastFR(); }


    static void RegisterNeuronType(
        const std::string& name,
        double firingRateLow,
        double firingRateHigh,
        const std::vector<int>& excIdx,
        const std::vector<int>& inhIdx = {}  // default empty, so that we can handle Exc only or Inh only connections
        )
    {
        NeuronType nt;
        nt.name = name;
        nt.FiringRateLow  = firingRateLow;
        nt.FiringRateHigh = firingRateHigh;
        nt.ExcIndices = excIdx;
        nt.InhIndices = inhIdx;
        Types()[name] = nt;
    }

    // Publish mean FR per-pop from your objective()
    static void UpdateFiringRate(const std::string& name, double meanHz) {
        LastFR()[name] = meanHz;
    }

    // NOTE (2026-12-07, initial simplex band status)
    // True when every registered population with a published rate is inside its inclusive band (a NaN
    // or infinite rate fails): the same test as Run's. Call it right after an evaluation.
    static bool LastRatesWithinBands() {
        for (const auto& kv : Types()) {
            const auto itFR = LastFR().find(kv.second.name);
            if (itFR == LastFR().end()) continue;
            const double fr = itFR->second;
            if (!std::isfinite(fr) || fr > kv.second.FiringRateHigh || fr < kv.second.FiringRateLow) return false;
        }
        return true;
    }

    // Select which original x-vertex Gradient Operation will “stick to”
    static void SelectReferenceVertex(const std::vector<double>& xref) { RefX() = xref; }
    static const std::vector<double>& GetReferenceX() { return RefX(); }

    // Gradient Operation loop in x-space (no reparameterization here)
    static EIResult Run(
    const std::function<double(const std::vector<double>&, bool)>& obj,
    const std::vector<double>& x0,
    int localIters,
    const std::vector<double>& lowerBounds,
    const std::vector<double>& upperBounds,
    double up = 1.1,
    double dn = 1 / 1.1
    )
{
    if (lowerBounds.size() != x0.size() || upperBounds.size() != x0.size()) {
        throw std::invalid_argument("ProgressiveEI::Run: bounds must match the parameter count.");
    }
    if (!std::isfinite(up) || !std::isfinite(dn) || up <= 0.0 || dn <= 0.0) {
        throw std::invalid_argument("ProgressiveEI::Run: adjustment factors must be finite and positive.");
    }
    for (size_t i = 0; i < x0.size(); ++i) {
        if (std::isnan(lowerBounds[i]) || std::isnan(upperBounds[i]) ||
            lowerBounds[i] > upperBounds[i] ||
            (std::isinf(lowerBounds[i]) && lowerBounds[i] > 0.0) ||
            (std::isinf(upperBounds[i]) && upperBounds[i] < 0.0)) {
            throw std::invalid_argument("ProgressiveEI::Run: invalid parameter bounds at index " + std::to_string(i));
        }
    }
    const auto enforceBounds = [&](std::vector<double>& candidate) {
        for (size_t i = 0; i < candidate.size(); ++i) {
            if (!std::isfinite(candidate[i])) {
                throw std::invalid_argument("ProgressiveEI::Run: nonfinite parameter at index " + std::to_string(i));
            }
            candidate[i] = std::max(lowerBounds[i], std::min(upperBounds[i], candidate[i]));
        }
    };
    std::vector<double> boundedStart = x0;
    enforceBounds(boundedStart);

    // NEW (2026-12-06, EI convergence flag)
    // Apply the EI loop's inclusive band limits to registered populations with published rates.
    // A NaN or infinite rate fails the test. LastFR() retains earlier values, so DG, CA3 and
    // CA1 publish every registered population's rate after each evaluation.
    const auto lastRatesWithinBands = []() {
        for (const auto& kv : Types()) {
            const auto itFR = LastFR().find(kv.second.name);
            if (itFR == LastFR().end()) continue;
            const double fr = itFR->second;
            if (!std::isfinite(fr) || fr > kv.second.FiringRateHigh || fr < kv.second.FiringRateLow) return false;
        }
        return true;
    };

    // Evaluate starting point. In the NM wrapper, obj(...) is usually func_quiet,
    // so this still runs with output=false even though the second argument here is true.
    EIResult best{ boundedStart, obj(boundedStart, /*count*/true) };
    best.frWithinBands = lastRatesWithinBands();  // NEW (2026-12-06): save the starting result before any early return

    if (localIters <= 0) {
        return best;
    }

    std::vector<double> x = boundedStart;
    double f = best.f;

    for (int it = 0; it < localIters; ++it) {
        bool allWithin = true;

        for (const auto& kv : Types()) {
            const NeuronType& T = kv.second;

            auto itFR = LastFR().find(T.name);
            if (itFR == LastFR().end()) {
                continue;
            }

            const double fr = itFR->second;

            if (fr > T.FiringRateHigh) {
                scale(x, T.InhIndices, up);
                scale(x, T.ExcIndices, dn);
                allWithin = false;
            } else if (fr < T.FiringRateLow) {
                scale(x, T.ExcIndices, up);
                scale(x, T.InhIndices, dn);
                allWithin = false;
            }
        }

        // If the current candidate already satisfies the FR bounds, return the best objective candidate instead of the final one.
        if (allWithin) {
            return best;
        }

        enforceBounds(x);
        f = obj(x, /*count*/true);
        const bool xWithinBands = lastRatesWithinBands();  // NEW (2026-12-06): read the rates from this evaluation

        if ((std::isfinite(f) && !std::isfinite(best.f)) ||
            (std::isfinite(f) && f < best.f)) {
            best.x = x;
            best.f = f;
            best.frWithinBands = xWithinBands;  // NEW (2026-12-06): keep the flag with the best candidate
        } else if (x == best.x) {
            // NOTE (2026-12-07) A bound can clamp a later step back onto the returned parameters.
            // Keep their lowest loss and latest band flag so Method 1 skips EI if they are now in band.
            best.frWithinBands = xWithinBands;   // latest band observation at the returned parameters
        }
    }

    return best;
}

private:
    static int& EIVertexIndex() { static int g = 0; return g; }
    static void scale(std::vector<double>& x, const std::vector<int>& idx, double factor) {
        for (int k : idx) if (k >= 0 && (size_t)k < x.size()) {
            x[k] *= factor;
            if (x[k] < 0.0) x[k] = 0.0;
        }
    }
    static std::unordered_map<std::string, NeuronType>& Types() { static std::unordered_map<std::string, NeuronType> g; return g; }
    static std::unordered_map<std::string, double>& LastFR()    { static std::unordered_map<std::string, double> g; return g; }
    static std::vector<double>& RefX()                          { static std::vector<double> g; return g; }
};

} // namespace opt

