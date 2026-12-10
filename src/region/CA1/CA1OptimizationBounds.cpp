// CA1 optimizer bounds for the scaling factors (one per connection in CA1ConnectionSetup.cpp).
//
// NOTE (2026-12-09):
// - Bounds are packed by connection name at the end of this file. The former presynapticOrder
//   list and the index numbers are gone: init("LEC_DGGC") is the initial guess of that connection.
//   To add a connection, set its two bounds below and add one row to the packBounds list.
// - Excitatory/inhibitory groups for ProgressiveEI (the former spec.ei_registrations) are made
//   automatically, so there are no index numbers to edit: for each postsynaptic group, its
//   incoming connections whose presynaptic group was created as EXCITATORY_NEURON are its
//   excitatory inputs, and those from INHIBITORY_NEURON groups are its inhibitory inputs
//   (CA1ModelSetup.cpp). The optimizer prints the result when it starts ("[EI] ...").
//   Every postsynaptic group needs targetMean/lower/upper firing-rate values in
//   [loss.CA1] of hippomodel_optimization.toml.

#include "hippomodel/region/CA1/CA1OptimizationBounds.h"
#include "hippomodel/region/CA1/CA1BaselineWeights.h"

#include <algorithm>
#include <stdexcept>
#include <string>

namespace hippomodel::CA1 {

CA1OptimizationBounds makeCA1OptimizationBounds(const std::vector<std::string>& parameter_names,
                                              const std::vector<double>& initGuess) {
    // init(name): the initial guess of that connection (initGuess follows parameter_names).
    if (initGuess.size() != parameter_names.size())
        throw std::runtime_error("CA1 bounds: initial guess / parameter list size mismatch.");
    const auto init = [&](const std::string& name) -> double {
        const auto it = std::find(parameter_names.begin(), parameter_names.end(), name);
        if (it == parameter_names.end())
            throw std::runtime_error("CA1OptimizationBounds.cpp: " + name + " is not a connection in CA1ConnectionSetup.cpp");
        return initGuess[static_cast<size_t>(it - parameter_names.begin())];
    };
    const auto baselineWts = CA1BaselineWeights();
    const auto wt = [&](const std::string& name) -> double {
        const auto it = baselineWts.find(name);
        if (it == baselineWts.end()) {
            throw std::runtime_error("Missing CA1 baseline weight for " + name);
        }
        return static_cast<double>(it->second);
    };

    double lowerScale = 0.009f;
    double upperScale = 10.5f;//2.0
      
    // EC_LEC3 as PRE 
    double lowerLEC3PC   = lowerScale * init("LEC3_CA1PC");  double upperLEC3PC   = 18 / wt("LEC3_CA1PC");      // 18/0.9, 24 reach AP, use 18/ as upper bound
    double lowerLEC3AAC  = lowerScale * init("LEC3_CA1AAC");  double upperLEC3AAC  = 33 / wt("LEC3_CA1AAC");     // 33/0.8, 45 reach AP, use 33/ as upper bound
    double lowerLEC3BC   = lowerScale * init("LEC3_CA1BC");  double upperLEC3BC   = 22 / wt("LEC3_CA1BC");      // 22/0.37, 28 reach AP, use 22/ as upper bound
    double lowerLEC3CCK  = lowerScale * init("LEC3_CA1BCCCK");  double upperLEC3CCK  = 60 / wt("LEC3_CA1BCCCK");   // 60/0.9, 68 reach AP, use 60/ as upper bound
    double lowerLEC3NG   = lowerScale * init("LEC3_CA1NG");  double upperLEC3NG   = 5  / wt("LEC3_CA1NG");      // 5/0.55, 7 reach AP, use 5/ as upper bound

    // EC_MEC3 as PRE 
    double lowerMEC3PC   = lowerScale * init("MEC3_CA1PC");  double upperMEC3PC   = 18 / wt("MEC3_CA1PC");      // 18/0.9, 24 reach AP, use 18/ as upper bound
    double lowerMEC3AAC  = lowerScale * init("MEC3_CA1AAC");  double upperMEC3AAC  = 33 / wt("MEC3_CA1AAC");     // 33/0.8, 45 reach AP, use 33/ as upper bound
    double lowerMEC3BC   = lowerScale * init("MEC3_CA1BC");  double upperMEC3BC   = 22 / wt("MEC3_CA1BC");      // 22/0.37, 28 reach AP, use 22/ as upper bound
    double lowerMEC3CCK  = lowerScale * init("MEC3_CA1BCCCK");  double upperMEC3CCK  = 60 / wt("MEC3_CA1BCCCK");   // 66/0.9, 68 reach AP, use 60/ as upper bound
    double lowerMEC3NG   = lowerScale * init("MEC3_CA1NG");  double upperMEC3NG   = 5  / wt("MEC3_CA1NG");      // 5/0.55, 7 reach AP, use 5/ as upper bound

    // CA3_PC as PRE 
    double lowerCA3PC_PC   = lowerScale * init("CA3PC_CA1PC");  double upperCA3PC_PC   = 19 / wt("CA3PC_CA1PC");      // 19/0.255, 21 reach AP, use 19/ as upper bound
    double lowerCA3PC_AAC  = lowerScale * init("CA3PC_CA1AAC");  double upperCA3PC_AAC  = 33 / wt("CA3PC_CA1AAC");     // 33/2.72, 45 reach AP, use 33/ as upper bound
    double lowerCA3PC_BC   = lowerScale * init("CA3PC_CA1BC");  double upperCA3PC_BC   = 22 / wt("CA3PC_CA1BC");      // 22/1.42, 28 reach AP, use 22/ as upper bound
    double lowerCA3PC_CCK  = lowerScale * init("CA3PC_CA1BCCCK");  double upperCA3PC_CCK  = 60 / wt("CA3PC_CA1BCCCK");   // 60/4.52, 68 reach AP, use 60/ as upper bound
    double lowerCA3PC_BisC = lowerScale * init("CA3PC_CA1BisC");  double upperCA3PC_BisC = 28 / wt("CA3PC_CA1BisC");    // 28/3.89, 33 reach AP, use 28/ as upper bound
    double lowerCA3PC_OLM  = lowerScale * init("CA3PC_CA1OLM");  double upperCA3PC_OLM  = 6  / wt("CA3PC_CA1OLM");     // 6/1.27, 8 reach AP, use 6/ as upper bound
    double lowerCA3PC_TL   = lowerScale * init("CA3PC_CA1TL");  double upperCA3PC_TL   = 3  / wt("CA3PC_CA1TL");      // 3/0.647, 5 reach AP, use 3/ as upper bound

    // CA1_PC as PRE 
    double lowerCA1PC_PC   = lowerScale * init("CA1PC_CA1PC");  double upperCA1PC_PC   = 15 / wt("CA1PC_CA1PC");      // 15/1.63, 19 reach AP, use 15/ as upper bound
    double lowerCA1PC_AAC  = lowerScale * init("CA1PC_CA1AAC");  double upperCA1PC_AAC  = 35 / wt("CA1PC_CA1AAC");     // 35/7.75, 45 reach AP, use 35/ as upper bound
    double lowerCA1PC_BC   = lowerScale * init("CA1PC_CA1BC");  double upperCA1PC_BC   = 22 / wt("CA1PC_CA1BC");      // 22/2.84, 28 reach AP, use 22/ as upper bound
    double lowerCA1PC_CCK  = lowerScale * init("CA1PC_CA1BCCCK");  double upperCA1PC_CCK  = 60 / wt("CA1PC_CA1BCCCK");   // 60/12.7, 68 reach AP, use 60/ as upper bound
    double lowerCA1PC_BisC = lowerScale * init("CA1PC_CA1BisC");  double upperCA1PC_BisC = 28 / wt("CA1PC_CA1BisC");    // 28/5.23, 33 reach AP, use 28/ as upper bound
    double lowerCA1PC_OLM  = lowerScale * init("CA1PC_CA1OLM");  double upperCA1PC_OLM  = 6  / wt("CA1PC_CA1OLM");     // 6/1.27, 8 reach AP, use 6/ as upper bound
    double lowerCA1PC_TL   = lowerScale * init("CA1PC_CA1TL");  double upperCA1PC_TL   = 3  / wt("CA1PC_CA1TL");      // 3/0.49, 5 reach AP, use 3/ as upper bound

    // CA1_AAC as PRE  (index 24)
    double lowerCA1AAC_PC = lowerScale * init("CA1AAC_CA1PC"); double upperCA1AAC_PC = upperScale * init("CA1AAC_CA1PC");

    // CA1_BC as PRE 
    double lowerCA1BC_PC  = lowerScale * init("CA1BC_CA1PC"); double upperCA1BC_PC  = upperScale * init("CA1BC_CA1PC");
    double lowerCA1BC_AAC = lowerScale * init("CA1BC_CA1AAC"); double upperCA1BC_AAC = upperScale * init("CA1BC_CA1AAC");
    double lowerCA1BC_BC  = lowerScale * init("CA1BC_CA1BC"); double upperCA1BC_BC  = upperScale * init("CA1BC_CA1BC");
    double lowerCA1BC_CCK = lowerScale * init("CA1BC_CA1BCCCK"); double upperCA1BC_CCK = upperScale * init("CA1BC_CA1BCCCK"); // BCCCK
    double lowerCA1BC_BisC= lowerScale * init("CA1BC_CA1BisC"); double upperCA1BC_BisC= upperScale * init("CA1BC_CA1BisC");

    // CA1_BCCCK as PRE 
    double lowerCA1CCK_PC  = lowerScale * init("CA1BCCCK_CA1PC"); double upperCA1CCK_PC  = upperScale * init("CA1BCCCK_CA1PC");
    double lowerCA1CCK_AAC = lowerScale * init("CA1BCCCK_CA1AAC"); double upperCA1CCK_AAC = upperScale * init("CA1BCCCK_CA1AAC");
    double lowerCA1CCK_BC  = lowerScale * init("CA1BCCCK_CA1BC"); double upperCA1CCK_BC  = upperScale * init("CA1BCCCK_CA1BC");
    double lowerCA1CCK_CCK = lowerScale * init("CA1BCCCK_CA1BCCCK"); double upperCA1CCK_CCK = upperScale * init("CA1BCCCK_CA1BCCCK"); // BCCCK
    double lowerCA1CCK_BisC= lowerScale * init("CA1BCCCK_CA1BisC"); double upperCA1CCK_BisC= upperScale * init("CA1BCCCK_CA1BisC");

    // CA1_BisC as PRE  // use upper = 3.0
    double lowerCA1BisC_PC   = lowerScale * init("CA1BisC_CA1PC"); double upperCA1BisC_PC   = 1.5 * init("CA1BisC_CA1PC");
    double lowerCA1BisC_AAC  = lowerScale * init("CA1BisC_CA1AAC"); double upperCA1BisC_AAC  = upperScale * init("CA1BisC_CA1AAC");
    double lowerCA1BisC_BC   = lowerScale * init("CA1BisC_CA1BC"); double upperCA1BisC_BC   = upperScale * init("CA1BisC_CA1BC");
    double lowerCA1BisC_CCK  = lowerScale * init("CA1BisC_CA1BCCCK"); double upperCA1BisC_CCK  = upperScale * init("CA1BisC_CA1BCCCK"); // BCCCK
    double lowerCA1BisC_BisC = lowerScale * init("CA1BisC_CA1BisC"); double upperCA1BisC_BisC = 2.5 * init("CA1BisC_CA1BisC");// CA1 BisC
    double lowerCA1BisC_OLM  = lowerScale * init("CA1BisC_CA1OLM"); double upperCA1BisC_OLM  = upperScale * init("CA1BisC_CA1OLM");
    double lowerCA1BisC_TL   = lowerScale * init("CA1BisC_CA1TL"); double upperCA1BisC_TL   = 1.5 * init("CA1BisC_CA1TL");

    // CA1_NG as PRE 
    double lowerCA1NG_PC  = lowerScale * init("CA1NG_CA1PC"); double upperCA1NG_PC  = upperScale * init("CA1NG_CA1PC");
    double lowerCA1NG_AAC = lowerScale * init("CA1NG_CA1AAC"); double upperCA1NG_AAC = upperScale * init("CA1NG_CA1AAC");
    double lowerCA1NG_BC  = lowerScale * init("CA1NG_CA1BC"); double upperCA1NG_BC  = upperScale * init("CA1NG_CA1BC");
    double lowerCA1NG_CCK = lowerScale * init("CA1NG_CA1BCCCK"); double upperCA1NG_CCK = upperScale * init("CA1NG_CA1BCCCK"); // BCCCK
    double lowerCA1NG_NG  = lowerScale * init("CA1NG_CA1NG"); double upperCA1NG_NG  = upperScale * init("CA1NG_CA1NG");

    // CA1_OLM as PRE 
    double lowerCA1OLM_PC  = lowerScale * init("CA1OLM_CA1PC"); double upperCA1OLM_PC  = upperScale * init("CA1OLM_CA1PC");
    double lowerCA1OLM_AAC = lowerScale * init("CA1OLM_CA1AAC"); double upperCA1OLM_AAC = upperScale * init("CA1OLM_CA1AAC");
    double lowerCA1OLM_BC  = lowerScale * init("CA1OLM_CA1BC"); double upperCA1OLM_BC  = upperScale * init("CA1OLM_CA1BC");
    double lowerCA1OLM_CCK = lowerScale * init("CA1OLM_CA1BCCCK"); double upperCA1OLM_CCK = upperScale * init("CA1OLM_CA1BCCCK"); // BCCCK
    double lowerCA1OLM_NG  = lowerScale * init("CA1OLM_CA1NG"); double upperCA1OLM_NG  = upperScale * init("CA1OLM_CA1NG");

    // CA1_TL as PRE  // use upper = 3.0
    double lowerCA1TL_PC   = lowerScale * init("CA1TL_CA1PC"); double upperCA1TL_PC   = 1.5 * init("CA1TL_CA1PC");
    double lowerCA1TL_AAC  = lowerScale * init("CA1TL_CA1AAC"); double upperCA1TL_AAC  = upperScale * init("CA1TL_CA1AAC");
    double lowerCA1TL_BC   = lowerScale * init("CA1TL_CA1BC"); double upperCA1TL_BC   = upperScale * init("CA1TL_CA1BC");
    double lowerCA1TL_CCK  = lowerScale * init("CA1TL_CA1BCCCK"); double upperCA1TL_CCK  = upperScale * init("CA1TL_CA1BCCCK"); // BCCCK
    double lowerCA1TL_BisC = lowerScale * init("CA1TL_CA1BisC"); double upperCA1TL_BisC = 2.5 * init("CA1TL_CA1BisC");
    double lowerCA1TL_OLM  = lowerScale * init("CA1TL_CA1OLM"); double upperCA1TL_OLM  = upperScale * init("CA1TL_CA1OLM");
    double lowerCA1TL_TL   = lowerScale * init("CA1TL_CA1TL"); double upperCA1TL_TL   = 1.5 * init("CA1TL_CA1TL");

    // ----------------------------------------------------------
    // Pack the bounds by connection name. packBounds() puts them in the order of the lines in
    // CA1ConnectionSetup.cpp (the optimizer's parameter order). Every connection needs one row;
    // a row for a name that is not a connection is an error.
    // ----------------------------------------------------------
    return packBounds("CA1OptimizationBounds.cpp", parameter_names, {
        // CA1PC targets
        {"LEC3_CA1PC", lowerLEC3PC, upperLEC3PC},
        {"MEC3_CA1PC", lowerMEC3PC, upperMEC3PC},
        {"CA3PC_CA1PC", lowerCA3PC_PC, upperCA3PC_PC},
        {"CA1PC_CA1PC", lowerCA1PC_PC, upperCA1PC_PC},
        {"CA1AAC_CA1PC", lowerCA1AAC_PC, upperCA1AAC_PC},
        {"CA1BC_CA1PC", lowerCA1BC_PC, upperCA1BC_PC},
        {"CA1BCCCK_CA1PC", lowerCA1CCK_PC, upperCA1CCK_PC},
        {"CA1BisC_CA1PC", lowerCA1BisC_PC, upperCA1BisC_PC},
        {"CA1NG_CA1PC", lowerCA1NG_PC, upperCA1NG_PC},
        {"CA1OLM_CA1PC", lowerCA1OLM_PC, upperCA1OLM_PC},
        {"CA1TL_CA1PC", lowerCA1TL_PC, upperCA1TL_PC},
        // CA1AAC targets
        {"LEC3_CA1AAC", lowerLEC3AAC, upperLEC3AAC},
        {"MEC3_CA1AAC", lowerMEC3AAC, upperMEC3AAC},
        {"CA3PC_CA1AAC", lowerCA3PC_AAC, upperCA3PC_AAC},
        {"CA1PC_CA1AAC", lowerCA1PC_AAC, upperCA1PC_AAC},
        {"CA1BC_CA1AAC", lowerCA1BC_AAC, upperCA1BC_AAC},
        {"CA1BCCCK_CA1AAC", lowerCA1CCK_AAC, upperCA1CCK_AAC},
        {"CA1BisC_CA1AAC", lowerCA1BisC_AAC, upperCA1BisC_AAC},
        {"CA1NG_CA1AAC", lowerCA1NG_AAC, upperCA1NG_AAC},
        {"CA1OLM_CA1AAC", lowerCA1OLM_AAC, upperCA1OLM_AAC},
        {"CA1TL_CA1AAC", lowerCA1TL_AAC, upperCA1TL_AAC},
        // CA1BC targets
        {"LEC3_CA1BC", lowerLEC3BC, upperLEC3BC},
        {"MEC3_CA1BC", lowerMEC3BC, upperMEC3BC},
        {"CA3PC_CA1BC", lowerCA3PC_BC, upperCA3PC_BC},
        {"CA1PC_CA1BC", lowerCA1PC_BC, upperCA1PC_BC},
        {"CA1BC_CA1BC", lowerCA1BC_BC, upperCA1BC_BC},
        {"CA1BCCCK_CA1BC", lowerCA1CCK_BC, upperCA1CCK_BC},
        {"CA1BisC_CA1BC", lowerCA1BisC_BC, upperCA1BisC_BC},
        {"CA1NG_CA1BC", lowerCA1NG_BC, upperCA1NG_BC},
        {"CA1OLM_CA1BC", lowerCA1OLM_BC, upperCA1OLM_BC},
        {"CA1TL_CA1BC", lowerCA1TL_BC, upperCA1TL_BC},
        // CA1BCCCK targets
        {"LEC3_CA1BCCCK", lowerLEC3CCK, upperLEC3CCK},
        {"MEC3_CA1BCCCK", lowerMEC3CCK, upperMEC3CCK},
        {"CA3PC_CA1BCCCK", lowerCA3PC_CCK, upperCA3PC_CCK},
        {"CA1PC_CA1BCCCK", lowerCA1PC_CCK, upperCA1PC_CCK},
        {"CA1BC_CA1BCCCK", lowerCA1BC_CCK, upperCA1BC_CCK},
        {"CA1BCCCK_CA1BCCCK", lowerCA1CCK_CCK, upperCA1CCK_CCK},
        {"CA1BisC_CA1BCCCK", lowerCA1BisC_CCK, upperCA1BisC_CCK},
        {"CA1NG_CA1BCCCK", lowerCA1NG_CCK, upperCA1NG_CCK},
        {"CA1OLM_CA1BCCCK", lowerCA1OLM_CCK, upperCA1OLM_CCK},
        {"CA1TL_CA1BCCCK", lowerCA1TL_CCK, upperCA1TL_CCK},
        // CA1BisC targets
        {"CA3PC_CA1BisC", lowerCA3PC_BisC, upperCA3PC_BisC},
        {"CA1PC_CA1BisC", lowerCA1PC_BisC, upperCA1PC_BisC},
        {"CA1BC_CA1BisC", lowerCA1BC_BisC, upperCA1BC_BisC},
        {"CA1BCCCK_CA1BisC", lowerCA1CCK_BisC, upperCA1CCK_BisC},
        {"CA1BisC_CA1BisC", lowerCA1BisC_BisC, upperCA1BisC_BisC},
        {"CA1TL_CA1BisC", lowerCA1TL_BisC, upperCA1TL_BisC},
        // CA1NG targets
        {"LEC3_CA1NG", lowerLEC3NG, upperLEC3NG},
        {"MEC3_CA1NG", lowerMEC3NG, upperMEC3NG},
        {"CA1NG_CA1NG", lowerCA1NG_NG, upperCA1NG_NG},
        {"CA1OLM_CA1NG", lowerCA1OLM_NG, upperCA1OLM_NG},
        // CA1OLM targets
        {"CA3PC_CA1OLM", lowerCA3PC_OLM, upperCA3PC_OLM},
        {"CA1PC_CA1OLM", lowerCA1PC_OLM, upperCA1PC_OLM},
        {"CA1BisC_CA1OLM", lowerCA1BisC_OLM, upperCA1BisC_OLM},
        {"CA1TL_CA1OLM", lowerCA1TL_OLM, upperCA1TL_OLM},
        // CA1TL targets
        {"CA3PC_CA1TL", lowerCA3PC_TL, upperCA3PC_TL},
        {"CA1PC_CA1TL", lowerCA1PC_TL, upperCA1PC_TL},
        {"CA1BisC_CA1TL", lowerCA1BisC_TL, upperCA1BisC_TL},
        {"CA1TL_CA1TL", lowerCA1TL_TL, upperCA1TL_TL},
    });
}

}  // namespace hippomodel::CA1
