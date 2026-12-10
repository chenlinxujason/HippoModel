#include "hippomodel/optimizer/OptimizationLogger.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <numeric>
#include <stdexcept>

namespace hippomodel {
OptimizationLogger* g_logger = nullptr;
namespace {

double maxAbsParamDiff(const std::vector<double>& a, const std::vector<double>& b) {
    if (a.size() != b.size()) return std::numeric_limits<double>::infinity();
    double maxDiff = 0.0;
    for (size_t i = 0; i < a.size(); ++i) maxDiff = std::max(maxDiff, std::abs(a[i] - b[i]));
    return maxDiff;
}

void truncateFile(const std::string& filename) {
    std::ofstream out(filename, std::ios::trunc);
}

}  // namespace

OptimizationLogger::OptimizationLogger(std::string output_dir, std::string region, int scale, std::string tag)
    : output_dir_(std::move(output_dir)), region_(std::move(region)), scale_(scale), tag_(std::move(tag)) {
    std::filesystem::create_directories(output_dir_);
}

void OptimizationLogger::reset() {
    cache_.clear();
    truncateFile(path("nelder_mead_output(" + region_ + "," + scaleLabel() + ")" + suffix() + ".txt"));
    truncateFile(path(region_ + "_FR_and_Error(" + scaleLabel() + ")" + suffix() + ".txt"));
    truncateFile(path(region_ + "_Corr_and_Error(" + scaleLabel() + ")" + suffix() + ".txt"));
    truncateFile(path(region_ + "_betaR_and_Error(" + scaleLabel() + ")" + suffix() + ".txt"));
    truncateFile(path(region_ + "_gammaR_and_Error(" + scaleLabel() + ")" + suffix() + ".txt"));
}

void OptimizationLogger::cache(const EvaluationResult& result) {
    cache_.push_back(result);
}

const EvaluationResult* OptimizationLogger::findCached(const std::vector<double>& params, double total) const {
    if (region_ == "CA1") {
        constexpr double kParamTol = 1e-8;
        constexpr double kTotalAbsTol = 1e-7;

        const EvaluationResult* bestParamMatch = nullptr;
        double bestTotalDiff = std::numeric_limits<double>::infinity();
        double bestParamDiff = std::numeric_limits<double>::infinity();

        for (const auto& rec : cache_) {
            const double paramDiff = maxAbsParamDiff(rec.params, params);
            if (paramDiff > kParamTol) {
                continue;
            }

            const double totalDiff = std::abs(rec.total_loss - total);
            // NOTE (2026-12-07, CA1 cache ties)
            // Two nearby parameter vectors can have the same loss. On a tie in loss difference,
            // prefer the closest parameters so the logged rates correspond to the selected vertex.
            // if (totalDiff < bestTotalDiff) {
            if (totalDiff < bestTotalDiff || (totalDiff == bestTotalDiff && paramDiff < bestParamDiff)) {
                bestTotalDiff = totalDiff;
                bestParamDiff = paramDiff;
                bestParamMatch = &rec;
            }
        }

        if (bestParamMatch != nullptr) {
            const double totalTol = std::max(
                kTotalAbsTol,
                1e-9 * std::max(1.0, std::abs(total)));
            if (bestTotalDiff > totalTol) {
                std::cerr << "[WARN] Found matching NM params, but cached total differs from NM runningBest: "
                          << "cached=" << bestParamMatch->total_loss
                          << ", runningBest=" << total
                          << ", diff=" << bestTotalDiff << std::endl;
            }
        }

        return bestParamMatch;
    }

    // DG and CA3 use the later objective-first cache matching from their active source files.
    constexpr double kTotalAbsTol = 1e-5;
    constexpr double kTotalRelTol = 1e-9;
    constexpr double kParamWarnTol = 1e-5;

    const double totalTol =
        std::max(kTotalAbsTol, kTotalRelTol * std::max(1.0, std::abs(total)));

    const EvaluationResult* bestMatch = nullptr;
    double bestParamDiff = std::numeric_limits<double>::infinity();
    double bestTotalDiff = std::numeric_limits<double>::infinity();

    for (const auto& rec : cache_) {
        const double totalDiff = std::abs(rec.total_loss - total);
        // NOTE (2026-12-07, DG/CA3 cache lookup)
        // A NaN passes the old rejection test and can win a parameter tie against an exact
        // finite match. Require a difference within tolerance so the trajectory uses the
        // finite total printed for the best point.
        // if (totalDiff > totalTol) {
        if (!(totalDiff <= totalTol)) {   // also skips a NaN total
            continue;
        }

        const double paramDiff = maxAbsParamDiff(rec.params, params);
        if (bestMatch == nullptr ||
            paramDiff < bestParamDiff ||
            (paramDiff == bestParamDiff && totalDiff < bestTotalDiff))
        {
            bestMatch = &rec;
            bestParamDiff = paramDiff;
            bestTotalDiff = totalDiff;
        }
    }

    if (bestMatch == nullptr) {
        double closestTotalDiff = std::numeric_limits<double>::infinity();
        double closestParamDiff = std::numeric_limits<double>::infinity();

        for (const auto& rec : cache_) {
            closestTotalDiff = std::min(closestTotalDiff, std::abs(rec.total_loss - total));
            closestParamDiff = std::min(closestParamDiff, maxAbsParamDiff(rec.params, params));
        }

        std::cerr << "[ERROR] No cached NM evaluation matched: "
                  << "requested total=" << total
                  << ", closest total diff=" << closestTotalDiff
                  << ", closest param diff=" << closestParamDiff
                  << ", cache size=" << cache_.size()
                  << std::endl;
        return nullptr;
    }

    if (bestParamDiff > kParamWarnTol) {
        std::cerr << "[WARN] Cached NM evaluation matched by objective value, "
                  << "but parameter vector differs: "
                  << "total=" << total
                  << ", total diff=" << bestTotalDiff
                  << ", param diff=" << bestParamDiff
                  << std::endl;
    }

    return bestMatch;
}

void OptimizationLogger::logInitialVertex(int iteration, const std::vector<double>& params, double total) {
    const EvaluationResult* rec = findCached(params, total);
    if (rec == nullptr) {
        std::cerr << "[ERROR] Cannot log NM initial vertex at iteration " << iteration
                  << ": no cached evaluation matches this initial vertex." << std::endl;
        return;
    }
    appendTrajectory(iteration, params, total, path("nelder_mead_output(" + region_ + "," + scaleLabel() + ")" + suffix() + ".txt"));
    logVectorPair(iteration, rec->ordered_mean_firing_rates, rec->ordered_firing_rate_errors, path(region_ + "_FR_and_Error(" + scaleLabel() + ")" + suffix() + ".txt"));
    logVectorPair(iteration, {rec->corr_mean_abs}, {rec->corr_error}, path(region_ + "_Corr_and_Error(" + scaleLabel() + ")" + suffix() + ".txt"));
    logVectorPair(iteration, {rec->beta_ratio}, {rec->beta_error}, path(region_ + "_betaR_and_Error(" + scaleLabel() + ")" + suffix() + ".txt"));
    logVectorPair(iteration, {rec->gamma_ratio}, {rec->gamma_error}, path(region_ + "_gammaR_and_Error(" + scaleLabel() + ")" + suffix() + ".txt"));
    const double frMeanError =
        rec->ordered_firing_rate_errors.empty()
            ? std::numeric_limits<double>::quiet_NaN()
            : std::accumulate(
                  rec->ordered_firing_rate_errors.begin(),
                  rec->ordered_firing_rate_errors.end(),
                  0.0
              ) / static_cast<double>(rec->ordered_firing_rate_errors.size());

    // NOTE (2026-12-07, NM loss summary)
    // The evaluators weight the firing-rate error by six and use beta for oscillation error.
    // Print the total and label each diagnostic separately, including gamma.
    // const double oscError = rec->beta_error + rec->gamma_error;

    // std::cout << "\n[NM INIT LOG] Iteration " << iteration
    //           << " initial vertex total error = " << total
    //           << " = FRmean(" << frMeanError << ")"
    //           << " + Corr(" << rec->corr_error << ")"
    //           << " + Osc(" << oscError << ")"
    //           << " [Beta(" << rec->beta_error
    //           << ") + Gamma(" << rec->gamma_error << ")]"
    //           << std::endl;
    std::cout << "\n[NM INIT LOG] Iteration " << iteration
              << " initial vertex total error = " << total
              << " (terms: FRmean " << frMeanError
              << ", Corr " << rec->corr_error
              << ", Beta " << rec->beta_error
              << ", Gamma " << rec->gamma_error << ")"
              << std::endl;
}

void OptimizationLogger::logBestSoFar(int iteration, const std::vector<double>& params, double total) {
    const EvaluationResult* rec = findCached(params, total);
    if (rec == nullptr) {
        std::cerr << "[ERROR] Cannot log NM best-so-far at iteration " << iteration
                  << ": no cached evaluation matches the selected NM best point. "
                  << "All logs for this iteration were skipped to avoid file misalignment."
                  << std::endl;
        return;
    }

    if (region_ == "CA1") {
        appendTrajectory(
            iteration,
            params,
            total,
            path("nelder_mead_output(" + region_ + "," + scaleLabel() + ")" + suffix() + ".txt")
        );
    } else {
        // DG and CA3 write all files from the same cached objective evaluation.
        appendTrajectory(
            iteration,
            rec->params,
            rec->total_loss,
            path("nelder_mead_output(" + region_ + "," + scaleLabel() + ")" + suffix() + ".txt")
        );
    }

    logVectorPair(iteration, rec->ordered_mean_firing_rates, rec->ordered_firing_rate_errors, path(region_ + "_FR_and_Error(" + scaleLabel() + ")" + suffix() + ".txt"));
    logVectorPair(iteration, {rec->corr_mean_abs}, {rec->corr_error}, path(region_ + "_Corr_and_Error(" + scaleLabel() + ")" + suffix() + ".txt"));
    logVectorPair(iteration, {rec->beta_ratio}, {rec->beta_error}, path(region_ + "_betaR_and_Error(" + scaleLabel() + ")" + suffix() + ".txt"));
    logVectorPair(iteration, {rec->gamma_ratio}, {rec->gamma_error}, path(region_ + "_gammaR_and_Error(" + scaleLabel() + ")" + suffix() + ".txt"));

    const double frMeanError =
        rec->ordered_firing_rate_errors.empty()
            ? std::numeric_limits<double>::quiet_NaN()
            : std::accumulate(
                  rec->ordered_firing_rate_errors.begin(),
                  rec->ordered_firing_rate_errors.end(),
                  0.0
              ) / static_cast<double>(rec->ordered_firing_rate_errors.size());

    const double displayedTotal = (region_ == "CA1") ? total : rec->total_loss;

    // NOTE (2026-12-07, NM loss summary)
    // The evaluators weight the firing-rate error by six and use beta for oscillation error.
    // Print the total and label each diagnostic separately, including gamma.
    // const double oscError = rec->beta_error + rec->gamma_error;
    // std::cout << "\n[NM BEST LOG] Iteration " << iteration
    //           << " Current Best total error = " << displayedTotal
    //           << " = FRmean(" << frMeanError << ")"
    //           << " + Corr(" << rec->corr_error << ")"
    //           << " + Osc(" << oscError << ")"
    //           << " [Beta(" << rec->beta_error
    //           << ") + Gamma(" << rec->gamma_error << ")]"
    //           << std::endl;
    std::cout << "\n[NM BEST LOG] Iteration " << iteration
              << " Current Best total error = " << displayedTotal
              << " (terms: FRmean " << frMeanError
              << ", Corr " << rec->corr_error
              << ", Beta " << rec->beta_error
              << ", Gamma " << rec->gamma_error << ")"
              << std::endl;
}


void OptimizationLogger::appendTrajectory(int iteration, const std::vector<double>& params, double total, const std::string& filename) const {
    std::ofstream out(filename, std::ios::app);
    if (!out.is_open()) {
        std::cerr << "Unable to open file: " << filename << std::endl;
        return;
    }
    out << iteration << ", " << total;
    for (double p : params) out << ", " << p;
    out << "\n";
}

void OptimizationLogger::logVectorPair(int iteration, const std::vector<double>& values, const std::vector<double>& errors, const std::string& filename) const {
    std::ofstream out(filename, std::ios::app);
    if (!out.is_open()) {
        std::cerr << "Unable to open file: " << filename << std::endl;
        return;
    }
    out << iteration;
    for (double v : values) out << " " << v;
    for (double e : errors) out << " " << e;
    out << "\n";
}

std::string OptimizationLogger::path(const std::string& filename) const {
    return (std::filesystem::path(output_dir_) / filename).string();
}

std::string OptimizationLogger::suffix() const {
    return tag_.empty() ? "" : "_" + tag_;
}

std::string OptimizationLogger::scaleLabel() const {
    return "scale" + std::to_string(scale_);
}

void setGlobalOptimizationLogger(OptimizationLogger* logger) {
    g_logger = logger;
}

}  // namespace hippomodel

void logNMBestSoFarFromCpp(int iteration, const std::vector<double>& params, double bestTotal) {
    if (hippomodel::g_logger == nullptr) {
        std::cerr << "[ERROR] Global OptimizationLogger is not set." << std::endl;
        return;
    }
    hippomodel::g_logger->logBestSoFar(iteration, params, bestTotal);
}

void logNMInitialVertexFromCpp(int iteration, const std::vector<double>& params, double total) {
    if (hippomodel::g_logger == nullptr) {
        std::cerr << "[ERROR] Global OptimizationLogger is not set." << std::endl;
        return;
    }
    hippomodel::g_logger->logInitialVertex(iteration, params, total);
}
