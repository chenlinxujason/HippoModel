#include "hippomodel/io/ScalingFactors.h"

#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace hippomodel {

std::string scalingFactorsHeader(const std::string& region, int scale) {
    return "// Best scaling factors from hippomodel_optimize_" + region + " (network scale 1/" +
           std::to_string(scale) + "), one per connection, in the order of " + region + "ConnectionSetup.cpp.";
}

std::string scalingFactorsOrder(const std::vector<std::string>& names) {
    std::ostringstream out;
    out << "// Order:";
    for (size_t i = 0; i < names.size(); ++i) out << ' ' << (i + 1) << '=' << names[i];
    return out.str();
}

std::vector<float> readScalingFactors(const std::string& path, const std::string& region,
                                      int scale, const std::vector<std::string>& names) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("Cannot open scaling factors: " + path);
    std::string line;
    bool header = false, order = false;
    std::vector<float> factors;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        if (line.rfind("// Best scaling factors", 0) == 0) {
            if (header || line != scalingFactorsHeader(region, scale))
                throw std::runtime_error(path + ": expected one optimizer header for " + region +
                                         " at scale 1/" + std::to_string(scale));
            header = true;
        } else if (line.rfind("// Order:", 0) == 0) {
            if (order || line != scalingFactorsOrder(names))
                throw std::runtime_error(path + ": unexpected connection names or order for " + region);
            order = true;
        } else if (line.rfind("//", 0) != 0) {
            if (!header || !order || !factors.empty() || line.back() == ',')
                throw std::runtime_error(path + ": expected optimizer header, order and one factor row");
            std::istringstream row(line);
            std::string field;
            while (std::getline(row, field, ',')) {
                std::istringstream token(field);
                float factor;
                if (!(token >> factor) || !std::isfinite(factor) || factor < 0 || !(token >> std::ws).eof())
                    throw std::runtime_error(path + ": invalid scaling factor at position " +
                                             std::to_string(factors.size() + 1));
                factors.push_back(factor);
            }
        }
    }
    if (input.bad() || factors.size() != names.size())
        throw std::runtime_error(path + ": expected " + std::to_string(names.size()) +
                                 " scaling factors, read " + std::to_string(factors.size()));
    return factors;
}

}  // namespace hippomodel
