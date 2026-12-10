// DG optimizer bounds for the scaling factors (one per connection in DGConnectionSetup.cpp).
//
// NOTE (2026-12-09):
// - Bounds are packed by connection name at the end of this file. The former presynapticOrder
//   list and the index numbers are gone: init("LEC_DGGC") is the initial guess of that connection.
//   To add a connection, set its two bounds below and add one row to the packBounds list.
// - Excitatory/inhibitory groups for ProgressiveEI (the former spec.ei_registrations) are made
//   automatically, so there are no index numbers to edit: for each postsynaptic group, its
//   incoming connections whose presynaptic group was created as EXCITATORY_NEURON are its
//   excitatory inputs, and those from INHIBITORY_NEURON groups are its inhibitory inputs
//   (DGModelSetup.cpp). The optimizer prints the result when it starts ("[EI] ...").
//   Every postsynaptic group needs targetMean/lower/upper firing-rate values in
//   [loss.DG] of hippomodel_optimization.toml.

#include "hippomodel/region/DG/DGOptimizationBounds.h"
#include "hippomodel/region/DG/DGBaselineWeights.h"

#include <algorithm>
#include <stdexcept>
#include <string>

namespace hippomodel::DG {

OptimizationBounds makeDGOptimizationBounds(const std::vector<std::string>& parameter_names,
                                              const std::vector<double>& initGuess) {
    // init(name): the initial guess of that connection (initGuess follows parameter_names).
    if (initGuess.size() != parameter_names.size())
        throw std::runtime_error("DG bounds: initial guess / parameter list size mismatch.");
    const auto init = [&](const std::string& name) -> double {
        const auto it = std::find(parameter_names.begin(), parameter_names.end(), name);
        if (it == parameter_names.end())
            throw std::runtime_error("DGOptimizationBounds.cpp: " + name + " is not a connection in DGConnectionSetup.cpp");
        return initGuess[static_cast<size_t>(it - parameter_names.begin())];
    };
    const auto baselineWts = DGBaselineWeights();
    const auto wt = [&](const std::string& name) -> double {
        const auto it = baselineWts.find(name);
        if (it == baselineWts.end()) {
            throw std::runtime_error("Missing DG baseline weight for " + name);
        }
        return static_cast<double>(it->second);
    };

    double lowerScale = 0.009;
    double upperScale = 11.0;

    // ----------------------------------------------------------
    // EC_LEC as PRE (7)
    // ----------------------------------------------------------
    double lowerLECGC     = lowerScale * init("LEC_DGGC");  double upperLECGC     = 4.4 / wt("LEC_DGGC");      // 3.5/0.088, maxWt = 4.7 reach AP, set 4.4
    double lowerLECAAC    = lowerScale * init("LEC_DGAAC");  double upperLECAAC    = 16   / wt("LEC_DGAAC");    // 16/0.097, maxWt = 17, set 16
    double lowerLECBC     = lowerScale * init("LEC_DGBC");  double upperLECBC     = 38   / wt("LEC_DGBC");     // 38/0.17, maxWt = 39, set 38
    double lowerLECCCK    = lowerScale * init("LEC_DGBCCCK");  double upperLECCCK    = 30   / wt("LEC_DGBCCCK");  // 30/0.1198, maxWt = 31, set 30
    double lowerLECHICAP  = lowerScale * init("LEC_DGHICAP");  double upperLECHICAP  = 16   / wt("LEC_DGHICAP");  // 16/0.0451, maxWt = 17, set 16
    double lowerLECMOPP   = lowerScale * init("LEC_DGMOPP");  double upperLECMOPP   = 36   / wt("LEC_DGMOPP");   // 36/0.4, maxWt = 37, set 36
    double lowerLECTML    = lowerScale * init("LEC_DGTML");  double upperLECTML    = 33   / wt("LEC_DGTML");    // 33/0.21, maxWt = 34, set 33

    // ----------------------------------------------------------
    // EC_MEC as PRE (7)
    // ----------------------------------------------------------
    double lowerMECGC     = lowerScale * init("MEC_DGGC");   double upperMECGC     = 4.4 / wt("MEC_DGGC");      // 3.5/0.088, maxWt = 4.7 reach AP, set 4.4
    double lowerMECAAC    = lowerScale * init("MEC_DGAAC");   double upperMECAAC    = 16   / wt("MEC_DGAAC");    // 16/0.097, maxWt = 17, set 16
    double lowerMECBC     = lowerScale * init("MEC_DGBC");   double upperMECBC     = 38   / wt("MEC_DGBC");     // 38/0.17, maxWt = 39, set 38
    double lowerMECCCK    = lowerScale * init("MEC_DGBCCCK");  double upperMECCCK    = 30   / wt("MEC_DGBCCCK");  // 30/0.1198, maxWt = 31, set 30
    double lowerMECHICAP  = lowerScale * init("MEC_DGHICAP");  double upperMECHICAP  = 16   / wt("MEC_DGHICAP");  // 16/0.0451, maxWt = 17, set 16
    double lowerMECMOPP   = lowerScale * init("MEC_DGMOPP");  double upperMECMOPP   = 36   / wt("MEC_DGMOPP");   // 36/0.4, maxWt = 37, set 36
    double lowerMECTML    = lowerScale * init("MEC_DGTML");  double upperMECTML    = 33   / wt("MEC_DGTML");    // 33/0.21, maxWt = 34, set 33

    // ----------------------------------------------------------
    // DG_GC as PRE (5)
    // ----------------------------------------------------------
    double lowerGCMC      = lowerScale * init("DGGC_DGMC");  double upperGCMC      = 120 / wt("DGGC_DGMC");     // 120/0.932, maxWt = 121, set 120
    double lowerGCAAC     = lowerScale * init("DGGC_DGAAC");  double upperGCAAC     = 16  / wt("DGGC_DGAAC");    // 16/0.377, maxWt = 17, set 16
    double lowerGCBC      = lowerScale * init("DGGC_DGBC");  double upperGCBC      = 38  / wt("DGGC_DGBC");     // 38/0.67, maxWt = 39, set 38
    double lowerGCHICAP   = lowerScale * init("DGGC_DGHICAP");  double upperGCHICAP   = 16  / wt("DGGC_DGHICAP");  // 16/0.1824, maxWt = 17, set 16
    double lowerGCHIPP    = lowerScale * init("DGGC_DGHIPP");  double upperGCHIPP    = 22  / wt("DGGC_DGHIPP");   // 22/0.4328, maxWt = 24, set 22; GC-HIPP should smaller

    // ----------------------------------------------------------
    // DG_MC as PRE (6)
    // ----------------------------------------------------------
    double lowerMCGC      = lowerScale * init("DGMC_DGGC");  double upperMCGC      = 6.0 * init("DGMC_DGGC"); //use smaller upperbound (1.5 or 1.0) for low corr; higher upperbound (6.0) for high corr
    double lowerMCMC      = lowerScale * init("DGMC_DGMC");  double upperMCMC      = 6.0 * init("DGMC_DGMC");
    double lowerMCAAC     = lowerScale * init("DGMC_DGAAC");  double upperMCAAC     = 6.0 * init("DGMC_DGAAC");
    double lowerMCBC      = lowerScale * init("DGMC_DGBC");  double upperMCBC      = 6.0 * init("DGMC_DGBC");
    double lowerMCHICAP   = lowerScale * init("DGMC_DGHICAP");  double upperMCHICAP   = 6.0 * init("DGMC_DGHICAP");
    double lowerMCHIPP    = lowerScale * init("DGMC_DGHIPP");  double upperMCHIPP    = 6.0 * init("DGMC_DGHIPP");

    // ----------------------------------------------------------
    // DG_AAC as PRE (3)
    // ----------------------------------------------------------
    double lowerAACGC     = lowerScale * init("DGAAC_DGGC");  double upperAACGC     = upperScale * init("DGAAC_DGGC");
    double lowerAACMC     = lowerScale * init("DGAAC_DGMC");  double upperAACMC     = upperScale * init("DGAAC_DGMC");
    double lowerAACCCK    = lowerScale * init("DGAAC_DGBCCCK");  double upperAACCCK    = upperScale * init("DGAAC_DGBCCCK");

    // ----------------------------------------------------------
    // DG_BC as PRE (5)
    // ----------------------------------------------------------
    double lowerBCGC      = lowerScale * init("DGBC_DGGC");  double upperBCGC      = upperScale * init("DGBC_DGGC");
    double lowerBCAAC     = lowerScale * init("DGBC_DGAAC");  double upperBCAAC     = upperScale * init("DGBC_DGAAC");
    double lowerBCBC      = lowerScale * init("DGBC_DGBC");  double upperBCBC      = upperScale * init("DGBC_DGBC");
    double lowerBCCCK     = lowerScale * init("DGBC_DGBCCCK");  double upperBCCCK     = upperScale * init("DGBC_DGBCCCK");
    double lowerBCHICAP   = lowerScale * init("DGBC_DGHICAP");  double upperBCHICAP   = upperScale * init("DGBC_DGHICAP");

    // ----------------------------------------------------------
    // DG_BCCCK as PRE (5)
    // ----------------------------------------------------------
    double lowerCCKGC     = lowerScale * init("DGBCCCK_DGGC");  double upperCCKGC     = upperScale * init("DGBCCCK_DGGC");
    double lowerCCKAAC    = lowerScale * init("DGBCCCK_DGAAC");  double upperCCKAAC    = upperScale * init("DGBCCCK_DGAAC");
    double lowerCCKBC     = lowerScale * init("DGBCCCK_DGBC");  double upperCCKBC     = upperScale * init("DGBCCCK_DGBC");
    double lowerCCKCCK    = lowerScale * init("DGBCCCK_DGBCCCK");  double upperCCKCCK    = upperScale * init("DGBCCCK_DGBCCCK");
    double lowerCCKHICAP  = lowerScale * init("DGBCCCK_DGHICAP");  double upperCCKHICAP  = upperScale * init("DGBCCCK_DGHICAP");

    // ----------------------------------------------------------
    // DG_HICAP as PRE (6)
    // ----------------------------------------------------------
    double lowerHICAPGC     = lowerScale * init("DGHICAP_DGGC");  double upperHICAPGC     = upperScale * init("DGHICAP_DGGC");
    double lowerHICAPAAC    = lowerScale * init("DGHICAP_DGAAC");  double upperHICAPAAC    = upperScale * init("DGHICAP_DGAAC");
    double lowerHICAPBC     = lowerScale * init("DGHICAP_DGBC");  double upperHICAPBC     = upperScale * init("DGHICAP_DGBC");
    double lowerHICAPCCK    = lowerScale * init("DGHICAP_DGBCCCK");  double upperHICAPCCK    = upperScale * init("DGHICAP_DGBCCCK");
    double lowerHICAPHICAP  = lowerScale * init("DGHICAP_DGHICAP");  double upperHICAPHICAP  = upperScale * init("DGHICAP_DGHICAP");
    double lowerHICAPTML    = lowerScale * init("DGHICAP_DGTML");  double upperHICAPTML    = upperScale * init("DGHICAP_DGTML");

    // ----------------------------------------------------------
    // DG_HIPP as PRE (7)
    // ----------------------------------------------------------
    double lowerHIPPGC     = lowerScale * init("DGHIPP_DGGC");  double upperHIPPGC     = upperScale * init("DGHIPP_DGGC");
    double lowerHIPPAAC    = lowerScale * init("DGHIPP_DGAAC");  double upperHIPPAAC    = upperScale * init("DGHIPP_DGAAC");
    double lowerHIPPBC     = lowerScale * init("DGHIPP_DGBC");  double upperHIPPBC     = upperScale * init("DGHIPP_DGBC");
    double lowerHIPPCCK    = lowerScale * init("DGHIPP_DGBCCCK");  double upperHIPPCCK    = upperScale * init("DGHIPP_DGBCCCK");
    double lowerHIPPHICAP  = lowerScale * init("DGHIPP_DGHICAP");  double upperHIPPHICAP  = upperScale * init("DGHIPP_DGHICAP");
    double lowerHIPPMOPP   = lowerScale * init("DGHIPP_DGMOPP");  double upperHIPPMOPP   = upperScale * init("DGHIPP_DGMOPP");
    double lowerHIPPTML    = lowerScale * init("DGHIPP_DGTML");  double upperHIPPTML    = upperScale * init("DGHIPP_DGTML");

    // ----------------------------------------------------------
    // DG_MOPP as PRE (7)
    // ----------------------------------------------------------
    double lowerMOPPGC     = lowerScale * init("DGMOPP_DGGC");  double upperMOPPGC     = upperScale * init("DGMOPP_DGGC");
    double lowerMOPPAAC    = lowerScale * init("DGMOPP_DGAAC");  double upperMOPPAAC    = upperScale * init("DGMOPP_DGAAC");
    double lowerMOPPBC     = lowerScale * init("DGMOPP_DGBC");  double upperMOPPBC     = upperScale * init("DGMOPP_DGBC");
    double lowerMOPPCCK    = lowerScale * init("DGMOPP_DGBCCCK");  double upperMOPPCCK    = upperScale * init("DGMOPP_DGBCCCK");
    double lowerMOPPHICAP  = lowerScale * init("DGMOPP_DGHICAP");  double upperMOPPHICAP  = upperScale * init("DGMOPP_DGHICAP");
    double lowerMOPPMOPP   = lowerScale * init("DGMOPP_DGMOPP");  double upperMOPPMOPP   = upperScale * init("DGMOPP_DGMOPP");
    double lowerMOPPTML    = lowerScale * init("DGMOPP_DGTML");  double upperMOPPTML    = upperScale * init("DGMOPP_DGTML");

    // ----------------------------------------------------------
    // DG_TML as PRE (9)
    // ----------------------------------------------------------
    double lowerTMLGC     = lowerScale * init("DGTML_DGGC");  double upperTMLGC     = upperScale * init("DGTML_DGGC");
    double lowerTMLMC     = lowerScale * init("DGTML_DGMC");  double upperTMLMC     = upperScale * init("DGTML_DGMC");
    double lowerTMLAAC    = lowerScale * init("DGTML_DGAAC");  double upperTMLAAC    = upperScale * init("DGTML_DGAAC");
    double lowerTMLBC     = lowerScale * init("DGTML_DGBC");  double upperTMLBC     = upperScale * init("DGTML_DGBC");
    double lowerTMLCCK    = lowerScale * init("DGTML_DGBCCCK");  double upperTMLCCK    = upperScale * init("DGTML_DGBCCCK");
    double lowerTMLHICAP  = lowerScale * init("DGTML_DGHICAP");  double upperTMLHICAP  = upperScale * init("DGTML_DGHICAP");
    double lowerTMLHIPP   = lowerScale * init("DGTML_DGHIPP");  double upperTMLHIPP   = upperScale * init("DGTML_DGHIPP");
    double lowerTMLMOPP   = lowerScale * init("DGTML_DGMOPP");  double upperTMLMOPP   = upperScale * init("DGTML_DGMOPP");
    double lowerTMLTML    = lowerScale * init("DGTML_DGTML");  double upperTMLTML    = upperScale * init("DGTML_DGTML");


    // ----------------------------------------------------------
    // Pack the bounds by connection name. packBounds() puts them in the order of the lines in
    // DGConnectionSetup.cpp (the optimizer's parameter order). Every connection needs one row;
    // a row for a name that is not a connection is an error.
    // ----------------------------------------------------------
    return packBounds("DGOptimizationBounds.cpp", parameter_names, {
        // DGGC targets
        {"LEC_DGGC", lowerLECGC, upperLECGC},
        {"MEC_DGGC", lowerMECGC, upperMECGC},
        {"DGMC_DGGC", lowerMCGC, upperMCGC},
        {"DGAAC_DGGC", lowerAACGC, upperAACGC},
        {"DGBC_DGGC", lowerBCGC, upperBCGC},
        {"DGBCCCK_DGGC", lowerCCKGC, upperCCKGC},
        {"DGHICAP_DGGC", lowerHICAPGC, upperHICAPGC},
        {"DGHIPP_DGGC", lowerHIPPGC, upperHIPPGC},
        {"DGMOPP_DGGC", lowerMOPPGC, upperMOPPGC},
        {"DGTML_DGGC", lowerTMLGC, upperTMLGC},
        // DGMC targets
        {"DGGC_DGMC", lowerGCMC, upperGCMC},
        {"DGMC_DGMC", lowerMCMC, upperMCMC},
        {"DGAAC_DGMC", lowerAACMC, upperAACMC},
        {"DGTML_DGMC", lowerTMLMC, upperTMLMC},
        // DGAAC targets
        {"LEC_DGAAC", lowerLECAAC, upperLECAAC},
        {"MEC_DGAAC", lowerMECAAC, upperMECAAC},
        {"DGGC_DGAAC", lowerGCAAC, upperGCAAC},
        {"DGMC_DGAAC", lowerMCAAC, upperMCAAC},
        {"DGBC_DGAAC", lowerBCAAC, upperBCAAC},
        {"DGBCCCK_DGAAC", lowerCCKAAC, upperCCKAAC},
        {"DGHICAP_DGAAC", lowerHICAPAAC, upperHICAPAAC},
        {"DGHIPP_DGAAC", lowerHIPPAAC, upperHIPPAAC},
        {"DGMOPP_DGAAC", lowerMOPPAAC, upperMOPPAAC},
        {"DGTML_DGAAC", lowerTMLAAC, upperTMLAAC},
        // DGBC targets
        {"LEC_DGBC", lowerLECBC, upperLECBC},
        {"MEC_DGBC", lowerMECBC, upperMECBC},
        {"DGGC_DGBC", lowerGCBC, upperGCBC},
        {"DGMC_DGBC", lowerMCBC, upperMCBC},
        {"DGBC_DGBC", lowerBCBC, upperBCBC},
        {"DGBCCCK_DGBC", lowerCCKBC, upperCCKBC},
        {"DGHICAP_DGBC", lowerHICAPBC, upperHICAPBC},
        {"DGHIPP_DGBC", lowerHIPPBC, upperHIPPBC},
        {"DGMOPP_DGBC", lowerMOPPBC, upperMOPPBC},
        {"DGTML_DGBC", lowerTMLBC, upperTMLBC},
        // DGBCCCK targets
        {"LEC_DGBCCCK", lowerLECCCK, upperLECCCK},
        {"MEC_DGBCCCK", lowerMECCCK, upperMECCCK},
        {"DGAAC_DGBCCCK", lowerAACCCK, upperAACCCK},
        {"DGBC_DGBCCCK", lowerBCCCK, upperBCCCK},
        {"DGBCCCK_DGBCCCK", lowerCCKCCK, upperCCKCCK},
        {"DGHICAP_DGBCCCK", lowerHICAPCCK, upperHICAPCCK},
        {"DGHIPP_DGBCCCK", lowerHIPPCCK, upperHIPPCCK},
        {"DGMOPP_DGBCCCK", lowerMOPPCCK, upperMOPPCCK},
        {"DGTML_DGBCCCK", lowerTMLCCK, upperTMLCCK},
        // DGHICAP targets
        {"LEC_DGHICAP", lowerLECHICAP, upperLECHICAP},
        {"MEC_DGHICAP", lowerMECHICAP, upperMECHICAP},
        {"DGGC_DGHICAP", lowerGCHICAP, upperGCHICAP},
        {"DGMC_DGHICAP", lowerMCHICAP, upperMCHICAP},
        {"DGBC_DGHICAP", lowerBCHICAP, upperBCHICAP},
        {"DGBCCCK_DGHICAP", lowerCCKHICAP, upperCCKHICAP},
        {"DGHICAP_DGHICAP", lowerHICAPHICAP, upperHICAPHICAP},
        {"DGHIPP_DGHICAP", lowerHIPPHICAP, upperHIPPHICAP},
        {"DGMOPP_DGHICAP", lowerMOPPHICAP, upperMOPPHICAP},
        {"DGTML_DGHICAP", lowerTMLHICAP, upperTMLHICAP},
        // DGHIPP targets
        {"DGGC_DGHIPP", lowerGCHIPP, upperGCHIPP},
        {"DGMC_DGHIPP", lowerMCHIPP, upperMCHIPP},
        {"DGTML_DGHIPP", lowerTMLHIPP, upperTMLHIPP},
        // DGMOPP targets
        {"LEC_DGMOPP", lowerLECMOPP, upperLECMOPP},
        {"MEC_DGMOPP", lowerMECMOPP, upperMECMOPP},
        {"DGHIPP_DGMOPP", lowerHIPPMOPP, upperHIPPMOPP},
        {"DGMOPP_DGMOPP", lowerMOPPMOPP, upperMOPPMOPP},
        {"DGTML_DGMOPP", lowerTMLMOPP, upperTMLMOPP},
        // DGTML targets
        {"LEC_DGTML", lowerLECTML, upperLECTML},
        {"MEC_DGTML", lowerMECTML, upperMECTML},
        {"DGHICAP_DGTML", lowerHICAPTML, upperHICAPTML},
        {"DGHIPP_DGTML", lowerHIPPTML, upperHIPPTML},
        {"DGMOPP_DGTML", lowerMOPPTML, upperMOPPTML},
        {"DGTML_DGTML", lowerTMLTML, upperTMLTML},
    });
}

}  // namespace hippomodel::DG
