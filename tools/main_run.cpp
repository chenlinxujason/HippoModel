#include "hippomodel/workflow/RunOnlyWorkflow.h"
#include "hippomodel/workflow/WorkflowArgs.h"

#include <exception>
#include <iostream>

int main(int argc, char** argv) {
#if defined(HIPPOMODEL_REGION_DG)
    constexpr auto region = "DG";
#elif defined(HIPPOMODEL_REGION_CA3)
    constexpr auto region = "CA3";
#elif defined(HIPPOMODEL_REGION_CA1)
    constexpr auto region = "CA1";
#else
#error "Select a region when building the runner"
#endif
    try {
        return hippomodel::runOnlyWorkflow(hippomodel::runtimeConfigForRegion(
            // NOTE (2026-12-07): Parse and validate this command's run-only settings.
            // hippomodel::loadRuntimeConfigFromFile(hippomodel::parseConfigPath(argc, argv)),
            hippomodel::loadRuntimeConfigFromFile(hippomodel::parseConfigPath(argc, argv, "config/hippomodel_run.toml"),
                                                  hippomodel::Workflow::Run),
            region, hippomodel::Workflow::Run));
    } catch (const std::exception& error) {
        std::cerr << "Exception occurred: " << error.what() << '\n';
        return 1;
    }
}
