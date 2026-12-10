// NEW (2026-12-09): see OptimizationBounds.h.

#include "hippomodel/optimizer/OptimizationBounds.h"

#include <map>
#include <stdexcept>

namespace hippomodel {

OptimizationBounds packBounds(const std::string& source, const std::vector<std::string>& parameter_names,
                              const std::vector<NamedBound>& rows) {
    std::map<std::string, const NamedBound*> byName;
    for (const auto& row : rows) {
        if (!byName.emplace(row.name, &row).second)
            throw std::runtime_error(source + ": two bound rows for " + row.name);
    }
    OptimizationBounds bounds;
    std::string missing;
    for (const auto& name : parameter_names) {
        const auto it = byName.find(name);
        if (it == byName.end()) {
            missing += (missing.empty() ? "" : ", ") + name;
            continue;
        }
        bounds.lower.push_back(it->second->lower);
        bounds.upper.push_back(it->second->upper);
        byName.erase(it);
    }
    if (!missing.empty())
        throw std::runtime_error(source + ": no bounds for " + missing + " (every connection needs a row)");
    if (!byName.empty())
        throw std::runtime_error(source + ": bounds for " + byName.begin()->first +
                                 ", which is not a connection in the region's ConnectionSetup.cpp (misspelled?)");
    return bounds;
}

}  // namespace hippomodel
