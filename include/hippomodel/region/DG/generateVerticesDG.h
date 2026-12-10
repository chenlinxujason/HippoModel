#pragma once //must have it!!

//#include <vector>
//#include <cmath>
#include <random>
#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "ProgressiveEI.h" // include Progressive EI algorithm. "ProgressiveEI" already include <cmath> and <vector>

#include "hippomodel/optimizer/DGCorrelationGuidance.h"

// ###############################################################################
// NOTE (2026-12-09): The connection names (DGConnectionNames) and the global initial vertex
// (inputVertices) were removed. The parameter names now come from DGConnectionSetup.cpp
// (listDGConnections()) and are passed to generateVertices_GDshift(); the initial vertex
// (all scaling factors = 1.0) is made in OptimizeWorkflow.cpp.
// ###############################################################################

// ###############################################################################
// generateVertices: randomly sampl from low to upper bound
// ###############################################################################
inline std::vector<std::vector<double>> generateVertices(
    const std::vector<std::vector<double>>& inputVertices,
    int numVertices,
    int seed,
    const std::vector<double>& lowerBounds,
    const std::vector<double>& upperBounds)
{
    if (inputVertices.empty())
        throw std::runtime_error("Error: inputVertices is empty.");

    const size_t n = inputVertices[0].size();
    if (lowerBounds.size() != n || upperBounds.size() != n)
        throw std::runtime_error("Error: lowerBounds and upperBounds must have the same size as the initial vertex.");

    for (size_t i = 1; i < inputVertices.size(); ++i)
        if (inputVertices[i].size() != n)
            throw std::runtime_error("Error: Not all input vertices have the same number of parameters as the first vertex.");

    std::vector<std::vector<double>> allVertices = inputVertices;

    const int alreadyProvided = static_cast<int>(inputVertices.size());
    if (numVertices <= alreadyProvided) {
        allVertices.resize(std::max(0, numVertices));
        return allVertices;
    }

    std::mt19937 generator(seed);
    
    const std::vector<double>& init0 = inputVertices[0];

    //-----------------------------------------------------------------------
    //[0.3, 3.0], log-uniform
    //-----------------------------------------------------------------------
    /*
    while (static_cast<int>(allVertices.size()) < numVertices) {
        std::vector<double> v = init0;
        std::uniform_real_distribution<double> d(std::log(0.6), std::log(6.0));
        for (size_t i = 0; i < n; ++i) {
            double m = std::exp(d(generator));   // [0.3, 3.0], log-uniform
            double val = init0[i] * m;
            // If you want clamping, uncomment the next line:
            // val = std::min(upperBounds[i], std::max(lowerBounds[i], val));
            v[i] = val;
        }
        allVertices.push_back(std::move(v));
    }
    */
    
    //-----------------------------------------------------------------------
    //[0.3, 3.0], log-uniform END
    //-----------------------------------------------------------------------
    
    //-----------------------------------------------------------------------
    //Generate vertices uniformly within [lowerBounds[i], upperBounds[i]]
    //-----------------------------------------------------------------------
    
    while (static_cast<int>(allVertices.size()) < numVertices) {
        std::vector<double> v(n);
        for (size_t i = 0; i < n; ++i) {
            double lo = lowerBounds[i];
            double hi = upperBounds[i];
            if (!(lo < hi))
                throw std::runtime_error("Error: lowerBounds must be < upperBounds for all parameters.");
            std::uniform_real_distribution<double> dist(lo, hi);
            v[i] = dist(generator);
        }
        allVertices.push_back(std::move(v));
    }
    
    //-----------------------------------------------------------------------
    //Generate vertices uniformly within [lowerBounds[i], upperBounds[i]] END
    //-----------------------------------------------------------------------

    return allVertices;
}

// ###############################################################################
// generateVertices_GDshift: GD-shifted Gaussian sampling around inputVertices[0]
// ###############################################################################
inline std::vector<std::vector<double>> generateVertices_GDshift(
    const std::function<double(const std::vector<double>&, bool)>& func, // add
    const std::vector<std::vector<double>>& inputVertices, //base
    int numVertices,
    int seed, // include random seed for vertex generation and debug
    const std::vector<double>& lowerBounds,
    const std::vector<double>& upperBounds,
    std::vector<std::vector<double>>& outVertices,
    std::vector<double>& outObjValues,
    const std::vector<std::string>& parameterNames // NEW (2026-12-09): connection name of each parameter
    //double shiftDelta // = 0.3 //shift amount, fix as 0.3
    )
{
    if (inputVertices.empty())
        throw std::runtime_error("Error: inputVertices is empty.");

    const size_t n = inputVertices[0].size();
    std::mt19937 rng(seed);
    std::normal_distribution<double> N01(0.0, 1.0);
    
    // Retrieve EI balancing info from ProgressiveEI
    const auto& types = opt::ProgressiveEI::GetTypes();   // use ProgressiveEI
    const auto& frmap = opt::ProgressiveEI::GetFiringRates(); // use ProgressiveEI
    
    if (lowerBounds.size() != n || upperBounds.size() != n)
        throw std::runtime_error("Error: lowerBounds and upperBounds must have the same size as the initial vertex.");

    for (size_t i = 1; i < inputVertices.size(); ++i)
        if (inputVertices[i].size() != n)
            throw std::runtime_error("Error: Not all input vertices have the same number of parameters as the first vertex.");

    std::vector<std::vector<double>> allVertices = inputVertices;

    const int alreadyProvided = static_cast<int>(inputVertices.size());
    if (numVertices <= alreadyProvided) {
        allVertices.resize(std::max(0, numVertices));
        return allVertices;
    }

    auto sgn = [](double v)->int { return (v > 0.0) - (v < 0.0); };

    // -------------------------------------------------------------------------
    // Precompute firing rate band info for each parameter index
    // -------------------------------------------------------------------------
    std::vector<double> F_low(n, 0.0), F_high(n, 0.0);
    for (const auto& kv : types) {
        const opt::NeuronType& T = kv.second;
        for (int k : T.ExcIndices)
            if (k >= 0 && static_cast<size_t>(k) < n) {
                F_low[k] = T.FiringRateLow;
                F_high[k] = T.FiringRateHigh;
            }
        for (int k : T.InhIndices)
            if (k >= 0 && static_cast<size_t>(k) < n) {
                F_low[k] = T.FiringRateLow;
                F_high[k] = T.FiringRateHigh;
            }
    }

    const std::vector<double>& x0 = inputVertices[0];
    outVertices.clear();
    outObjValues.clear();

    // DGMC outgoing projections are excitatory MC source projections.
    // These indices are handled together for source-level DG_MC EI bias and DGGC correlation guidance.
    std::vector<int> dgmcProjectionIndices;
    for (size_t k = 0; k < parameterNames.size() && k < n; ++k) {
        if (parameterNames[k].rfind("DGMC_", 0) == 0) {
            dgmcProjectionIndices.push_back(static_cast<int>(k));
        }
    }

    // NEW (2026-12-09): LEC/MEC pairs found by name instead of fixed indices: LEC_<target> with
    // MEC_<target> (CA1: LEC3_<target> with MEC3_<target>), in parameter order. A LEC connection
    // without the matching MEC connection (or the reverse) is not limited.
    std::vector<std::pair<int, int>> ecPairs;
    for (size_t a = 0; a < parameterNames.size() && a < n; ++a) {
        const std::string& name = parameterNames[a];
        std::string partner;
        if (name.rfind("LEC3_", 0) == 0) partner = "MEC3_" + name.substr(5);
        else if (name.rfind("LEC_", 0) == 0) partner = "MEC_" + name.substr(4);
        else continue;
        const auto it = std::find(parameterNames.begin(), parameterNames.end(), partner);
        if (it != parameterNames.end() && static_cast<size_t>(it - parameterNames.begin()) < n)
            ecPairs.emplace_back(static_cast<int>(a), static_cast<int>(it - parameterNames.begin()));
    }

    // -------------------------------------------------------------------------
    // Generate new vertices
    // -------------------------------------------------------------------------
    while (static_cast<int>(allVertices.size()) < numVertices) {
        
        //std::vector<double> x = x0;// start with the first vertex
        std::vector<double> x = allVertices.back(); // start with the latest vertex

        // -------------------------------------------------------------------------
        // Compute direction score for each parameter based on CURRENT FR position.
        // - Inside band: 80% chance to move (random direction), 20% chance hold.
        // - Outside band: same direction logic as before (push back toward band).
        // -------------------------------------------------------------------------
        std::vector<double> dirScore(n, 0.0);
        std::vector<double> f(n, 0.0); // current firing rate per parameter index (copied from frmap by type)

        std::uniform_real_distribution<double> U01(0.0, 1.0);
        
        double p_move = 0.9; // 90% chance to move (45% up and 45% down), 10% chance hold

        for (const auto& kv : types) {
            const opt::NeuronType& T = kv.second; // use ProgressiveEI
            auto itFR = frmap.find(T.name);
            if (itFR == frmap.end()) continue;

            const double fr = itFR->second;

            // store FR for indices belonging to this type (used later for normalized distance)
            for (int k : T.ExcIndices) if (k >= 0 && static_cast<size_t>(k) < n) f[k] = fr;
            for (int k : T.InhIndices) if (k >= 0 && static_cast<size_t>(k) < n) f[k] = fr;

            if (fr < T.FiringRateLow) {
                // FR below lower bound: increase Exc, decrease Inh
                for (int k : T.ExcIndices) if (k >= 0 && static_cast<size_t>(k) < n) dirScore[k] += 1.0;
                for (int k : T.InhIndices) if (k >= 0 && static_cast<size_t>(k) < n) dirScore[k] -= 1.0;
            } 
            else if (fr > T.FiringRateHigh) {
                // FR above upper bound: decrease Exc, increase Inh
                for (int k : T.ExcIndices) if (k >= 0 && static_cast<size_t>(k) < n) dirScore[k] -= 1.0;
                for (int k : T.InhIndices) if (k >= 0 && static_cast<size_t>(k) < n) dirScore[k] += 1.0;
            }
            else {
                // FR within band
                if (U01(rng) < p_move) {
                    // random direction: +1 means "increase FR" (Exc up, Inh down; -1 means "decrease FR" (Exc down, Inh up)
                    // p_move*50% move up, p_move*50% move down
                    const double s = (U01(rng) < 0.5) ? +1.0 : -1.0;

                    for (int k : T.ExcIndices) if (k >= 0 && static_cast<size_t>(k) < n) dirScore[k] += s;
                    for (int k : T.InhIndices) if (k >= 0 && static_cast<size_t>(k) < n) dirScore[k] -= s;
                }
            }
        }

        // -------------------------------------------------------------------------
        // Source-level DGMC projection rule.
        // This explicitly handles all outgoing DGMC_* projections as a shared MC source axis:
        // DGMC_DGGC, DGMC_DGMC, DGMC_DGAAC, DGMC_DGBC, DGMC_DGHICAP, DGMC_DGHIPP.
        // -------------------------------------------------------------------------
        auto itDGMCType = types.find("DG_MC");
        auto itDGMCFR = frmap.find("DG_MC");
        if (itDGMCType != types.end() && itDGMCFR != frmap.end()) {
            const opt::NeuronType& Tmc = itDGMCType->second;
            const double frMC = itDGMCFR->second;
            double mcSourceDir = 0.0;

            if (frMC < Tmc.FiringRateLow) {
                mcSourceDir = +1.0; // MC FR too low: increase DGMC outgoing excitation
            } else if (frMC > Tmc.FiringRateHigh) {
                mcSourceDir = -1.0; // MC FR too high: decrease DGMC outgoing excitation
            } else if (U01(rng) < p_move) {
                mcSourceDir = (U01(rng) < 0.5) ? +1.0 : -1.0;
            }

            if (mcSourceDir != 0.0) {
                for (int k : dgmcProjectionIndices) {
                    if (k >= 0 && static_cast<size_t>(k) < n) {
                        dirScore[k] += mcSourceDir;
                        f[k] = frMC;
                        F_low[k] = Tmc.FiringRateLow;
                        F_high[k] = Tmc.FiringRateHigh;
                    }
                }
            }
        }

        // -------------------------------------------------------------------------
        // Correlation-guided DGMC projection rule.
        // If DGGC correlation is too large, decrease DGMC projections (left-shift kernel).
        // If DGGC correlation is too low, increase DGMC projections (right-shift kernel).
        // -------------------------------------------------------------------------
        double currentCorrMeanAbs = 0.0;
        double targetCorrMeanAbs = 0.0;
        if (opt::DGCorrelationGuidance::Get(currentCorrMeanAbs, targetCorrMeanAbs)) {
            const double corrDeadband = 0.03 * targetCorrMeanAbs; // avoid flipping direction for tiny corr noise
            double corrDir = 0.0;

            if (currentCorrMeanAbs > targetCorrMeanAbs + corrDeadband) {
                corrDir = -1.0; // correlation too large: decrease DGMC projections
            } else if (currentCorrMeanAbs < targetCorrMeanAbs - corrDeadband) {
                corrDir = +1.0; // correlation too low: increase DGMC projections
            }

            if (corrDir != 0.0) {
                const double corrWeight = 2.0; // make correlation guidance strong enough to override one weak FR vote
                for (int k : dgmcProjectionIndices) {
                    if (k >= 0 && static_cast<size_t>(k) < n) {
                        dirScore[k] += corrWeight * corrDir;
                    }
                }
            }
        }

        for (size_t j = 0; j < n; ++j) {
            const double L = lowerBounds[j];
            const double U = upperBounds[j];
            if (!(L < U)) { x[j] = L; continue; }

            const int dir = sgn(dirScore[j]);

            //----------------------------------------------------------------
            // Shift Gaussian Kernel mean based on firing rate (sgn sign)
            //----------------------------------------------------------------

            // shift amount based on how far FR is from the nearest violated bound
            //* Use normalized distance thresholds: d = |fr - bound| / (high - low); 
            // i.e, if a type’s band is narrow (0.4–0.9, width=0.5), being 0.5 Hz away is huge, d=1; if a type’s band is wide (15–30, width=15), being 0.5 Hz away is tiny, d=0.033
            // small: d<0.25; medium: 0.25-0.75; large, d>0.75
            const double dMed   = 0.35;  // 0.25, normalized distance thresholds
            const double dLarge = 0.85;//0.8, normalized distance thresholds

            double scale = 1.1; // default (will be overridden below if needed)

            if (dir != 0) {
                double d = 0.0;
                double span = F_high[j] - F_low[j];
                if (span < 1e-9) span = 1e-9;

                const bool inBand = (f[j] >= F_low[j] && f[j] <= F_high[j]);

                if (!inBand) {// outside the bound
                    if (f[j] < F_low[j])       d = (F_low[j] - f[j]) / span;
                    else if (f[j] > F_high[j]) d = (f[j] - F_high[j]) / span;

                    if (d >= dLarge)      scale = 1.25;//1.25
                    else if (d >= dMed)   scale = 1.15;//1.15
                    else                  scale = 1.1;//1.1
                } else {
                    // within bound: fixed shift amount = 1.12; 
                    scale = 1.12;
                }
            }

            double mu = x[j];//x[j] start from last vertex 1
            
            // Direction from GD: +1 => increase (EXC up, INH down), -1 => decrease (EXC down, INH up), 0 => hold
            if (dir > 0)      mu = x[j] * scale;// right shift
            else if (dir < 0) mu = x[j] / scale;// left shift
            else              mu = x[j];// no shift
                     
            mu = std::min(std::max(mu, L), U);// clamp to valid bounds
            
            //----------------------------------------------------
            // Gaussian kernel width: 15% Gaussian sampling band
            //----------------------------------------------------
            const double delta = 0.15; // δ, 15% band (15% around mu)
            const double sigma = 0.5 * delta * mu; // Sigma is Gaussian width. Choose Gaussian width Sigma = mu * delta /2 such that mu ± 2sigma ≈ [μ(1±delta)], it makes +/-2sigma region matched desired +/- delta (δ, 15%) band
            double bandLo = std::max(L, mu * (1.0 - delta));
            double bandHi = std::min(U, mu * (1.0 + delta));
            if (bandLo > bandHi) std::swap(bandLo, bandHi);

            // sample within band
            // Each draw has 95% sample within the Gaussian kernel (mu with delta width, 15%)
            // We try multiple times to make sure the sample will drop within this Gaussian kernel.
            // The probability that 8 times will all fall outside the kernel is: (1-95%)^8, near 0 
            double v = mu;
            bool accepted = false;
            for (int tries = 0; tries < 8; ++tries) { // tries 8 times
                double cand = mu + sigma * N01(rng);
                if (cand >= bandLo && cand <= bandHi) {
                    v = cand;
                    accepted = true;
                    break;
                }
            }

            // If we didn’t hit the band in a few tries, project into it
            if (!accepted) {
                v = std::min(std::max(mu, bandLo), bandHi);
            }

            x[j] = v;
        }
        
        // ------------------------------------------------------------------------------------
        // Prevent LEC/MEC connection's weight differ a lot: 
        // If LEC/MEC differ by more than 1.5×, reduce the larger one to 1.5× the smaller one.
        // For instance, LEC-GC=2, MEC-GC=11, then geometricMean = sqrt(2×11)≈5
        // And then, since sqrt(1.5)≈1.225, then LEC-GC=5/1.225≈4.48; MEC-GC=5*1.225≈6.73
        // ------------------------------------------------------------------------------------
        const double EC_PAIR_MAX_RATIO = 20.0;// default 1.6; can try lower so MEC/LEC more similar, or larger 10.0; conduction velocity. v(LEC)=4.25v(MEC)

        auto clampParam = [&](int k, double v) {
            return std::min(std::max(v, lowerBounds[k]), upperBounds[k]);
        };

        auto limitPair = [&](int i, int j) {
            if (x[i] <= 0.0 || x[j] <= 0.0) {
                return;
            }

            const double ratio = x[i] / x[j];

            if (ratio <= EC_PAIR_MAX_RATIO && ratio >= 1.0 / EC_PAIR_MAX_RATIO) {
                return;
            }

            const double geometricMean = std::sqrt(x[i] * x[j]);
            const double sqrtRatio = std::sqrt(EC_PAIR_MAX_RATIO);

            if (ratio > EC_PAIR_MAX_RATIO) {
                x[i] = clampParam(i, geometricMean * sqrtRatio);
                x[j] = clampParam(j, geometricMean / sqrtRatio);
            } else {
                x[i] = clampParam(i, geometricMean / sqrtRatio);
                x[j] = clampParam(j, geometricMean * sqrtRatio);
            }
        };

        // LEC/MEC pairs (see ecPairs above)
        for (const auto& pair : ecPairs) limitPair(pair.first, pair.second);

        // evaluate objective
        double fval = func(x, /*count*/false);

        allVertices.push_back(x);
        
        outVertices.push_back(x);
        
        outObjValues.push_back(fval);
    }

    return allVertices;
}


