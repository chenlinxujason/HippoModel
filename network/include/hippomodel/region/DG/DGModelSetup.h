#pragma once

#include "hippomodel/io/ConnectivityData.h"

#include <map>
#include <string>

class CARLsim;

namespace hippomodel::DG {

// Creates the groups (sizes from the .h5 file) and stores their IDs in groupIDs.
void createDGGroups(CARLsim& sim,
                    const ConnectivityData& connectivity,
                    std::map<std::string, int>& groupIDs);

// Sets the conductances and Izhikevich parameters of the groups.
void configureDGCellModels(CARLsim& sim, const std::map<std::string, int>& group_ids);

}  // namespace hippomodel::DG
