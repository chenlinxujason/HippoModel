#pragma once

#include <string>

namespace hippomodel {

// NOTE (2026-12-09): Each command has its own default file:
// hippomodel_optimize_<Region>: config/hippomodel_optimization.toml, hippomodel_run_<Region>: config/hippomodel_run.toml.
std::string parseConfigPath(int argc, char** argv, const std::string& default_config);

}  // namespace hippomodel
