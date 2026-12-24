#pragma once

#include "hippomodel/config/RuntimeConfig.h"

#include <string>

namespace hippomodel {

// Product of the three CARLsim spike-header dimensions, checked for overflow.
int spikeNeuronCount(const std::string& path);

// Largest timestamp (ms) across all spike records, or -1 for a file without spikes.
int lastSpikeTimeMs(const std::string& path);

// Throws if any selected input cannot be opened or its largest timestamp is more than
// one second short of Run_Time + Measure_Time. The allowance accounts for trailing silence.
void requireInputCoverage(const RuntimeConfig& cfg);

}  // namespace hippomodel
