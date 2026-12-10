#pragma once

#include "hippomodel/loss/EvaluationResult.h"
#include "hippomodel/network/CA1NetworkContext.h"
#include "hippomodel/optimizer/OptimizationLogger.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace hippomodel::CA1 {

class CA1Evaluator {
public:
    explicit CA1Evaluator(std::unique_ptr<CA1NetworkContext> context, OptimizationLogger* logger = nullptr);

    double objective(const std::vector<double>& params, bool output = true);
    const EvaluationResult& lastResult() const { return last_result_; }

private:
    void loadTargetPSD(const std::string& filename);
    void measureFiringRates(const std::vector<double>& params, bool publish_ei);

    std::unique_ptr<CA1NetworkContext> ctx_;
    OptimizationLogger* logger_ = nullptr;
    std::map<std::string, std::vector<float>> firing_rates_;
    std::map<std::string, double> mean_rates_;
    std::vector<double> target_psd_;
    EvaluationResult last_result_;
};

}  // namespace hippomodel::CA1
