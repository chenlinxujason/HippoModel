// NOTE (2026-12-07, shared optimizer)
// This header replaces NelderMeadDG.h and NelderMeadCA.h for all three regions.
// The old/ directory preserves both regional headers and their adaptive-coefficient versions.
//
// Method 2 (Best EI): bounded Nelder-Mead with ProgressiveEI (E/I balancing) for DG, CA3 and CA1.
// NelderMead.h / NelderMead_AllEI.h hold method 1 (All EI); include only one of the three headers.
//
// When the stall trigger fires, the next NM iteration keeps the best vertex and evaluates
// bounded replacements for the others. Each regular NM iteration proceeds as follows.
//   1. Start EI from the current best vertex. Skip EI if that vertex already started EI or is an
//      in-band EI result. On the first NM step, CA3 and CA1 start EI from the original vertex labeled 0.
//      EI's best point replaces the worst remaining vertex if it is better (the EI start itself
//      is never replaced). With kMaxEIAttemptsPerLabel > 1 the next attempt restarts from that accepted
//      point. Attempts stop on a duplicate vertex, a failed replacement or an in-band EI result.
//      A duplicate evaluation can improve the stored loss for the matching vertex.
//   2. One NM step (reflection, expansion, contraction or shrink) in the unconstrained z-space;
//      z is mapped into the bounds with a sine transform for boxed parameters.
//   3. The best simplex point so far is printed as "Current Best" and passed to
//      logNMBestSoFarFromCpp, which writes the FR / Corr / Osc of that same evaluation.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <iostream>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "ProgressiveEI.h"
#include "NMRebuildSimplex.h"

extern void logNMBestSoFarFromCpp(int iteration, const std::vector<double>& params, double bestTotal);
extern void logNMInitialVertexFromCpp(int iteration, const std::vector<double>& params, double total);

//##############################################################################################
// Settings. The optimizer executables are built with HIPPOMODEL_REGION_DG, _CA3 or _CA1.
//##############################################################################################
#if defined(HIPPOMODEL_REGION_CA3) || defined(HIPPOMODEL_REGION_CA1)
static const int  kEILocalIters          = 12;    // EI steps per attempt                      (DG: 25)
static const int  kMaxEIAttemptsPerLabel = 3;     // chained EI attempts per NM iteration      (DG: 1)
static const bool kEIFirstStepFromX0     = true;  // first NM step: EI from the first vertex x0 (DG: false)
#else  // DG (also the default for the unit tests)
static const int  kEILocalIters          = 25;    // EI steps per attempt                      (CA3/CA1: 12)
static const int  kMaxEIAttemptsPerLabel = 1;     // chained EI attempts per NM iteration      (CA3/CA1: 3)
static const bool kEIFirstStepFromX0     = false; // first NM step: EI from the first vertex x0 (CA3/CA1: true)
#endif
// Used only when kEIFirstStepFromX0 is true: the first NM step (iteration 2) runs EI once, with more
// steps, from the original first vertex (label 0).
static const int kEILocalIters_FirstNM = 36;
static const int kEI_Attempts_FirstNM  = 1;
static const int kEI_FirstLabel        = 0;

// Nelder-Mead coefficients (fixed; the same for every region).
static const double kNMAlpha = 1.0;   // reflection
static const double kNMGamma = 2.0;   // expansion
static const double kNMRho   = 0.5;   // contraction
static const double kNMSigma = 0.5;   // shrink

//##############################################################################################
// Helpers
//##############################################################################################
inline void printVector(const std::vector<double>& vec, double value) {
    for (const auto& v : vec) std::cout << v << " ";
    std::cout << " with Objective: " << value << std::endl;
}

// Objectives are compared through this key: a NaN loss counts as the worst possible value.
inline double lossKey(double f) { return std::isnan(f) ? std::numeric_limits<double>::infinity() : f; }

inline void clip(std::vector<double>& x, const std::vector<double>& L, const std::vector<double>& U) {
    for (size_t i = 0; i < x.size(); ++i) x[i] = std::max(L[i], std::min(x[i], U[i]));
}

// Index of the first vertex with this label, or -1.
inline int indexOfLabel(const std::vector<int>& labels, int label) {
    for (int i = 0; i < static_cast<int>(labels.size()); ++i)
        if (labels[i] == label) return i;
    return -1;
}

// Index of the worst (largest objective) vertex other than skipIdx.
inline int worstRemainingIndex(const std::vector<std::pair<std::vector<double>, double>>& simplex_pairs, int skipIdx) {
    int worst = -1;
    for (int i = 0; i < static_cast<int>(simplex_pairs.size()); ++i) {
        if (i == skipIdx) continue;
        if (worst < 0 || lossKey(simplex_pairs[i].second) > lossKey(simplex_pairs[worst].second)) worst = i;
    }
    return worst >= 0 ? worst : static_cast<int>(simplex_pairs.size()) - 1;
}

// Sort the simplex by objective (labels move with their vertices) and compute the centroid of all
// vertices except the worst.
inline void updateSimplexAndCentroid(std::vector<std::pair<std::vector<double>, double>>& simplex_pairs,
                                     std::vector<int>& labels, std::vector<double>& centroid) {
    std::vector<size_t> idx(simplex_pairs.size());
    std::iota(idx.begin(), idx.end(), 0);
    std::sort(idx.begin(), idx.end(), [&](size_t a, size_t b) {
        return lossKey(simplex_pairs[a].second) < lossKey(simplex_pairs[b].second);
    });
    std::vector<std::pair<std::vector<double>, double>> sorted(simplex_pairs.size());
    std::vector<int> sortedLabels(simplex_pairs.size());
    for (size_t i = 0; i < idx.size(); ++i) {
        sorted[i] = std::move(simplex_pairs[idx[i]]);
        sortedLabels[i] = labels[idx[i]];
    }
    simplex_pairs.swap(sorted);
    labels.swap(sortedLabels);

    std::fill(centroid.begin(), centroid.end(), 0.0);
    for (size_t i = 0; i + 1 < simplex_pairs.size(); ++i)
        for (size_t j = 0; j < centroid.size(); ++j) centroid[j] += simplex_pairs[i].first[j];
    const double denom = static_cast<double>(std::max<size_t>(1, simplex_pairs.size() - 1));
    for (double& c : centroid) c /= denom;
}

//##############################################################################################
// Bounds reparameterization: NM moves in z-space, the model is evaluated at x(z) inside the bounds.
//##############################################################################################
enum class BoundType : uint8_t { Unbounded, LowerOnly, UpperOnly, Boxed, Fixed };

inline BoundType classify(double L, double U) {
    const bool hasL = std::isfinite(L), hasU = std::isfinite(U);
    if (hasL && hasU) return (L == U) ? BoundType::Fixed : BoundType::Boxed;
    if (hasL) return BoundType::LowerOnly;
    if (hasU) return BoundType::UpperOnly;
    return BoundType::Unbounded;
}

inline double softplus(double z) {               // smooth, >= 0
    if (z > 40) return z;
    if (z < -40) return std::exp(z);
    return std::log1p(std::exp(z));
}
inline double inv_softplus(double y) {           // inverse of softplus on y > 0
    const double yy = std::max(y, 1e-12);
    if (yy > 40) return yy;
    return std::log(std::exp(yy) - 1.0);
}

// Boxed: x = L + (U - L) * (sin(z) + 1) / 2 with z clamped to (-pi/2, pi/2). When every vertex crosses
// the same limit they map to the same bound (see unittest/README.md, "Boxed parameters").
inline double map_z_to_x(double z, double L, double U, BoundType t) {
    switch (t) {
        case BoundType::Boxed: {
            const double eps = 1e-12;
            const double zc = std::max(-M_PI_2 + eps, std::min(M_PI_2 - eps, z));
            return L + (U - L) * (std::sin(zc) + 1.0) * 0.5;
        }
        case BoundType::LowerOnly: return L + softplus(z);
        case BoundType::UpperOnly: return U - softplus(z);
        case BoundType::Unbounded: return z;
        case BoundType::Fixed:     return L;
    }
    return z;
}

inline double map_x_to_z(double x, double L, double U, BoundType t) {
    switch (t) {
        case BoundType::Boxed: {
            const double eps = 1e-12;
            const double w = std::max(eps, std::min(1.0 - eps, (x - L) / (U - L)));
            return std::asin(2.0 * w - 1.0);
        }
        case BoundType::LowerOnly: return inv_softplus(x - L);
        case BoundType::UpperOnly: return inv_softplus(U - x);
        case BoundType::Unbounded: return x;
        case BoundType::Fixed:     return 0.0;
    }
    return x;
}

inline std::vector<double> z_to_x_vec(const std::vector<double>& z, const std::vector<double>& L,
                                      const std::vector<double>& U, const std::vector<BoundType>& bt) {
    std::vector<double> x(z.size());
    for (size_t j = 0; j < z.size(); ++j) x[j] = map_z_to_x(z[j], L[j], U[j], bt[j]);
    return x;
}

inline std::vector<double> x_to_z_vec(const std::vector<double>& x, const std::vector<double>& L,
                                      const std::vector<double>& U, const std::vector<BoundType>& bt) {
    std::vector<double> z(x.size());
    for (size_t j = 0; j < x.size(); ++j) z[j] = map_x_to_z(x[j], L[j], U[j], bt[j]);
    return z;
}

// True when two parameter vectors are equal within a relative tolerance (for roundoff). The loss cannot
// be used for this: re-simulating the same parameters gives a different loss.
inline bool sameParameters(const std::vector<double>& a, const std::vector<double>& b, double relTol = 1e-9) {
    if (a.size() != b.size()) return false;
    for (size_t j = 0; j < a.size(); ++j) {
        const double scale = std::max(1.0, std::max(std::fabs(a[j]), std::fabs(b[j])));
        if (!(std::fabs(a[j] - b[j]) <= relTol * scale)) return false;
    }
    return true;
}

//##############################################################################################
// Nelder-Mead with EI
//##############################################################################################
// simplex: initial vertices in x-space. initObj: their objectives if already evaluated (same order).
// Throws std::invalid_argument unless there are at least two vertices of the same nonzero
// dimension and both bound vectors have one entry per parameter.
// Returns the best point found. Stops when the best objective is <= tolerance or after maxIterations
// (the initial evaluation counts as iteration 1).
inline std::vector<double> nelderMead(
    const std::function<double(const std::vector<double>&, bool)>& func,
    std::vector<std::vector<double>> simplex,
    const std::vector<double>& lowerBounds,
    const std::vector<double>& upperBounds,
    double tolerance, int maxIterations,
    const std::vector<double>* initObj = nullptr,
    const NMRebuildOptions* rebuild = nullptr)   // rebuild-simplex trigger; nullptr or disabled: no rebuilds
{
    if (simplex.size() < 2 || simplex[0].empty())
        throw std::invalid_argument("nelderMead: the simplex needs at least two vertices of nonzero dimension.");
    if (lowerBounds.size() != simplex[0].size() || upperBounds.size() != simplex[0].size())
        throw std::invalid_argument("nelderMead: the bounds must have one entry per parameter.");
    for (const auto& v : simplex)
        if (v.size() != simplex[0].size())
            throw std::invalid_argument("nelderMead: every vertex must have the same number of parameters.");
    const std::vector<double>& L = lowerBounds;
    const std::vector<double>& U = upperBounds;
    std::vector<BoundType> btypes(L.size());
    for (size_t j = 0; j < btypes.size(); ++j) btypes[j] = classify(L[j], U[j]);

    // Simplex of (z, f(x(z))) pairs, kept sorted by f. Every point that enters the simplex gets a new
    // label; EI bookkeeping is per point (label), so a new point never inherits an old point's history.
    std::vector<std::pair<std::vector<double>, double>> simplex_pairs(simplex.size());
    std::vector<int> labels(simplex.size());
    std::iota(labels.begin(), labels.end(), 0);
    int nextLabel = static_cast<int>(labels.size());
    std::unordered_set<int> eiUsed;   // points that started EI, or EI results already in band
    // The exact parameters of the evaluation whose objective each point stores. "Current Best" and the
    // logger use them, so the logger finds that same evaluation (and its FR / Corr / Osc) in its cache.
    std::unordered_map<int, std::vector<double>> evaluatedX;
    std::vector<double> centroid(simplex.at(0).size(), 0.0);

    // inBand is known only for EI results (ProgressiveEI's band test). An EI result observed in band
    // does not start EI later.
    struct Eval { std::vector<double> x; double f; bool inBand; };
    auto evaluate = [&](const std::vector<double>& z, const char* what) {
        Eval e;
        e.x = z_to_x_vec(z, L, U, btypes);
        e.f = func(e.x, /*output=*/false);
        e.inBand = false;
        std::cout << what;
        printVector(e.x, e.f);
        return e;
    };
    auto putNewPoint = [&](size_t k, std::vector<double> z, Eval e) {
        evaluatedX.erase(labels[k]);
        simplex_pairs[k] = { std::move(z), e.f };
        labels[k] = nextLabel++;
        evaluatedX[labels[k]] = std::move(e.x);
        if (e.inBand) eiUsed.insert(labels[k]);
    };

    // ---------------- initial simplex (iteration 1) ----------------
    int iteration = 1;
    const bool haveInit = (initObj && initObj->size() == simplex.size());
    for (size_t i = 0; i < simplex.size(); ++i) {
        const std::vector<double> given = simplex[i];   // initObj[i] was evaluated at these parameters
        clip(simplex[i], L, U);
        // A supplied objective is used only for a vertex inside the bounds; a clipped vertex is re-evaluated.
        const bool useGiven = haveInit && simplex[i] == given;
        std::vector<double> z = x_to_z_vec(simplex[i], L, U, btypes);
        std::vector<double> x = useGiven ? given : z_to_x_vec(z, L, U, btypes);
        const double f = useGiven ? (*initObj)[i] : func(x, /*output=*/false);
        std::cout << "Iteration " << iteration << " Evaluate vertex " << (i + 1) << " -> ";
        printVector(x, f);
        simplex_pairs[i] = { std::move(z), f };
        evaluatedX[labels[i]] = std::move(x);
    }
    updateSimplexAndCentroid(simplex_pairs, labels, centroid);

    double runningBest = simplex_pairs.front().second;
    std::vector<double> runningBestSolution = evaluatedX.at(labels.front());
    std::cout << "Current Best: ";
    printVector(runningBestSolution, runningBest);
    if (runningBest <= tolerance) {
        std::cout << "Optimal solution found during initial evaluation: " << runningBest << ".\n";
        return runningBestSolution;
    }

    // Rebuild-simplex trigger (NMRebuildSimplex.h): window of best losses since the start or the last rebuild.
    NMStallDetector stall(rebuild);
    stall.reset(runningBest);
    std::mt19937_64 rebuildRng(rebuild ? rebuild->seed : 0);

    // EI evaluations are cached for the logger but are not NM steps.
    auto funcQuiet = [&](const std::vector<double>& x, bool) { return func(x, /*output=*/false); };

    // ---------------- main loop ----------------
    while (iteration < maxIterations) {
        updateSimplexAndCentroid(simplex_pairs, labels, centroid);
        iteration++;
        std::cout << "---- NM Iteration " << iteration << " ----\n";

        // ======================= EI (ProgressiveEI) =======================
        // NOTE (2026-12-07, EI attempts within one NM iteration)
        // The first attempt uses the current best vertex, except on the first CA3/CA1 NM
        // step, which uses label 0. Keep the start vertex. A distinct EI result can replace
        // the worst other vertex if its loss is lower. Any remaining attempt starts from
        // that accepted point. A duplicate, a failed replacement or an in-band result ends
        // the chain. An in-band EI result is also ineligible for future starts.
        {
            const bool firstStep  = kEIFirstStepFromX0 && iteration == 2;
            const int localIters  = firstStep ? kEILocalIters_FirstNM : kEILocalIters;
            const int maxAttempts = firstStep ? kEI_Attempts_FirstNM  : kMaxEIAttemptsPerLabel;
            const char* prefix    = firstStep ? "GD Operation (first NM)" : "GD Operation";

            int eiIdx = -1;
            if (firstStep) {
                eiIdx = indexOfLabel(labels, kEI_FirstLabel);   // no point has started EI yet
            } else {
                // NOTE (2026-12-07): The old scan below could start EI from a worse vertex.
                // Skip EI for this iteration when the best vertex already started EI or is in firing rate band.
                // for (int i = 0; i < static_cast<int>(labels.size()); ++i)   // simplex is sorted: best first
                //     if (!eiUsed.count(labels[i])) { eiIdx = i; break; }
                if (!eiUsed.count(labels[0])) eiIdx = 0;   // the best vertex only (the simplex is sorted)
            }
            // if (eiIdx < 0)
            //     std::cout << prefix << ": no eligible vertex (every vertex has started EI or is in band). Skipping GD Operation this iteration.\n";
            if (eiIdx < 0)
                std::cout << prefix << ": the best vertex has already started EI or is in firing rate band. Skipping GD Operation this iteration.\n";

            for (int attempt = 1; eiIdx >= 0 && attempt <= maxAttempts; ++attempt) {
                eiUsed.insert(labels[eiIdx]);   // a point starts EI at most once
                const std::vector<double> xStart = evaluatedX.at(labels[eiIdx]);   // exact parameters of this point
                std::cout << prefix << " attempt " << attempt << "/" << maxAttempts << " start (x) -> ";
                printVector(xStart, simplex_pairs[eiIdx].second);
                const opt::EIResult ei = opt::ProgressiveEI::Run(funcQuiet, xStart, localIters, L, U);
                const char* inBand = ei.frWithinBands ? " [IN FIRING RATE BAND]" : "";
                std::cout << prefix << " attempt " << attempt << "/" << maxAttempts << " final candidate (x) -> ";
                printVector(ei.x, ei.f);

                const int wRem = worstRemainingIndex(simplex_pairs, eiIdx);   // the EI start is never replaced
                const double fWorstRem = simplex_pairs[wRem].second;

                // (1) Prefer an exact parameter match so a nearby vertex cannot take its lower loss
                //     or in-band flag. Use the roundoff tolerance only if no exact match exists.
                int dupIdx = -1;   // an exact match first, then a match within the roundoff tolerance
                for (int i = 0; i < static_cast<int>(labels.size()) && dupIdx < 0; ++i)
                    if (ei.x == evaluatedX.at(labels[i])) dupIdx = i;
                for (int i = 0; i < static_cast<int>(labels.size()) && dupIdx < 0; ++i)
                    if (sameParameters(ei.x, evaluatedX.at(labels[i]))) dupIdx = i;
                if (dupIdx >= 0) {
                    std::cout << prefix << ": discarded (identical to an existing vertex; f_ei=" << ei.f
                              << ", worstRemaining=" << fWorstRem << ")" << inBand << "\n";
                    const int dupLabel = labels[dupIdx];
                    if (ei.frWithinBands) eiUsed.insert(dupLabel);   // that point is in band: no EI from it
                    if (std::isfinite(ei.f) &&
                        (!std::isfinite(simplex_pairs[dupIdx].second) || ei.f < simplex_pairs[dupIdx].second)) {
                        std::cout << prefix << ": duplicate vertex re-evaluated with a lower objective ("
                                  << simplex_pairs[dupIdx].second << " -> " << ei.f << "); stored value updated\n";
                        simplex_pairs[dupIdx].second = ei.f;
                        evaluatedX[dupLabel] = ei.x;   // the stored objective now belongs to this evaluation
                        updateSimplexAndCentroid(simplex_pairs, labels, centroid);
                    }
                    break;
                }

                // (2) Not better than the worst remaining vertex (or a loss is not finite): discard and stop.
                if (!(lossKey(ei.f) < lossKey(fWorstRem))) {
                    if (!std::isfinite(ei.f) || !std::isfinite(fWorstRem))
                        std::cout << prefix << ": discarded (loss not finite: f_ei=" << ei.f
                                  << ", worstRemaining=" << fWorstRem << ")" << inBand << "\n";
                    else
                        std::cout << prefix << ": discarded (f_ei=" << ei.f << " >= worstRemaining="
                                  << fWorstRem << ")" << inBand << "\n";
                    break;
                }

                // (3) Accept: EI's point replaces the worst remaining vertex as a new point.
                putNewPoint(static_cast<size_t>(wRem), x_to_z_vec(ei.x, L, U, btypes), Eval{ ei.x, ei.f, ei.frWithinBands });
                const int newLabel = labels[wRem];
                updateSimplexAndCentroid(simplex_pairs, labels, centroid);
                std::cout << prefix << ": accepted (replaced worst remaining f=" << fWorstRem
                          << "), f=" << ei.f << inBand << "\n";

                if (ei.frWithinBands) break;     // an EI result observed in band does not start EI
                eiIdx = indexOfLabel(labels, newLabel);   // next attempt restarts from the accepted EI point
            }
        }

        // ======================= one Nelder-Mead step =======================
        const std::vector<double> z_worst = simplex_pairs.back().first;
        const double f_best  = lossKey(simplex_pairs.front().second);
        const double f_worst = lossKey(simplex_pairs.back().second);
        const double f_2nd   = lossKey(simplex_pairs[simplex_pairs.size() - 2].second);
        const size_t worstIdx = simplex_pairs.size() - 1;

        auto shrinkTowardBest = [&]() {
            const std::vector<double> z0 = simplex_pairs[0].first;
            for (size_t i = 1; i < simplex_pairs.size(); ++i) {
                std::vector<double> z = simplex_pairs[i].first;
                for (size_t j = 0; j < z.size(); ++j) z[j] = z0[j] + kNMSigma * (z[j] - z0[j]);
                Eval e = evaluate(z, "Shrink -> ");
                putNewPoint(i, std::move(z), std::move(e));
            }
        };

        std::vector<double> z_ref(centroid.size());
        for (size_t j = 0; j < centroid.size(); ++j) z_ref[j] = centroid[j] + kNMAlpha * (centroid[j] - z_worst[j]);
        const Eval ref = evaluate(z_ref, "Reflect -> ");
        const double f_ref = lossKey(ref.f);

        if (f_ref < f_best) {                       // expansion
            std::vector<double> z_exp(centroid.size());
            for (size_t j = 0; j < centroid.size(); ++j) z_exp[j] = centroid[j] + kNMGamma * (z_ref[j] - centroid[j]);
            const Eval exp = evaluate(z_exp, "Expand  -> ");
            if (lossKey(exp.f) < f_ref) putNewPoint(worstIdx, z_exp, exp);
            else               putNewPoint(worstIdx, z_ref, ref);
        } else if (f_ref < f_2nd) {                 // accept reflection
            putNewPoint(worstIdx, z_ref, ref);
        } else if (f_ref < f_worst) {               // outside contraction
            std::vector<double> z_con(centroid.size());
            for (size_t j = 0; j < centroid.size(); ++j) z_con[j] = centroid[j] + kNMRho * (z_ref[j] - centroid[j]);
            const Eval con = evaluate(z_con, "Contract(out) -> ");
            if (lossKey(con.f) < f_ref) putNewPoint(worstIdx, z_con, con);
            else               shrinkTowardBest();
        } else {                                    // inside contraction
            std::vector<double> z_con(centroid.size());
            for (size_t j = 0; j < centroid.size(); ++j) z_con[j] = centroid[j] + kNMRho * (z_worst[j] - centroid[j]);
            const Eval con = evaluate(z_con, "Contract(in)  -> ");
            if (lossKey(con.f) < f_worst) putNewPoint(worstIdx, z_con, con);
            else                 shrinkTowardBest();
        }
        updateSimplexAndCentroid(simplex_pairs, labels, centroid);

        // Best so far = best simplex point (an evaluated, accepted point). The logger writes the
        // FR / Corr / Osc of the cached evaluation with exactly these parameters and objective.
        if (lossKey(simplex_pairs.front().second) < lossKey(runningBest)) {
            runningBest = simplex_pairs.front().second;
            runningBestSolution = evaluatedX.at(labels.front());
        }
        logNMBestSoFarFromCpp(iteration, runningBestSolution, runningBest);
        std::cout << "Current Best: ";
        printVector(runningBestSolution, runningBest);

        if (runningBest <= tolerance) {
            std::cout << "Reached tolerance after iteration " << iteration << " with objective " << runningBest << ".\n";
            return runningBestSolution;
        }

        // NOTE (2026-12-10, rebuild simplex) Rebuilding the simplex consumes one iteration and begins a new stall window.
        if (stall.stalled(runningBest) && iteration < maxIterations) {
            iteration++;
            std::cout << "---- NM Iteration " << iteration << " (rebuild simplex) ----\n";
            std::cout << "Rebuild simplex: the best loss improved by less than " << rebuild->improvement_below_percent
                      << "% over the last " << rebuild->k_iterations
                      << " NM iterations. Rebuilding the simplex around the best vertex.\n";
            const std::vector<double> xBest = evaluatedX.at(labels.front());
            for (size_t i = 1; i < simplex_pairs.size(); ++i) {
                std::vector<double> z = x_to_z_vec(nmRebuildVertex(xBest, L, U, rebuildRng, rebuild->jitter_sigma), L, U, btypes);
                Eval e = evaluate(z, "Rebuild -> ");
                putNewPoint(i, std::move(z), std::move(e));
            }
            updateSimplexAndCentroid(simplex_pairs, labels, centroid);
            if (lossKey(simplex_pairs.front().second) < lossKey(runningBest)) {
                runningBest = simplex_pairs.front().second;
                runningBestSolution = evaluatedX.at(labels.front());
            }
            logNMBestSoFarFromCpp(iteration, runningBestSolution, runningBest);
            std::cout << "Current Best: ";
            printVector(runningBestSolution, runningBest);
            if (runningBest <= tolerance) {
                std::cout << "Reached tolerance after iteration " << iteration << " with objective " << runningBest << ".\n";
                return runningBestSolution;
            }
            stall.reset(runningBest);
        }
    }

    std::cout << "Best Solution Found: ";
    printVector(runningBestSolution, runningBest);
    return runningBestSolution;
}
