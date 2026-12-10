// CA1 connection weights.
//
// NOTE (2026-12-09): makeCA1ConnectionEndpoints() was removed. The connections (name, presynaptic
// group, postsynaptic group) now come only from CA1ConnectionSetup.cpp. Every connection there
// needs one baseline weight here, under the same name, and every name here must be a connection
// there; the program stops with an error message otherwise.
// The scaling factors for a fixed-weight run (formerly run_only/CA1_RunOnlyWeights.cpp) are set below.
// Rebuild after changing anything in this file.

#include "hippomodel/region/CA1/CA1BaselineWeights.h"

namespace hippomodel::CA1 {

// ===========================================================================
// Baseline weights
// ===========================================================================
// These weights come from Stage 1 optimization: each connection's weight was fitted to its
// unitary EPSP (excitatory) or IPSP (inhibitory). The optimizer (hippomodel_optimize_CA1) always
// starts from these values and multiplies them by its scaling factors.
std::map<std::string, float> CA1BaselineWeights() {
    return {
    // EC_LEC3 (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_NG}
    {"LEC3_CA1PC",    0.09f},//0.358 estimate PSP, 0.358/4=0.09
    {"LEC3_CA1AAC",   0.26f},//0.8 make up, 0.8/3 = 0.26
    {"LEC3_CA1BC",    0.185},//0.37 make up, 0.37/2=0.185
    {"LEC3_CA1BCCCK", 0.3f},//0.9 make-up PSP, 0.9/3=0.3
    {"LEC3_CA1NG",    0.55f},//0.55 PSP
    // EC_MEC3 (PRE) -> same 5
    {"MEC3_CA1PC",    0.09f},//0.358 estimate PSP, 0.358/4=0.09
    {"MEC3_CA1AAC",   0.26f},//0.8 make up, 0.8/3 = 0.26
    {"MEC3_CA1BC",    0.185f},//0.37 make up, 0.37/2=0.185
    {"MEC3_CA1BCCCK", 0.3f},//0.9 make-up PSP, 0.9/3=0.3
    {"MEC3_CA1NG",    0.55f},//0.55 PSP
    // CA3_PC (PRE) -> {PC, AAC, BC, BCCCK, BisC, OLM, TL}
    {"CA3PC_CA1PC",    0.098f},//0.39 PSP 0.39/4=0.098
    {"CA3PC_CA1AAC",   0.54f},//2.72 make-up PSP, 2.72/5=0.45
    {"CA3PC_CA1BC",    0.284f},//1.42 make-up PSP, 1.42/5=0.284
    {"CA3PC_CA1BCCCK", 0.9f},//4.52 make-up PSP, 4.52/5=0.9
    {"CA3PC_CA1BisC",  0.551f},//5.51 PSP; 5.51/10=0.551
    {"CA3PC_CA1OLM",   0.32f},//1.27 borrow PSP; 1.27/4=0.32
    {"CA3PC_CA1TL",    0.093f},//0.746 borrow PSP; 0.746/8=0.093
    // CA1_PC (PRE) -> same 7
    {"CA1PC_CA1PC",    0.247f},//0.99 PSP; 0.99/4=0.247
    {"CA1PC_CA1AAC",   0.968f},//7.75 borrow CA1PC-CA1BC PSP; 7.75/8=0.968
    {"CA1PC_CA1BC",    0.355f},//2.84 PSP, 2.84/8 = 0.355
    {"CA1PC_CA1BCCCK", 1.58f},//12.7 make-up PSP, 12.7/8 = 1.58
    {"CA1PC_CA1BisC",  0.883f},//8.83 PSP; 8.83/10=0.883
    {"CA1PC_CA1OLM",   0.159f},//1.27 PSP; 1.27/8=0.159
    {"CA1PC_CA1TL",    0.07f},//0.571 borrow PSP; 0.571/8=0.07
    // CA1_AAC (PRE) -> {CA1_PC}
    {"CA1AAC_CA1PC",   0.236f},//4.73 PSP, 4.73/20=0.236
    // CA1_BC (PRE) -> {PC, AAC, BC, BCCCK, BisC}
    {"CA1BC_CA1PC",    0.27f},//5.49 PSP, 5.49/20=0.27 - 67
    {"CA1BC_CA1AAC",   1.8f},//1.8 borrow BC PSP
    {"CA1BC_CA1BC",    0.947f},//0.947 PSP
    {"CA1BC_CA1BCCCK", 0.313f},//1.88, take BC-fast spiking INs PSP, 1.88/6 = 0.313
    {"CA1BC_CA1BisC",  1.88f},//1.88, take BC-fast spiking INs PSP
    // CA1_BCCCK (PRE) -> same 5
    {"CA1BCCCK_CA1PC",    0.27f},//5.49 PSP, 5.49/20=0.27 - 35
    {"CA1BCCCK_CA1AAC",   1.8f},//1.8 borrow BC PSP
    {"CA1BCCCK_CA1BC",    0.158f},// 0.947 borrow PSP, 0.947/6=0.158
    {"CA1BCCCK_CA1BCCCK", 0.375f},//1.88 borrow PSP, 1.88/5 = 0.375
    {"CA1BCCCK_CA1BisC",  1.88f},//1.88, borrow BC-fast spiking INs PSP
    // CA1_BisC (PRE) -> {PC, AAC, BC, BCCCK, BisC, OLM, TL}
    {"CA1BisC_CA1PC",    0.0244f},//2.44 PSP; 2.44/23=0.1 - 669
    {"CA1BisC_CA1AAC",   0.18f},//1.8 borrow BC PSP
    {"CA1BisC_CA1BC",    0.129f},// 1.29 PSP, 1.29/5 = 0.258
    {"CA1BisC_CA1BCCCK", 0.188f},//1.88 borrow PSP, 1.88/7 = 0.268
    {"CA1BisC_CA1BisC",  0.182f},//1.82 PSP; try 1.82/3=0.6 to compensate Vr; 0.62 works
    {"CA1BisC_CA1OLM",   0.1f},// 1.0 PSP, 1.0/2=0.5 to compensate Vr
    {"CA1BisC_CA1TL",    0.0138f},//0.138 borrow BC-fast spiking INs PSP, try 0.138/3=0.046 to compensate Vr
    // CA1_NG (PRE) -> {PC, AAC, BC, BCCCK, NG}
    {"CA1NG_CA1PC",    0.279f},// 2.79, 2.79/20=0.13 - 235
    {"CA1NG_CA1AAC",   1.8f},//1.8 borrow BC PSP
    {"CA1NG_CA1BC",    0.947f},// 0.947 borrow PSP
    {"CA1NG_CA1BCCCK", 0.47f},//1.88 borrow PSP, 1.88/4 = 0.47
    {"CA1NG_CA1NG",    3.7f},//3.7 PSP
    // CA1_OLM (PRE) -> {PC, AAC, BC, BCCCK, NG}
    {"CA1OLM_CA1PC",    0.279f},// 2.79, 2.79/20=0.13 - 104
    {"CA1OLM_CA1AAC",   1.8f},//1.8 borrow BC PSP
    {"CA1OLM_CA1BC",    0.947f},// 0.947 borrow PSP
    {"CA1OLM_CA1BCCCK", 0.47f},//1.88 borrow PSP, 1.88/4 = 0.47
    {"CA1OLM_CA1NG",    3.7f},//3.7 PSP
    // CA1_TL (PRE) -> {PC, AAC, BC, BCCCK, BisC, OLM, TL}
    {"CA1TL_CA1PC",    0.0244f},//2.44 PSP; 2.44/90=0.027 - 738
    {"CA1TL_CA1AAC",   0.18f},// 1.8 borrow PSP works, or 1.8/3=0.6
    {"CA1TL_CA1BC",    0.129f},// 1.29 PSP, 1.29/5 = 0.258
    {"CA1TL_CA1BCCCK", 0.188f},//1.88 borrow PSP, 1.88/7 = 0.268
    {"CA1TL_CA1BisC",  0.182f},//1.82 PSP; try 1.82/5=0.36
    {"CA1TL_CA1OLM",   0.1f},// 1.0 borrow PSP, or 1.0/3.5=0.286
    {"CA1TL_CA1TL",    0.0138f}//0.138 borrow BC-fast spiking INs PSP, try 0.138/3=0.046 to compensate Vr
};
}

// ===========================================================================
// Scaling factors for a fixed-weight run (hippomodel_run_CA1)
// ===========================================================================
// run weight = baseline weight (above) x scaling factor. Choose in config/hippomodel_run.toml:
//   [run] weights = "baseline"   every scaling factor is 1: the run uses the baseline weights above
//                                (to try weights by hand, edit the baseline weights above);
//   [run] weights = "optimized"  the run uses the 59 scaling factors written below.
//
// Paste the optimizer's scaling factors over the numbers between R"( and )" below:
//   - copied from nelder_mead_output (comma-separated) or from the terminal (space-separated);
//   - a whole nelder_mead_output row also works: it has 61 numbers (iteration, total loss,
//     then the 59 factors), and the first two are skipped;
//   - { } braces and an f suffix (5.462f) are allowed, so an old `{ ... }` vector line also works.
// The optimizer also writes its best factors to CA1_best_scaling_factors(scaleN).txt.
// The order is the order of the connectionIDs lines in CA1ConnectionSetup.cpp (= nelder_mead_output
// columns); the run prints every connection with its position, baseline, factor and weight:
//   CA1PC targets: 1=LEC3_CA1PC 2=MEC3_CA1PC 3=CA3PC_CA1PC 4=CA1PC_CA1PC 5=CA1AAC_CA1PC 6=CA1BC_CA1PC 7=CA1BCCCK_CA1PC 8=CA1BisC_CA1PC 9=CA1NG_CA1PC 10=CA1OLM_CA1PC 11=CA1TL_CA1PC
//   CA1AAC targets: 12=LEC3_CA1AAC 13=MEC3_CA1AAC 14=CA3PC_CA1AAC 15=CA1PC_CA1AAC 16=CA1BC_CA1AAC 17=CA1BCCCK_CA1AAC 18=CA1BisC_CA1AAC 19=CA1NG_CA1AAC 20=CA1OLM_CA1AAC 21=CA1TL_CA1AAC
//   CA1BC targets: 22=LEC3_CA1BC 23=MEC3_CA1BC 24=CA3PC_CA1BC 25=CA1PC_CA1BC 26=CA1BC_CA1BC 27=CA1BCCCK_CA1BC 28=CA1BisC_CA1BC 29=CA1NG_CA1BC 30=CA1OLM_CA1BC 31=CA1TL_CA1BC
//   CA1BCCCK targets: 32=LEC3_CA1BCCCK 33=MEC3_CA1BCCCK 34=CA3PC_CA1BCCCK 35=CA1PC_CA1BCCCK 36=CA1BC_CA1BCCCK 37=CA1BCCCK_CA1BCCCK 38=CA1BisC_CA1BCCCK 39=CA1NG_CA1BCCCK 40=CA1OLM_CA1BCCCK 41=CA1TL_CA1BCCCK
//   CA1BisC targets: 42=CA3PC_CA1BisC 43=CA1PC_CA1BisC 44=CA1BC_CA1BisC 45=CA1BCCCK_CA1BisC 46=CA1BisC_CA1BisC 47=CA1TL_CA1BisC
//   CA1NG targets: 48=LEC3_CA1NG 49=MEC3_CA1NG 50=CA1NG_CA1NG 51=CA1OLM_CA1NG
//   CA1OLM targets: 52=CA3PC_CA1OLM 53=CA1PC_CA1OLM 54=CA1BisC_CA1OLM 55=CA1TL_CA1OLM
//   CA1TL targets: 56=CA3PC_CA1TL 57=CA1PC_CA1TL 58=CA1BisC_CA1TL 59=CA1TL_CA1TL
// Rebuild after changing this file.
std::string CA1OptimizedScalingFactors() {
    return R"(
1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
)";
}

}  // namespace hippomodel::CA1
