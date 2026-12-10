// Nelder-Mead with EI (NelderMead_BestEI.h, method 2) with the CA3/CA1 settings.

// NelderMead_BestEI.h with the CA3/CA1 settings (built with HIPPOMODEL_REGION_CA3).
#include "hippomodel/optimizer/NelderMead_BestEI.h"

// Number of EI attempts the header allows after the first NM step.
constexpr int kTestMaxEIAttempts = kMaxEIAttemptsPerLabel;

#include "NelderMeadTests.inc"
