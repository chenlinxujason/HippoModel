#pragma once

// NEW (2026-12-09): Optimizer bounds packed by connection name (all regions).

#include <string>
#include <vector>

namespace hippomodel {

struct OptimizationBounds {
    std::vector<double> lower;
    std::vector<double> upper;
};

struct NamedBound {
    std::string name;
    double lower;
    double upper;
};

// Returns the bounds in the order of parameter_names. Throws if a name has no row, has two
// rows, or a row names something that is not a parameter. `source` names the file in messages.
OptimizationBounds packBounds(const std::string& source, const std::vector<std::string>& parameter_names,
                              const std::vector<NamedBound>& rows);

}  // namespace hippomodel
