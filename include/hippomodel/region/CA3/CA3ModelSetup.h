#pragma once

#include "hippomodel/io/ConnectivityData.h"

#include <map>
#include <string>

class CARLsim;

namespace hippomodel::CA3 {

// Creates the groups (sizes from the .h5 file) and stores their IDs in groupIDs.
void createCA3Groups(CARLsim& sim,
                    const ConnectivityData& connectivity,
                    std::map<std::string, int>& groupIDs);

// Sets the conductances and Izhikevich parameters of the groups.
void configureCA3CellModels(CARLsim& sim, const std::map<std::string, int>& group_ids);

}  // namespace hippomodel::CA3
