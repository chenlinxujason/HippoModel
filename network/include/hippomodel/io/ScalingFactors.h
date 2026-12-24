#pragma once

#include <string>
#include <vector>

namespace hippomodel {

// The tagged header and ordered names are part of the optimizer-to-run file format.
std::string scalingFactorsHeader(const std::string& region, int scale);
std::string scalingFactorsOrder(const std::vector<std::string>& names);
std::vector<float> readScalingFactors(const std::string& path, const std::string& region,
                                      int scale, const std::vector<std::string>& names);

}  // namespace hippomodel
