// Nelder-Mead with EI (NelderMead_BestEI.h, method 2) with the DG settings.

// NelderMead_BestEI.h with the DG settings (no region definition).
#include "hippomodel/optimizer/NelderMead_BestEI.h"

// Number of EI attempts the header allows after the first NM step.
constexpr int kTestMaxEIAttempts = kMaxEIAttemptsPerLabel;

#include "NelderMeadTests.inc"
