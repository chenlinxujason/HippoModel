// CA3 optimizer bounds for the scaling factors (one per connection in CA3ConnectionSetup.cpp).
//
// NOTE (2026-12-09):
// - Bounds are packed by connection name at the end of this file. The former presynapticOrder
//   list and the index numbers are gone: init("LEC_DGGC") is the initial guess of that connection.
//   To add a connection, set its two bounds below and add one row to the packBounds list.
// - Excitatory/inhibitory groups for ProgressiveEI (the former spec.ei_registrations) are made
//   automatically, so there are no index numbers to edit: for each postsynaptic group, its
//   incoming connections whose presynaptic group was created as EXCITATORY_NEURON are its
//   excitatory inputs, and those from INHIBITORY_NEURON groups are its inhibitory inputs
//   (CA3ModelSetup.cpp). The optimizer prints the result when it starts ("[EI] ...").
//   Every postsynaptic group needs targetMean/lower/upper firing-rate values in
//   [loss.CA3] of hippomodel_optimization.toml.

#include "hippomodel/region/CA3/CA3OptimizationBounds.h"
#include "hippomodel/region/CA3/CA3BaselineWeights.h"

#include <algorithm>
#include <stdexcept>
#include <string>

namespace hippomodel::CA3 {

CA3OptimizationBounds makeCA3OptimizationBounds(const std::vector<std::string>& parameter_names,
                                              const std::vector<double>& initGuess) {
    // init(name): the initial guess of that connection (initGuess follows parameter_names).
    if (initGuess.size() != parameter_names.size())
        throw std::runtime_error("CA3 bounds: initial guess / parameter list size mismatch.");
    const auto init = [&](const std::string& name) -> double {
        const auto it = std::find(parameter_names.begin(), parameter_names.end(), name);
        if (it == parameter_names.end())
            throw std::runtime_error("CA3OptimizationBounds.cpp: " + name + " is not a connection in CA3ConnectionSetup.cpp");
        return initGuess[static_cast<size_t>(it - parameter_names.begin())];
    };
    const auto baselineWts = CA3BaselineWeights();
    const auto wt = [&](const std::string& name) -> double {
        const auto it = baselineWts.find(name);
        if (it == baselineWts.end()) {
            throw std::runtime_error("Missing CA3 baseline weight for " + name);
        }
        return static_cast<double>(it->second);
    };

    double lowerScale = 0.0099f;//0.0099
    double upperScale = 10.01f;//10.01

    // Upper EC/GC/PC - PC is calculated based on seperated AMPA:NMDA gain (1:0.268; 1:0.97; 1:1.633) and 21.543ms, 29.122ms decay time

    // --------------------------- EC_LEC as PRE ---------------------------
    double lowerLEC_CA3PC  = lowerScale * init("LEC_CA3PC");  double upperLEC_CA3PC  = 4.5 / wt("LEC_CA3PC");   // 8.2 reach AP, use 4.5 for lower undershoot
    double lowerLEC_CA3AAC = lowerScale * init("LEC_CA3AAC");  double upperLEC_CA3AAC = 2.4 / wt("LEC_CA3AAC");  // 3.4 reach AP
    double lowerLEC_CA3BC  = lowerScale * init("LEC_CA3BC");  double upperLEC_CA3BC  = 2.1 / wt("LEC_CA3BC");   // 3.1 reach AP

    // --------------------------- EC_MEC as PRE ---------------------------
    double lowerMEC_CA3PC  = lowerScale * init("MEC_CA3PC");  double upperMEC_CA3PC  = 4.5 / wt("MEC_CA3PC");   // 8.2 reach AP, use 4.5 for lower undershoot
    double lowerMEC_CA3AAC = lowerScale * init("MEC_CA3AAC");  double upperMEC_CA3AAC = 2.4 / wt("MEC_CA3AAC");  // 3.4 reach AP
    double lowerMEC_CA3BC  = lowerScale * init("MEC_CA3BC");  double upperMEC_CA3BC  = 2.1 / wt("MEC_CA3BC");   // 3.1 reach AP

    // --------------------------- DG_GC as PRE ----------------------------
    double lowerDGGC_CA3PC    = lowerScale * init("DGGC_CA3PC");   double upperDGGC_CA3PC    = 4.0 / wt("DGGC_CA3PC");     // 6.2 reach AP, use 4.0 for lower undershoot
    double lowerDGGC_CA3AAC   = lowerScale * init("DGGC_CA3AAC");   double upperDGGC_CA3AAC   = 2.7 / wt("DGGC_CA3AAC");    // 3.4 reach AP
    double lowerDGGC_CA3BC    = lowerScale * init("DGGC_CA3BC");   double upperDGGC_CA3BC    = 2.4 / wt("DGGC_CA3BC");     // 3.1 reach AP
    double lowerDGGC_CA3BCCCK = lowerScale * init("DGGC_CA3BCCCK");   double upperDGGC_CA3BCCCK = 3.7 / wt("DGGC_CA3BCCCK");  // 4.8 reach AP
    double lowerDGGC_CA3BisC  = lowerScale * init("DGGC_CA3BisC");  double upperDGGC_CA3BisC  = 3.0 / wt("DGGC_CA3BisC");   // 4.0 reach AP
    double lowerDGGC_CA3MFA   = lowerScale * init("DGGC_CA3MFA");  double upperDGGC_CA3MFA   = 4.8 / wt("DGGC_CA3MFA");    // 6.0 reach AP

    // --------------------------- CA3_PC as PRE ---------------------------
    double lowerCA3PC_CA3PC    = 1.0 / 10.0;                   double upperCA3PC_CA3PC    = 20;  // CA3PC-CA3PC; 
    double lowerCA3PC_CA3AAC   = lowerScale * init("CA3PC_CA3AAC");   double upperCA3PC_CA3AAC   = 2.4 / wt("CA3PC_CA3AAC");   // 3.4 reach AP
    double lowerCA3PC_CA3BC    = lowerScale * init("CA3PC_CA3BC");   double upperCA3PC_CA3BC    = 2.1 / wt("CA3PC_CA3BC");    // 3.1 reach AP
    double lowerCA3PC_CA3BCCCK = lowerScale * init("CA3PC_CA3BCCCK");   double upperCA3PC_CA3BCCCK = 3.2 / wt("CA3PC_CA3BCCCK"); // 4.8 reach AP
    double lowerCA3PC_CA3BisC  = lowerScale * init("CA3PC_CA3BisC");   double upperCA3PC_CA3BisC  = 2.5 / wt("CA3PC_CA3BisC");  // 4.0 reach AP
    double lowerCA3PC_CA3MFA   = lowerScale * init("CA3PC_CA3MFA");   double upperCA3PC_CA3MFA   = 4.0 / wt("CA3PC_CA3MFA");   // 6.0 reach AP
    double lowerCA3PC_CA3OLM   = lowerScale * init("CA3PC_CA3OLM");   double upperCA3PC_CA3OLM   = 1.1 / wt("CA3PC_CA3OLM");   // 1.8 reach AP
    double lowerCA3PC_CA3TL    = lowerScale * init("CA3PC_CA3TL");   double upperCA3PC_CA3TL    = 1.0 / wt("CA3PC_CA3TL");    // 1.6 reach AP

    // --------------------------- CA3_AAC as PRE -------------------------- (index 19)
    double lowerCA3AAC_CA3PC = lowerScale * init("CA3AAC_CA3PC");  double upperCA3AAC_CA3PC = upperScale * init("CA3AAC_CA3PC");


    // --------------------------- CA3_BC as PRE ---------------------------
    double lowerCA3BC_CA3PC    = lowerScale * init("CA3BC_CA3PC"); double upperCA3BC_CA3PC    = upperScale * init("CA3BC_CA3PC");
    double lowerCA3BC_CA3BC    = lowerScale * init("CA3BC_CA3BC"); double upperCA3BC_CA3BC    = upperScale * init("CA3BC_CA3BC");
    double lowerCA3BC_CA3BCCCK = lowerScale * init("CA3BC_CA3BCCCK"); double upperCA3BC_CA3BCCCK = upperScale * init("CA3BC_CA3BCCCK");
    double lowerCA3BC_CA3BisC  = lowerScale * init("CA3BC_CA3BisC"); double upperCA3BC_CA3BisC  = upperScale * init("CA3BC_CA3BisC");
    double lowerCA3BC_CA3MFA   = lowerScale * init("CA3BC_CA3MFA"); double upperCA3BC_CA3MFA   = upperScale * init("CA3BC_CA3MFA");


    // --------------------------- CA3_BCCCK as PRE ------------------------
    double lowerCA3BCCCK_CA3PC    = lowerScale * init("CA3BCCCK_CA3PC"); double upperCA3BCCCK_CA3PC    = upperScale * init("CA3BCCCK_CA3PC");
    double lowerCA3BCCCK_CA3AAC   = lowerScale * init("CA3BCCCK_CA3AAC"); double upperCA3BCCCK_CA3AAC   = upperScale * init("CA3BCCCK_CA3AAC");
    double lowerCA3BCCCK_CA3BC    = lowerScale * init("CA3BCCCK_CA3BC"); double upperCA3BCCCK_CA3BC    = upperScale * init("CA3BCCCK_CA3BC");
    double lowerCA3BCCCK_CA3BCCCK = lowerScale * init("CA3BCCCK_CA3BCCCK"); double upperCA3BCCCK_CA3BCCCK = upperScale * init("CA3BCCCK_CA3BCCCK");
    double lowerCA3BCCCK_CA3BisC  = lowerScale * init("CA3BCCCK_CA3BisC"); double upperCA3BCCCK_CA3BisC  = upperScale * init("CA3BCCCK_CA3BisC");
    double lowerCA3BCCCK_CA3MFA   = lowerScale * init("CA3BCCCK_CA3MFA"); double upperCA3BCCCK_CA3MFA   = upperScale * init("CA3BCCCK_CA3MFA");

    // --------------------------- CA3_BisC as PRE -------------------------
    double lowerCA3BisC_CA3PC    = lowerScale * init("CA3BisC_CA3PC"); double upperCA3BisC_CA3PC    = 5 * init("CA3BisC_CA3PC");// 5.0*init
    double lowerCA3BisC_CA3AAC   = lowerScale * init("CA3BisC_CA3AAC"); double upperCA3BisC_CA3AAC   = 5 * init("CA3BisC_CA3AAC");
    double lowerCA3BisC_CA3BC    = lowerScale * init("CA3BisC_CA3BC"); double upperCA3BisC_CA3BC    = 5 * init("CA3BisC_CA3BC");
    double lowerCA3BisC_CA3BCCCK = lowerScale * init("CA3BisC_CA3BCCCK"); double upperCA3BisC_CA3BCCCK = 5 * init("CA3BisC_CA3BCCCK");
    double lowerCA3BisC_CA3BisC  = lowerScale * init("CA3BisC_CA3BisC"); double upperCA3BisC_CA3BisC  = 5 * init("CA3BisC_CA3BisC");
    double lowerCA3BisC_CA3MFA   = lowerScale * init("CA3BisC_CA3MFA"); double upperCA3BisC_CA3MFA   = 5 * init("CA3BisC_CA3MFA");
    double lowerCA3BisC_CA3OLM   = lowerScale * init("CA3BisC_CA3OLM"); double upperCA3BisC_CA3OLM   = 5 * init("CA3BisC_CA3OLM");
    double lowerCA3BisC_CA3TL    = lowerScale * init("CA3BisC_CA3TL"); double upperCA3BisC_CA3TL    = 5 * init("CA3BisC_CA3TL");


    // --------------------------- CA3_MFA as PRE --------------------------
    double lowerCA3MFA_CA3PC    = lowerScale * init("CA3MFA_CA3PC"); double upperCA3MFA_CA3PC    = upperScale * init("CA3MFA_CA3PC");
    double lowerCA3MFA_CA3BC    = lowerScale * init("CA3MFA_CA3BC"); double upperCA3MFA_CA3BC    = upperScale * init("CA3MFA_CA3BC");
    double lowerCA3MFA_CA3BCCCK = lowerScale * init("CA3MFA_CA3BCCCK"); double upperCA3MFA_CA3BCCCK = upperScale * init("CA3MFA_CA3BCCCK");
    double lowerCA3MFA_CA3BisC  = lowerScale * init("CA3MFA_CA3BisC"); double upperCA3MFA_CA3BisC  = upperScale * init("CA3MFA_CA3BisC");
    double lowerCA3MFA_CA3MFA   = lowerScale * init("CA3MFA_CA3MFA"); double upperCA3MFA_CA3MFA   = upperScale * init("CA3MFA_CA3MFA");


    // --------------------------- CA3_OLM as PRE --------------------------
    double lowerCA3OLM_CA3PC    = lowerScale * init("CA3OLM_CA3PC"); double upperCA3OLM_CA3PC    = upperScale * init("CA3OLM_CA3PC");
    double lowerCA3OLM_CA3AAC   = lowerScale * init("CA3OLM_CA3AAC"); double upperCA3OLM_CA3AAC   = upperScale * init("CA3OLM_CA3AAC");
    double lowerCA3OLM_CA3BC    = lowerScale * init("CA3OLM_CA3BC"); double upperCA3OLM_CA3BC    = upperScale * init("CA3OLM_CA3BC");
    double lowerCA3OLM_CA3BCCCK = lowerScale * init("CA3OLM_CA3BCCCK"); double upperCA3OLM_CA3BCCCK = upperScale * init("CA3OLM_CA3BCCCK");
    double lowerCA3OLM_CA3BisC  = lowerScale * init("CA3OLM_CA3BisC"); double upperCA3OLM_CA3BisC  = upperScale * init("CA3OLM_CA3BisC");
    double lowerCA3OLM_CA3MFA   = lowerScale * init("CA3OLM_CA3MFA"); double upperCA3OLM_CA3MFA   = upperScale * init("CA3OLM_CA3MFA");
    double lowerCA3OLM_CA3OLM   = lowerScale * init("CA3OLM_CA3OLM"); double upperCA3OLM_CA3OLM   = upperScale * init("CA3OLM_CA3OLM");
    double lowerCA3OLM_CA3TL    = lowerScale * init("CA3OLM_CA3TL"); double upperCA3OLM_CA3TL    = upperScale * init("CA3OLM_CA3TL");


    // --------------------------- CA3_TL as PRE ---------------------------
    double lowerCA3TL_CA3PC    = lowerScale * init("CA3TL_CA3PC"); double upperCA3TL_CA3PC    = 5 * init("CA3TL_CA3PC");// 5.0*init
    double lowerCA3TL_CA3AAC   = lowerScale * init("CA3TL_CA3AAC"); double upperCA3TL_CA3AAC   = 5 * init("CA3TL_CA3AAC");
    double lowerCA3TL_CA3BC    = lowerScale * init("CA3TL_CA3BC"); double upperCA3TL_CA3BC    = 5 * init("CA3TL_CA3BC");
    double lowerCA3TL_CA3BCCCK = lowerScale * init("CA3TL_CA3BCCCK"); double upperCA3TL_CA3BCCCK = 5 * init("CA3TL_CA3BCCCK");
    double lowerCA3TL_CA3BisC  = lowerScale * init("CA3TL_CA3BisC"); double upperCA3TL_CA3BisC  = 5 * init("CA3TL_CA3BisC");
    double lowerCA3TL_CA3MFA   = lowerScale * init("CA3TL_CA3MFA"); double upperCA3TL_CA3MFA   = 5 * init("CA3TL_CA3MFA");
    double lowerCA3TL_CA3OLM   = lowerScale * init("CA3TL_CA3OLM"); double upperCA3TL_CA3OLM   = 5 * init("CA3TL_CA3OLM");
    double lowerCA3TL_CA3TL    = lowerScale * init("CA3TL_CA3TL"); double upperCA3TL_CA3TL    = 5 * init("CA3TL_CA3TL");
          
    // ============================================================================
    // Pack lower bounds and upper bounds in CA3ConnectionNames order (convergence), not divergence order, as output is logged in convergence order
    // ============================================================================

    // ----------------------------------------------------------
    // Pack the bounds by connection name. packBounds() puts them in the order of the lines in
    // CA3ConnectionSetup.cpp (the optimizer's parameter order). Every connection needs one row;
    // a row for a name that is not a connection is an error.
    // ----------------------------------------------------------
    return packBounds("CA3OptimizationBounds.cpp", parameter_names, {
        // CA3PC targets
        {"LEC_CA3PC", lowerLEC_CA3PC, upperLEC_CA3PC},
        {"MEC_CA3PC", lowerMEC_CA3PC, upperMEC_CA3PC},
        {"DGGC_CA3PC", lowerDGGC_CA3PC, upperDGGC_CA3PC},
        {"CA3PC_CA3PC", lowerCA3PC_CA3PC, upperCA3PC_CA3PC},
        {"CA3AAC_CA3PC", lowerCA3AAC_CA3PC, upperCA3AAC_CA3PC},
        {"CA3BC_CA3PC", lowerCA3BC_CA3PC, upperCA3BC_CA3PC},
        {"CA3BCCCK_CA3PC", lowerCA3BCCCK_CA3PC, upperCA3BCCCK_CA3PC},
        {"CA3BisC_CA3PC", lowerCA3BisC_CA3PC, upperCA3BisC_CA3PC},
        {"CA3MFA_CA3PC", lowerCA3MFA_CA3PC, upperCA3MFA_CA3PC},
        {"CA3OLM_CA3PC", lowerCA3OLM_CA3PC, upperCA3OLM_CA3PC},
        {"CA3TL_CA3PC", lowerCA3TL_CA3PC, upperCA3TL_CA3PC},
        // CA3AAC targets
        {"LEC_CA3AAC", lowerLEC_CA3AAC, upperLEC_CA3AAC},
        {"MEC_CA3AAC", lowerMEC_CA3AAC, upperMEC_CA3AAC},
        {"DGGC_CA3AAC", lowerDGGC_CA3AAC, upperDGGC_CA3AAC},
        {"CA3PC_CA3AAC", lowerCA3PC_CA3AAC, upperCA3PC_CA3AAC},
        {"CA3BCCCK_CA3AAC", lowerCA3BCCCK_CA3AAC, upperCA3BCCCK_CA3AAC},
        {"CA3BisC_CA3AAC", lowerCA3BisC_CA3AAC, upperCA3BisC_CA3AAC},
        {"CA3OLM_CA3AAC", lowerCA3OLM_CA3AAC, upperCA3OLM_CA3AAC},
        {"CA3TL_CA3AAC", lowerCA3TL_CA3AAC, upperCA3TL_CA3AAC},
        // CA3BC targets
        {"LEC_CA3BC", lowerLEC_CA3BC, upperLEC_CA3BC},
        {"MEC_CA3BC", lowerMEC_CA3BC, upperMEC_CA3BC},
        {"DGGC_CA3BC", lowerDGGC_CA3BC, upperDGGC_CA3BC},
        {"CA3PC_CA3BC", lowerCA3PC_CA3BC, upperCA3PC_CA3BC},
        {"CA3BC_CA3BC", lowerCA3BC_CA3BC, upperCA3BC_CA3BC},
        {"CA3BCCCK_CA3BC", lowerCA3BCCCK_CA3BC, upperCA3BCCCK_CA3BC},
        {"CA3BisC_CA3BC", lowerCA3BisC_CA3BC, upperCA3BisC_CA3BC},
        {"CA3MFA_CA3BC", lowerCA3MFA_CA3BC, upperCA3MFA_CA3BC},
        {"CA3OLM_CA3BC", lowerCA3OLM_CA3BC, upperCA3OLM_CA3BC},
        {"CA3TL_CA3BC", lowerCA3TL_CA3BC, upperCA3TL_CA3BC},
        // CA3BCCCK targets
        {"DGGC_CA3BCCCK", lowerDGGC_CA3BCCCK, upperDGGC_CA3BCCCK},
        {"CA3PC_CA3BCCCK", lowerCA3PC_CA3BCCCK, upperCA3PC_CA3BCCCK},
        {"CA3BC_CA3BCCCK", lowerCA3BC_CA3BCCCK, upperCA3BC_CA3BCCCK},
        {"CA3BCCCK_CA3BCCCK", lowerCA3BCCCK_CA3BCCCK, upperCA3BCCCK_CA3BCCCK},
        {"CA3BisC_CA3BCCCK", lowerCA3BisC_CA3BCCCK, upperCA3BisC_CA3BCCCK},
        {"CA3MFA_CA3BCCCK", lowerCA3MFA_CA3BCCCK, upperCA3MFA_CA3BCCCK},
        {"CA3OLM_CA3BCCCK", lowerCA3OLM_CA3BCCCK, upperCA3OLM_CA3BCCCK},
        {"CA3TL_CA3BCCCK", lowerCA3TL_CA3BCCCK, upperCA3TL_CA3BCCCK},
        // CA3BisC targets
        {"DGGC_CA3BisC", lowerDGGC_CA3BisC, upperDGGC_CA3BisC},
        {"CA3PC_CA3BisC", lowerCA3PC_CA3BisC, upperCA3PC_CA3BisC},
        {"CA3BC_CA3BisC", lowerCA3BC_CA3BisC, upperCA3BC_CA3BisC},
        {"CA3BCCCK_CA3BisC", lowerCA3BCCCK_CA3BisC, upperCA3BCCCK_CA3BisC},
        {"CA3BisC_CA3BisC", lowerCA3BisC_CA3BisC, upperCA3BisC_CA3BisC},
        {"CA3MFA_CA3BisC", lowerCA3MFA_CA3BisC, upperCA3MFA_CA3BisC},
        {"CA3OLM_CA3BisC", lowerCA3OLM_CA3BisC, upperCA3OLM_CA3BisC},
        {"CA3TL_CA3BisC", lowerCA3TL_CA3BisC, upperCA3TL_CA3BisC},
        // CA3MFA targets
        {"DGGC_CA3MFA", lowerDGGC_CA3MFA, upperDGGC_CA3MFA},
        {"CA3PC_CA3MFA", lowerCA3PC_CA3MFA, upperCA3PC_CA3MFA},
        {"CA3BC_CA3MFA", lowerCA3BC_CA3MFA, upperCA3BC_CA3MFA},
        {"CA3BCCCK_CA3MFA", lowerCA3BCCCK_CA3MFA, upperCA3BCCCK_CA3MFA},
        {"CA3BisC_CA3MFA", lowerCA3BisC_CA3MFA, upperCA3BisC_CA3MFA},
        {"CA3MFA_CA3MFA", lowerCA3MFA_CA3MFA, upperCA3MFA_CA3MFA},
        {"CA3OLM_CA3MFA", lowerCA3OLM_CA3MFA, upperCA3OLM_CA3MFA},
        {"CA3TL_CA3MFA", lowerCA3TL_CA3MFA, upperCA3TL_CA3MFA},
        // CA3OLM targets
        {"CA3PC_CA3OLM", lowerCA3PC_CA3OLM, upperCA3PC_CA3OLM},
        {"CA3BisC_CA3OLM", lowerCA3BisC_CA3OLM, upperCA3BisC_CA3OLM},
        {"CA3OLM_CA3OLM", lowerCA3OLM_CA3OLM, upperCA3OLM_CA3OLM},
        {"CA3TL_CA3OLM", lowerCA3TL_CA3OLM, upperCA3TL_CA3OLM},
        // CA3TL targets
        {"CA3PC_CA3TL", lowerCA3PC_CA3TL, upperCA3PC_CA3TL},
        {"CA3BisC_CA3TL", lowerCA3BisC_CA3TL, upperCA3BisC_CA3TL},
        {"CA3OLM_CA3TL", lowerCA3OLM_CA3TL, upperCA3OLM_CA3TL},
        {"CA3TL_CA3TL", lowerCA3TL_CA3TL, upperCA3TL_CA3TL},
    });
}

}  // namespace hippomodel::CA3
