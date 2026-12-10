// CA3 connection weights.
//
// NOTE (2026-12-09): makeCA3ConnectionEndpoints() was removed. The connections (name, presynaptic
// group, postsynaptic group) now come only from CA3ConnectionSetup.cpp. Every connection there
// needs one baseline weight here, under the same name, and every name here must be a connection
// there; the program stops with an error message otherwise.
// The scaling factors for a fixed-weight run (formerly run_only/CA3_RunOnlyWeights.cpp) are set below.
// Rebuild after changing anything in this file.

#include "hippomodel/region/CA3/CA3BaselineWeights.h"

namespace hippomodel::CA3 {

// ===========================================================================
// Baseline weights
// ===========================================================================
// These weights come from Stage 1 optimization: each connection's weight was fitted to its
// unitary EPSP (excitatory) or IPSP (inhibitory). The optimizer (hippomodel_optimize_CA3) always
// starts from these values and multiplies them by its scaling factors.
std::map<std::string, float> CA3BaselineWeights() {
    return {
    // EC_LEC (3), borrow: divided by 8; 
    {"LEC_CA3PC",  0.165f},//0.1; 0.165 PSP
    {"LEC_CA3AAC", 0.264f},//0.1; 2.11 borrow PSP, 2.11/8=0.264
    {"LEC_CA3BC",  0.1275f},//0.05; 1.02 borrow PSP, 1.02/8=0.1275
    
    // EC_MEC (3), borrow: divided by 8; 
    {"MEC_CA3PC",  0.165f},//0.1; 0.165 PSP
    {"MEC_CA3AAC", 0.264f},//0.1; 2.11 borrow PSP, 2.11/8=0.264
    {"MEC_CA3BC",  0.1275f},//0.05; 1.02 borrow PSP, 1.02/8=0.1275
    
    // DG_GC (6), borrow: divided by 5; 
    {"DGGC_CA3PC",    0.415f},//0.415; 0.83 estimated PSP based on external stimulation, could be too large (3.2mV, 135ms); try lower, 0.83/3=0.277
    {"DGGC_CA3AAC",   0.82f},//0.82; 4.1 borrow PSP, can further try 4.1/3 = 1.33
    {"DGGC_CA3BC",    0.281f},//0.281; 1.405 borrow PSP, can further try 1.405/3 = 0.468
    {"DGGC_CA3BCCCK", 0.263f},//0.263; 1.315 borrow PSP, can further try 1.315/3 = 0.438
    {"DGGC_CA3BisC",  0.206f},//0.206; 1.03 borrow PSP, can further try 1.03/3 = 0.343
    {"DGGC_CA3MFA",   0.3754f},//0.3754; 1.877 borrow PSP, can further try 1.877/3 = 0.626
    
    // CA3_PC (8), borrow: divided by 8;
    {"CA3PC_CA3PC",    0.00181f},//0.181 PSP; Gene: 0.1%-0.5% (1/1000-1/200) correct; 1%-100% (1/100-1) too large; take 0.1%-100% (1/1000-1/1), inital guess 1% = 0.00181
    {"CA3PC_CA3AAC",   0.35f},//0.14; 2.8 borrow PSP
    {"CA3PC_CA3BC",    0.1475f},//0.051; 1.18 borrow PSP
    {"CA3PC_CA3BCCCK", 0.455f},//0.36; 3.64 borrow PSP
    {"CA3PC_CA3BisC",  0.1813f},//0.14; 1.45 borrow PSP
    {"CA3PC_CA3MFA",   0.6613f},//0.53; 5.29 borrow PSP
    {"CA3PC_CA3OLM",   0.112f},//0.01; 0.112 (CA3PC-SO)
    {"CA3PC_CA3TL",    0.0168f},//0.01; 0.134 borrow PSP, divided by 5
    
    // CA3_AAC (1); borrow: divided by 5
    {"CA3AAC_CA3PC", 0.879f},//4.395 borrow PSP, divided by 5 = 0.879
    
    // CA3_BC (5); borrow: divided by 5
    {"CA3BC_CA3PC",    0.879f},//4.395 borrow PSP, divided by 5 = 0.879
    {"CA3BC_CA3BC",    0.1894f},//0.24; 0.947 borrow PSP from CA1
    {"CA3BC_CA3BCCCK", 0.0938f},//0.12; 0.469 borrow PSP from CA1
    {"CA3BC_CA3BisC",  0.668f},//0.87; 3.34 borrow PSP from CA1
    {"CA3BC_CA3MFA",   0.1164f},//0.15; 0.582 borrow PSP from CA1
    
    // CA3_BCCCK (6); borrow: divided by 5
    {"CA3BCCCK_CA3PC",    0.879f},//4.395 borrow PSP, divided by 5 = 0.879
    {"CA3BCCCK_CA3AAC",   0.3134f},//0.39; 1.567 borrow PSP from CA1
    {"CA3BCCCK_CA3BC",    0.1894f},//0.19; 0.947 borrow PSP from CA1
    {"CA3BCCCK_CA3BCCCK", 0.0938f},//0.094; 0.469 borrow PSP from CA1
    {"CA3BCCCK_CA3BisC",  0.668f},//0.7; 3.34 borrow PSP from CA1
    {"CA3BCCCK_CA3MFA",   0.1164f},//0.11; 0.582 borrow PSP from CA1
    
    // CA3_BisC (8); borrow: divided by 8
    {"CA3BisC_CA3PC",    0.549f},//4.395 borrow PSP, divided by 8 = 0.549
    {"CA3BisC_CA3AAC",   0.1959f},//0.19; 1.567 borrow PSP from CA1
    {"CA3BisC_CA3BC",    0.1184f},//0.12; 0.947 borrow PSP from CA1
    {"CA3BisC_CA3BCCCK", 0.0586f},//0.059; 0.469 borrow PSP from CA1
    {"CA3BisC_CA3BisC",  0.4175f},//0.435; 3.34 borrow PSP from CA1
    {"CA3BisC_CA3MFA",   0.073f},//0.073; 0.582 borrow PSP from CA1
    {"CA3BisC_CA3OLM",   0.051f},//0.05; 0.404 borrow PSP from CA1
    {"CA3BisC_CA3TL",    0.675f},//0.675; 5.4 borrow PSP from CA1
   
    // CA3_MFA (5); borrow: divided by 5
    {"CA3MFA_CA3PC",    0.879f},//4.395 borrow PSP, divided by 5 = 0.879
    {"CA3MFA_CA3BC",    0.1894f},//0.19; 0.947 borrow PSP from CA1
    {"CA3MFA_CA3BCCCK", 0.0938f},//0.094; 0.469 borrow PSP from CA1
    {"CA3MFA_CA3BisC",  0.668f},//0.7; 3.34 borrow PSP from CA1
    {"CA3MFA_CA3MFA",   0.1164f},//0.11; 0.582 borrow PSP from CA1
    
    // CA3_OLM (8); borrow: divided by 5
    {"CA3OLM_CA3PC",    0.879f},//4.395 borrow PSP, divided by 5 = 0.879
    {"CA3OLM_CA3AAC",   0.3134f},//0.39; 1.567 borrow PSP from CA1
    {"CA3OLM_CA3BC",    0.1894f},//0.19; 0.947 borrow PSP from CA1
    {"CA3OLM_CA3BCCCK", 0.0938f},//0.094; 0.469 borrow PSP from CA1
    {"CA3OLM_CA3BisC",  0.668f},//0.7; 3.34 borrow PSP from CA1
    {"CA3OLM_CA3MFA",   0.1164f},//0.11; 0.582 borrow PSP from CA1
    {"CA3OLM_CA3OLM",   0.081f},//0.101; 0.404 borrow PSP from CA1
    {"CA3OLM_CA3TL",    1.08f},//1.7; 5.4 borrow PSP from CA1
    
    // CA3_TL (8); borrow: divided by 8
    {"CA3TL_CA3PC",    0.549f},//4.395 borrow PSP, divided by 8 = 0.549
    {"CA3TL_CA3AAC",   0.1959f},//0.19; 1.567 borrow PSP from CA1
    {"CA3TL_CA3BC",    0.1184f},//0.12; 0.947 borrow PSP from CA1
    {"CA3TL_CA3BCCCK", 0.0586f},//0.059; 0.469 borrow PSP from CA1
    {"CA3TL_CA3BisC",  0.4175f},//0.435; 3.34 borrow PSP from CA1
    {"CA3TL_CA3MFA",   0.073f},//0.073; 0.582 borrow PSP from CA1
    {"CA3TL_CA3OLM",   0.051f},//0.05; 0.404 borrow PSP from CA1
    {"CA3TL_CA3TL",    0.675f},//0.675; 5.4 borrow PSP from CA1
};
}

// ===========================================================================
// Scaling factors for a fixed-weight run (hippomodel_run_CA3)
// ===========================================================================
// run weight = baseline weight (above) x scaling factor. Choose in config/hippomodel_run.toml:
//   [run] weights = "baseline"   every scaling factor is 1: the run uses the baseline weights above
//                                (to try weights by hand, edit the baseline weights above);
//   [run] weights = "optimized"  the run uses the 61 scaling factors written below.
//
// Paste the optimizer's scaling factors over the numbers between R"( and )" below:
//   - copied from nelder_mead_output (comma-separated) or from the terminal (space-separated);
//   - a whole nelder_mead_output row also works: it has 63 numbers (iteration, total loss,
//     then the 61 factors), and the first two are skipped;
//   - { } braces and an f suffix (5.462f) are allowed, so an old `{ ... }` vector line also works.
// The optimizer also writes its best factors to CA3_best_scaling_factors(scaleN).txt.
// The order is the order of the connectionIDs lines in CA3ConnectionSetup.cpp (= nelder_mead_output
// columns); the run prints every connection with its position, baseline, factor and weight:
//   CA3PC targets: 1=LEC_CA3PC 2=MEC_CA3PC 3=DGGC_CA3PC 4=CA3PC_CA3PC 5=CA3AAC_CA3PC 6=CA3BC_CA3PC 7=CA3BCCCK_CA3PC 8=CA3BisC_CA3PC 9=CA3MFA_CA3PC 10=CA3OLM_CA3PC 11=CA3TL_CA3PC
//   CA3AAC targets: 12=LEC_CA3AAC 13=MEC_CA3AAC 14=DGGC_CA3AAC 15=CA3PC_CA3AAC 16=CA3BCCCK_CA3AAC 17=CA3BisC_CA3AAC 18=CA3OLM_CA3AAC 19=CA3TL_CA3AAC
//   CA3BC targets: 20=LEC_CA3BC 21=MEC_CA3BC 22=DGGC_CA3BC 23=CA3PC_CA3BC 24=CA3BC_CA3BC 25=CA3BCCCK_CA3BC 26=CA3BisC_CA3BC 27=CA3MFA_CA3BC 28=CA3OLM_CA3BC 29=CA3TL_CA3BC
//   CA3BCCCK targets: 30=DGGC_CA3BCCCK 31=CA3PC_CA3BCCCK 32=CA3BC_CA3BCCCK 33=CA3BCCCK_CA3BCCCK 34=CA3BisC_CA3BCCCK 35=CA3MFA_CA3BCCCK 36=CA3OLM_CA3BCCCK 37=CA3TL_CA3BCCCK
//   CA3BisC targets: 38=DGGC_CA3BisC 39=CA3PC_CA3BisC 40=CA3BC_CA3BisC 41=CA3BCCCK_CA3BisC 42=CA3BisC_CA3BisC 43=CA3MFA_CA3BisC 44=CA3OLM_CA3BisC 45=CA3TL_CA3BisC
//   CA3MFA targets: 46=DGGC_CA3MFA 47=CA3PC_CA3MFA 48=CA3BC_CA3MFA 49=CA3BCCCK_CA3MFA 50=CA3BisC_CA3MFA 51=CA3MFA_CA3MFA 52=CA3OLM_CA3MFA 53=CA3TL_CA3MFA
//   CA3OLM targets: 54=CA3PC_CA3OLM 55=CA3BisC_CA3OLM 56=CA3OLM_CA3OLM 57=CA3TL_CA3OLM
//   CA3TL targets: 58=CA3PC_CA3TL 59=CA3BisC_CA3TL 60=CA3OLM_CA3TL 61=CA3TL_CA3TL
// Rebuild after changing this file.
std::string CA3OptimizedScalingFactors() {
    return R"(
1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
)";
}

}  // namespace hippomodel::CA3
