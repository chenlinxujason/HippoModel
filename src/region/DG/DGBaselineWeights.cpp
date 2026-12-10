// DG connection weights.
//
// NOTE (2026-12-09): makeDGConnectionEndpoints() was removed. The connections (name, presynaptic
// group, postsynaptic group) now come only from DGConnectionSetup.cpp. Every connection there
// needs one baseline weight here, under the same name, and every name here must be a connection
// there; the program stops with an error message otherwise.
// The scaling factors for a fixed-weight run (formerly run_only/DG_RunOnlyWeights.cpp) are set below.
// Rebuild after changing anything in this file.

#include "hippomodel/region/DG/DGBaselineWeights.h"

namespace hippomodel::DG {

// ===========================================================================
// Baseline weights
// ===========================================================================
// These weights come from Stage 1 optimization: each connection's weight was fitted to its
// unitary EPSP (excitatory) or IPSP (inhibitory). The optimizer (hippomodel_optimize_DG) always
// starts from these values and multiplies them by its scaling factors.
std::map<std::string, float> DGBaselineWeights() {
    return {
    // EC_LEC (7)
    {"LEC_DGGC",    0.4f}, 
    {"LEC_DGAAC",   0.9f},
    {"LEC_DGBC",    0.2f},
    {"LEC_DGBCCCK", 0.1f},
    {"LEC_DGHICAP", 0.2f},
    {"LEC_DGMOPP",  0.6f},
    {"LEC_DGTML",   0.4f},
    // EC_MEC (7)
    {"MEC_DGGC",    0.9f}, 
    {"MEC_DGAAC",   0.1f},
    {"MEC_DGBC",    0.8f},
    {"MEC_DGBCCCK", 0.2f},
    {"MEC_DGHICAP", 0.7f},
    {"MEC_DGMOPP",  0.2f},
    {"MEC_DGTML",   0.7f},
    // DG_GC (5)
    {"DGGC_DGMC",    1.0f},//9.32 PSP, 8.0 for tdAMPA=10.02; 9.32/2=4.66 for tdAMPA=40.91
    {"DGGC_DGAAC",   2.2f},
    {"DGGC_DGBC",    2.7f},
    {"DGGC_DGHICAP", 0.2f},
    {"DGGC_DGHIPP",  0.5f},
    // DG_MC (6) //0.0457, 1.17, 1.78, 3.8, 0.46, 2.479;
    // IN: divided by 50; MC-GC divided by 2
    {"DGMC_DGGC",    0.02f}, 
    {"DGMC_DGMC",    0.5f},
    {"DGMC_DGAAC",   0.03f},
    {"DGMC_DGBC",    0.1f},
    {"DGMC_DGHICAP", 0.02f},
    {"DGMC_DGHIPP",  0.06f},
    // DG_AAC (3)
    {"DGAAC_DGGC",    0.8f},//0.344 borrow PSP; try 0.344*3 = 1.032 to compensate low Exc-GC iteration
    {"DGAAC_DGMC",    0.7f},//1.3 old; 2.78 PSP, try 2.78/3 = 0.926
    {"DGAAC_DGBCCCK", 0.4f},
    // DG_BC (5)
    {"DGBC_DGGC",    0.9f},//0.344 borrow PSP; try 0.344*3 = 1.032 to compensate low Exc-GC iteration
    {"DGBC_DGAAC",   0.35f},
    {"DGBC_DGBC",    0.7f},
    {"DGBC_DGBCCCK", 0.2f},
    {"DGBC_DGHICAP", 0.2f},
    // DG_BCCCK (5)
    {"DGBCCCK_DGGC",    0.3f},//0.344 borrow PSP; try 0.344*3 = 1.032 to compensate low Exc-GC iteration
    {"DGBCCCK_DGAAC",   0.6f},
    {"DGBCCCK_DGBC",    0.5f},
    {"DGBCCCK_DGBCCCK", 0.5f},
    {"DGBCCCK_DGHICAP", 0.34f},
    // DG_HICAP (6)
    {"DGHICAP_DGGC",    1.032f},//0.344 borrow PSP; try 0.344*3 = 1.032 to compensate low Exc-GC iteration
    {"DGHICAP_DGAAC",   0.3f},
    {"DGHICAP_DGBC",    0.8f},
    {"DGHICAP_DGBCCCK", 0.5f},
    {"DGHICAP_DGHICAP", 0.3f},
    {"DGHICAP_DGTML",   0.9f},
    // DG_HIPP (7)
    {"DGHIPP_DGGC",    0.5f},//0.344 borrow PSP; try 0.344*3 = 1.032 to compensate low Exc-GC iteration
    {"DGHIPP_DGAAC",   0.5f},
    {"DGHIPP_DGBC",    0.4f},
    {"DGHIPP_DGBCCCK", 0.3f},
    {"DGHIPP_DGHICAP", 0.3f},
    {"DGHIPP_DGMOPP",  0.56f},
    {"DGHIPP_DGTML",   0.7f},
    // DG_MOPP (7)
    {"DGMOPP_DGGC",    0.3f},//0.344 borrow PSP; try 0.344*3 = 1.032 to compensate low Exc-GC iteration
    {"DGMOPP_DGAAC",   0.5f},
    {"DGMOPP_DGBC",    0.4f},
    {"DGMOPP_DGBCCCK", 0.3f},
    {"DGMOPP_DGHICAP", 0.2f},
    {"DGMOPP_DGMOPP",  0.7f},
    {"DGMOPP_DGTML",   0.8f},
    // DG_TML (9)
    {"DGTML_DGGC",    0.3f},//0.344 borrow PSP; try 0.344*3 = 1.032 to compensate low Exc-GC iteration
    {"DGTML_DGMC",    0.2f},//1.38 old; 2.78 PSP, try 2.78/3 = 0.926
    {"DGTML_DGAAC",   0.3f},
    {"DGTML_DGBC",    0.25f},
    {"DGTML_DGBCCCK", 0.24f},
    {"DGTML_DGHICAP", 0.6f},
    {"DGTML_DGHIPP",  0.5f},
    {"DGTML_DGMOPP",  0.6f},
    {"DGTML_DGTML",   0.64f},
};
}

// ===========================================================================
// Scaling factors for a fixed-weight run (hippomodel_run_DG)
// ===========================================================================
// run weight = baseline weight (above) x scaling factor. Choose in config/hippomodel_run.toml:
//   [run] weights = "baseline"   every scaling factor is 1: the run uses the baseline weights above
//                                (to try weights by hand, edit the baseline weights above);
//   [run] weights = "optimized"  the run uses the 67 scaling factors written below.
//
// Paste the optimizer's scaling factors over the numbers between R"( and )" below:
//   - copied from nelder_mead_output (comma-separated) or from the terminal (space-separated);
//   - a whole nelder_mead_output row also works: it has 69 numbers (iteration, total loss,
//     then the 67 factors), and the first two are skipped;
//   - { } braces and an f suffix (5.462f) are allowed, so an old `{ ... }` vector line also works.
// The optimizer also writes its best factors to DG_best_scaling_factors(scaleN).txt.
// The order is the order of the connectionIDs lines in DGConnectionSetup.cpp (= nelder_mead_output
// columns); the run prints every connection with its position, baseline, factor and weight:
//   DGGC targets: 1=LEC_DGGC 2=MEC_DGGC 3=DGMC_DGGC 4=DGAAC_DGGC 5=DGBC_DGGC 6=DGBCCCK_DGGC 7=DGHICAP_DGGC 8=DGHIPP_DGGC 9=DGMOPP_DGGC 10=DGTML_DGGC
//   DGMC targets: 11=DGGC_DGMC 12=DGMC_DGMC 13=DGAAC_DGMC 14=DGTML_DGMC
//   DGAAC targets: 15=LEC_DGAAC 16=MEC_DGAAC 17=DGGC_DGAAC 18=DGMC_DGAAC 19=DGBC_DGAAC 20=DGBCCCK_DGAAC 21=DGHICAP_DGAAC 22=DGHIPP_DGAAC 23=DGMOPP_DGAAC 24=DGTML_DGAAC
//   DGBC targets: 25=LEC_DGBC 26=MEC_DGBC 27=DGGC_DGBC 28=DGMC_DGBC 29=DGBC_DGBC 30=DGBCCCK_DGBC 31=DGHICAP_DGBC 32=DGHIPP_DGBC 33=DGMOPP_DGBC 34=DGTML_DGBC
//   DGBCCCK targets: 35=LEC_DGBCCCK 36=MEC_DGBCCCK 37=DGAAC_DGBCCCK 38=DGBC_DGBCCCK 39=DGBCCCK_DGBCCCK 40=DGHICAP_DGBCCCK 41=DGHIPP_DGBCCCK 42=DGMOPP_DGBCCCK 43=DGTML_DGBCCCK
//   DGHICAP targets: 44=LEC_DGHICAP 45=MEC_DGHICAP 46=DGGC_DGHICAP 47=DGMC_DGHICAP 48=DGBC_DGHICAP 49=DGBCCCK_DGHICAP 50=DGHICAP_DGHICAP 51=DGHIPP_DGHICAP 52=DGMOPP_DGHICAP 53=DGTML_DGHICAP
//   DGHIPP targets: 54=DGGC_DGHIPP 55=DGMC_DGHIPP 56=DGTML_DGHIPP
//   DGMOPP targets: 57=LEC_DGMOPP 58=MEC_DGMOPP 59=DGHIPP_DGMOPP 60=DGMOPP_DGMOPP 61=DGTML_DGMOPP
//   DGTML targets: 62=LEC_DGTML 63=MEC_DGTML 64=DGHICAP_DGTML 65=DGHIPP_DGTML 66=DGMOPP_DGTML 67=DGTML_DGTML
// Rebuild after changing this file.
std::string DGOptimizedScalingFactors() {
    return R"(
1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
)";
}

}  // namespace hippomodel::DG
