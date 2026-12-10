#pragma once

#include "hippomodel/loss/EvaluationResult.h"
#include "hippomodel/optimizer/EvaluationDataset.h"
#include "hippomodel/network/DGNetworkContext.h"
#include "hippomodel/optimizer/OptimizationLogger.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace hippomodel::DG {

// NOTE (2026-12-06, input coverage check): the DG input check moved to src/io/InputCoverage.cpp for use by all three regions.
class DGEvaluator {
public:
    explicit DGEvaluator(std::unique_ptr<DGNetworkContext> context, OptimizationLogger* logger = nullptr);

    void setDataset(EvaluationDataset* dataset) { dataset_ = dataset; }
    void setDatasetPhase(const std::string& phase) { if (dataset_) dataset_->setPhase(phase); }
    double objective(const std::vector<double>& params, bool output = true);
    const EvaluationResult& lastResult() const { return last_result_; }

private:
    void loadTargetPSD(const std::string& filename);
    void measureFiringRates(const std::vector<double>& params, bool publish_ei);

    std::unique_ptr<DGNetworkContext> ctx_;
    OptimizationLogger* logger_ = nullptr;
    EvaluationDataset* dataset_ = nullptr;
    std::map<std::string, std::vector<float>> firing_rates_;
    std::map<std::string, double> mean_rates_;
    std::vector<double> target_psd_;
    EvaluationResult last_result_;
};

}  // namespace hippomodel::DG
