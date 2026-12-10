//-----------------------------------------------------------------------
// MAIN CONNECTIVITY-LOADING SNIPPET (DIVERGENCE STYLE: PRE -> POST)
//-----------------------------------------------------------------------

std::map<std::string, std::map<int, std::vector<int>>> div_EC_LEC;
std::map<std::string, std::map<int, std::vector<int>>> div_EC_MEC;
std::map<std::string, std::map<int, std::vector<int>>> div_DG_GC;
std::map<std::string, std::map<int, std::vector<int>>> div_CA3_PC;
std::map<std::string, std::map<int, std::vector<int>>> div_CA3_AAC;
std::map<std::string, std::map<int, std::vector<int>>> div_CA3_BC;
std::map<std::string, std::map<int, std::vector<int>>> div_CA3_BCCCK;
std::map<std::string, std::map<int, std::vector<int>>> div_CA3_BisC;
std::map<std::string, std::map<int, std::vector<int>>> div_CA3_MFA;
std::map<std::string, std::map<int, std::vector<int>>> div_CA3_OLM;
std::map<std::string, std::map<int, std::vector<int>>> div_CA3_TL;


// ==========================================================================
// CA3_PC (Pyramidal Cells): PRE ∈ { EC_LEC, EC_MEC, CA3_PC, DG_GC,
//                                  CA3_AAC, CA3_BC, CA3_BCCCK, CA3_BisC,
//                                  CA3_MFA, CA3_OLM, CA3_TL }
// ==========================================================================

// EC-LEC -> CA3_PC
std::cout << "Loading EC_LEC to CA3_PC" << std::endl;
std::map<int, std::vector<int>> div_EC_LEC_CA3_PC;
for (int i = IDrange_EC_LEC[0]; i <= IDrange_EC_LEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-LEC/CA3-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_PC[0];
    div_EC_LEC_CA3_PC.emplace(i - IDrange_EC_LEC[0], div_data );
}

// EC-MEC -> CA3_PC
std::cout << "Loading EC_MEC to CA3_PC" << std::endl;
std::map<int, std::vector<int>> div_EC_MEC_CA3_PC;
for (int i = IDrange_EC_MEC[0]; i <= IDrange_EC_MEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-MEC/CA3-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_PC[0];
    div_EC_MEC_CA3_PC.emplace(i - IDrange_EC_MEC[0], div_data );
}

// CA3-PC -> CA3_PC
std::cout << "Loading CA3_PC to CA3_PC" << std::endl;
std::map<int, std::vector<int>> div_CA3_PC_CA3_PC;
for (int i = IDrange_CA3_PC[0]; i <= IDrange_CA3_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-PC/CA3-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_PC[0];
    div_CA3_PC_CA3_PC.emplace(i - IDrange_CA3_PC[0], div_data );
}

// DG-GC -> CA3_PC
std::cout << "Loading DG_GC to CA3_PC" << std::endl;
std::map<int, std::vector<int>> div_DG_GC_CA3_PC;
for (int i = IDrange_DG_GC[0]; i <= IDrange_DG_GC[1]; i++) {
    std::string dataset_div_post = "Div/DG-GC/CA3-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_PC[0];
    div_DG_GC_CA3_PC.emplace(i - IDrange_DG_GC[0], div_data );
}

// CA3-AAC -> CA3_PC
std::cout << "Loading CA3_AAC to CA3_PC" << std::endl;
std::map<int, std::vector<int>> div_CA3_AAC_CA3_PC;
for (int i = IDrange_CA3_AAC[0]; i <= IDrange_CA3_AAC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-AAC/CA3-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_PC[0];
    div_CA3_AAC_CA3_PC.emplace(i - IDrange_CA3_AAC[0], div_data );
}

// CA3-BC -> CA3_PC
std::cout << "Loading CA3_BC to CA3_PC" << std::endl;
std::map<int, std::vector<int>> div_CA3_BC_CA3_PC;
for (int i = IDrange_CA3_BC[0]; i <= IDrange_CA3_BC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-BC/CA3-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_PC[0];
    div_CA3_BC_CA3_PC.emplace(i - IDrange_CA3_BC[0], div_data );
}

// CA3-BCCCK -> CA3_PC
std::cout << "Loading CA3_BCCCK to CA3_PC" << std::endl;
std::map<int, std::vector<int>> div_CA3_BCCCK_CA3_PC;
for (int i = IDrange_CA3_BCCCK[0]; i <= IDrange_CA3_BCCCK[1]; i++) {
    std::string dataset_div_post = "Div/CA3-BCCCK/CA3-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_PC[0];
    div_CA3_BCCCK_CA3_PC.emplace(i - IDrange_CA3_BCCCK[0], div_data );
}

// CA3-Bistratified -> CA3_PC
std::cout << "Loading CA3_BisC to CA3_PC" << std::endl;
std::map<int, std::vector<int>> div_CA3_BisC_CA3_PC;
for (int i = IDrange_CA3_BisC[0]; i <= IDrange_CA3_BisC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-Bistratified/CA3-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_PC[0];
    div_CA3_BisC_CA3_PC.emplace(i - IDrange_CA3_BisC[0], div_data );
}

// CA3-MFA -> CA3_PC
std::cout << "Loading CA3_MFA to CA3_PC" << std::endl;
std::map<int, std::vector<int>> div_CA3_MFA_CA3_PC;
for (int i = IDrange_CA3_MFA[0]; i <= IDrange_CA3_MFA[1]; i++) {
    std::string dataset_div_post = "Div/CA3-MFA/CA3-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_PC[0];
    div_CA3_MFA_CA3_PC.emplace(i - IDrange_CA3_MFA[0], div_data );
}

// CA3-OLM -> CA3_PC
std::cout << "Loading CA3_OLM to CA3_PC" << std::endl;
std::map<int, std::vector<int>> div_CA3_OLM_CA3_PC;
for (int i = IDrange_CA3_OLM[0]; i <= IDrange_CA3_OLM[1]; i++) {
    std::string dataset_div_post = "Div/CA3-OLM/CA3-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_PC[0];
    div_CA3_OLM_CA3_PC.emplace(i - IDrange_CA3_OLM[0], div_data );
}

// CA3-Trilaminar -> CA3_PC
std::cout << "Loading CA3_TL to CA3_PC" << std::endl;
std::map<int, std::vector<int>> div_CA3_TL_CA3_PC;
for (int i = IDrange_CA3_TL[0]; i <= IDrange_CA3_TL[1]; i++) {
    std::string dataset_div_post = "Div/CA3-Trilaminar/CA3-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_PC[0];
    div_CA3_TL_CA3_PC.emplace(i - IDrange_CA3_TL[0], div_data );
}

// Register PRE maps (targets: CA3_PC)
div_EC_LEC.emplace("CA3_PC", div_EC_LEC_CA3_PC );
div_EC_MEC.emplace("CA3_PC", div_EC_MEC_CA3_PC );
div_CA3_PC.emplace("CA3_PC", div_CA3_PC_CA3_PC );
div_DG_GC.emplace("CA3_PC", div_DG_GC_CA3_PC );
div_CA3_AAC.emplace("CA3_PC", div_CA3_AAC_CA3_PC );
div_CA3_BC.emplace("CA3_PC", div_CA3_BC_CA3_PC );
div_CA3_BCCCK.emplace("CA3_PC", div_CA3_BCCCK_CA3_PC );
div_CA3_BisC.emplace("CA3_PC", div_CA3_BisC_CA3_PC );
div_CA3_MFA.emplace("CA3_PC", div_CA3_MFA_CA3_PC );
div_CA3_OLM.emplace("CA3_PC", div_CA3_OLM_CA3_PC );
div_CA3_TL.emplace("CA3_PC", div_CA3_TL_CA3_PC );


// ==========================================================================
// CA3_BC: PRE ∈ { EC_LEC, EC_MEC, DG_GC, CA3_PC, CA3_BC, CA3_BCCCK,
//                 CA3_BisC, CA3_MFA, CA3_OLM, CA3_TL }
// ==========================================================================

// EC-LEC -> CA3_BC
std::cout << "Loading EC_LEC to CA3_BC" << std::endl;
std::map<int, std::vector<int>> div_EC_LEC_CA3_BC;
for (int i = IDrange_EC_LEC[0]; i <= IDrange_EC_LEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-LEC/CA3-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BC[0];
    div_EC_LEC_CA3_BC.emplace(i - IDrange_EC_LEC[0], div_data );
}

// EC-MEC -> CA3_BC
std::cout << "Loading EC_MEC to CA3_BC" << std::endl;
std::map<int, std::vector<int>> div_EC_MEC_CA3_BC;
for (int i = IDrange_EC_MEC[0]; i <= IDrange_EC_MEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-MEC/CA3-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BC[0];
    div_EC_MEC_CA3_BC.emplace(i - IDrange_EC_MEC[0], div_data );
}

// DG-GC -> CA3_BC
std::cout << "Loading DG_GC to CA3_BC" << std::endl;
std::map<int, std::vector<int>> div_DG_GC_CA3_BC;
for (int i = IDrange_DG_GC[0]; i <= IDrange_DG_GC[1]; i++) {
    std::string dataset_div_post = "Div/DG-GC/CA3-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BC[0];
    div_DG_GC_CA3_BC.emplace(i - IDrange_DG_GC[0], div_data );
}

// CA3-PC -> CA3_BC
std::cout << "Loading CA3_PC to CA3_BC" << std::endl;
std::map<int, std::vector<int>> div_CA3_PC_CA3_BC;
for (int i = IDrange_CA3_PC[0]; i <= IDrange_CA3_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-PC/CA3-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BC[0];
    div_CA3_PC_CA3_BC.emplace(i - IDrange_CA3_PC[0], div_data );
}

// CA3-BC -> CA3_BC
std::cout << "Loading CA3_BC to CA3_BC" << std::endl;
std::map<int, std::vector<int>> div_CA3_BC_CA3_BC;
for (int i = IDrange_CA3_BC[0]; i <= IDrange_CA3_BC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-BC/CA3-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BC[0];
    div_CA3_BC_CA3_BC.emplace(i - IDrange_CA3_BC[0], div_data );
}

// CA3-BCCCK -> CA3_BC
std::cout << "Loading CA3_BCCCK to CA3_BC" << std::endl;
std::map<int, std::vector<int>> div_CA3_BCCCK_CA3_BC;
for (int i = IDrange_CA3_BCCCK[0]; i <= IDrange_CA3_BCCCK[1]; i++) {
    std::string dataset_div_post = "Div/CA3-BCCCK/CA3-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BC[0];
    div_CA3_BCCCK_CA3_BC.emplace(i - IDrange_CA3_BCCCK[0], div_data );
}

// CA3-Bistratified -> CA3_BC
std::cout << "Loading CA3_BisC to CA3_BC" << std::endl;
std::map<int, std::vector<int>> div_CA3_BisC_CA3_BC;
for (int i = IDrange_CA3_BisC[0]; i <= IDrange_CA3_BisC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-Bistratified/CA3-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BC[0];
    div_CA3_BisC_CA3_BC.emplace(i - IDrange_CA3_BisC[0], div_data );
}

// CA3-MFA -> CA3_BC
std::cout << "Loading CA3_MFA to CA3_BC" << std::endl;
std::map<int, std::vector<int>> div_CA3_MFA_CA3_BC;
for (int i = IDrange_CA3_MFA[0]; i <= IDrange_CA3_MFA[1]; i++) {
    std::string dataset_div_post = "Div/CA3-MFA/CA3-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BC[0];
    div_CA3_MFA_CA3_BC.emplace(i - IDrange_CA3_MFA[0], div_data );
}

// CA3-OLM -> CA3_BC
std::cout << "Loading CA3_OLM to CA3_BC" << std::endl;
std::map<int, std::vector<int>> div_CA3_OLM_CA3_BC;
for (int i = IDrange_CA3_OLM[0]; i <= IDrange_CA3_OLM[1]; i++) {
    std::string dataset_div_post = "Div/CA3-OLM/CA3-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BC[0];
    div_CA3_OLM_CA3_BC.emplace(i - IDrange_CA3_OLM[0], div_data );
}

// CA3-Trilaminar -> CA3_BC
std::cout << "Loading CA3_TL to CA3_BC" << std::endl;
std::map<int, std::vector<int>> div_CA3_TL_CA3_BC;
for (int i = IDrange_CA3_TL[0]; i <= IDrange_CA3_TL[1]; i++) {
    std::string dataset_div_post = "Div/CA3-Trilaminar/CA3-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BC[0];
    div_CA3_TL_CA3_BC.emplace(i - IDrange_CA3_TL[0], div_data );
}

// Register PRE maps (targets: CA3_BC)
div_EC_LEC.emplace("CA3_BC", div_EC_LEC_CA3_BC );
div_EC_MEC.emplace("CA3_BC", div_EC_MEC_CA3_BC );
div_DG_GC.emplace("CA3_BC", div_DG_GC_CA3_BC );
div_CA3_PC.emplace("CA3_BC", div_CA3_PC_CA3_BC );
div_CA3_BC.emplace("CA3_BC", div_CA3_BC_CA3_BC );
div_CA3_BCCCK.emplace("CA3_BC", div_CA3_BCCCK_CA3_BC );
div_CA3_BisC.emplace("CA3_BC", div_CA3_BisC_CA3_BC );
div_CA3_MFA.emplace("CA3_BC", div_CA3_MFA_CA3_BC );
div_CA3_OLM.emplace("CA3_BC", div_CA3_OLM_CA3_BC );
div_CA3_TL.emplace("CA3_BC", div_CA3_TL_CA3_BC );


// ==========================================================================
// CA3_AAC: PRE ∈ { EC_LEC, EC_MEC, DG_GC, CA3_PC, CA3_BCCCK, CA3_BisC, CA3_OLM, CA3_TL }
// ==========================================================================

// EC-LEC -> CA3_AAC
std::cout << "Loading EC_LEC to CA3_AAC" << std::endl;
std::map<int, std::vector<int>> div_EC_LEC_CA3_AAC;
for (int i = IDrange_EC_LEC[0]; i <= IDrange_EC_LEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-LEC/CA3-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_AAC[0];
    div_EC_LEC_CA3_AAC.emplace(i - IDrange_EC_LEC[0], div_data );
}

// EC-MEC -> CA3_AAC
std::cout << "Loading EC_MEC to CA3_AAC" << std::endl;
std::map<int, std::vector<int>> div_EC_MEC_CA3_AAC;
for (int i = IDrange_EC_MEC[0]; i <= IDrange_EC_MEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-MEC/CA3-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_AAC[0];
    div_EC_MEC_CA3_AAC.emplace(i - IDrange_EC_MEC[0], div_data );
}

// DG-GC -> CA3_AAC
std::cout << "Loading DG_GC to CA3_AAC" << std::endl;
std::map<int, std::vector<int>> div_DG_GC_CA3_AAC;
for (int i = IDrange_DG_GC[0]; i <= IDrange_DG_GC[1]; i++) {
    std::string dataset_div_post = "Div/DG-GC/CA3-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_AAC[0];
    div_DG_GC_CA3_AAC.emplace(i - IDrange_DG_GC[0], div_data );
}

// CA3-PC -> CA3_AAC
std::cout << "Loading CA3_PC to CA3_AAC" << std::endl;
std::map<int, std::vector<int>> div_CA3_PC_CA3_AAC;
for (int i = IDrange_CA3_PC[0]; i <= IDrange_CA3_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-PC/CA3-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_AAC[0];
    div_CA3_PC_CA3_AAC.emplace(i - IDrange_CA3_PC[0], div_data );
}

// CA3-BCCCK -> CA3_AAC
std::cout << "Loading CA3_BCCCK to CA3_AAC" << std::endl;
std::map<int, std::vector<int>> div_CA3_BCCCK_CA3_AAC;
for (int i = IDrange_CA3_BCCCK[0]; i <= IDrange_CA3_BCCCK[1]; i++) {
    std::string dataset_div_post = "Div/CA3-BCCCK/CA3-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_AAC[0];
    div_CA3_BCCCK_CA3_AAC.emplace(i - IDrange_CA3_BCCCK[0], div_data );
}

// CA3-Bistratified -> CA3_AAC
std::cout << "Loading CA3_BisC to CA3_AAC" << std::endl;
std::map<int, std::vector<int>> div_CA3_BisC_CA3_AAC;
for (int i = IDrange_CA3_BisC[0]; i <= IDrange_CA3_BisC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-Bistratified/CA3-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_AAC[0];
    div_CA3_BisC_CA3_AAC.emplace(i - IDrange_CA3_BisC[0], div_data );
}

// CA3-OLM -> CA3_AAC
std::cout << "Loading CA3_OLM to CA3_AAC" << std::endl;
std::map<int, std::vector<int>> div_CA3_OLM_CA3_AAC;
for (int i = IDrange_CA3_OLM[0]; i <= IDrange_CA3_OLM[1]; i++) {
    std::string dataset_div_post = "Div/CA3-OLM/CA3-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_AAC[0];
    div_CA3_OLM_CA3_AAC.emplace(i - IDrange_CA3_OLM[0], div_data );
}

// CA3-Trilaminar -> CA3_AAC
std::cout << "Loading CA3_TL to CA3_AAC" << std::endl;
std::map<int, std::vector<int>> div_CA3_TL_CA3_AAC;
for (int i = IDrange_CA3_TL[0]; i <= IDrange_CA3_TL[1]; i++) {
    std::string dataset_div_post = "Div/CA3-Trilaminar/CA3-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_AAC[0];
    div_CA3_TL_CA3_AAC.emplace(i - IDrange_CA3_TL[0], div_data );
}

// Register PRE maps (targets: CA3_AAC)
div_EC_LEC.emplace("CA3_AAC", div_EC_LEC_CA3_AAC );
div_EC_MEC.emplace("CA3_AAC", div_EC_MEC_CA3_AAC );
div_DG_GC.emplace("CA3_AAC", div_DG_GC_CA3_AAC );
div_CA3_PC.emplace("CA3_AAC", div_CA3_PC_CA3_AAC );
div_CA3_BCCCK.emplace("CA3_AAC", div_CA3_BCCCK_CA3_AAC );
div_CA3_BisC.emplace("CA3_AAC", div_CA3_BisC_CA3_AAC );
div_CA3_OLM.emplace("CA3_AAC", div_CA3_OLM_CA3_AAC );
div_CA3_TL.emplace("CA3_AAC", div_CA3_TL_CA3_AAC );


// ==========================================================================
// CA3_BCCCK: PRE ∈ { DG_GC, CA3_PC, CA3_BC, CA3_BisC, CA3_MFA, CA3_OLM, CA3_TL }
// ==========================================================================

// DG-GC -> CA3_BCCCK
std::cout << "Loading DG_GC to CA3_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_DG_GC_CA3_BCCCK;
for (int i = IDrange_DG_GC[0]; i <= IDrange_DG_GC[1]; i++) {
    std::string dataset_div_post = "Div/DG-GC/CA3-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BCCCK[0];
    div_DG_GC_CA3_BCCCK.emplace(i - IDrange_DG_GC[0], div_data );
}

// CA3-PC -> CA3_BCCCK
std::cout << "Loading CA3_PC to CA3_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_CA3_PC_CA3_BCCCK;
for (int i = IDrange_CA3_PC[0]; i <= IDrange_CA3_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-PC/CA3-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BCCCK[0];
    div_CA3_PC_CA3_BCCCK.emplace(i - IDrange_CA3_PC[0], div_data );
}

// CA3-BC -> CA3_BCCCK
std::cout << "Loading CA3_BC to CA3_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_CA3_BC_CA3_BCCCK;
for (int i = IDrange_CA3_BC[0]; i <= IDrange_CA3_BC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-BC/CA3-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BCCCK[0];
    div_CA3_BC_CA3_BCCCK.emplace(i - IDrange_CA3_BC[0], div_data );
}

// CA3-BCCCK -> CA3_BCCCK
std::cout << "Loading CA3_BCCCK to CA3_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_CA3_BCCCK_CA3_BCCCK;
for (int i = IDrange_CA3_BCCCK[0]; i <= IDrange_CA3_BCCCK[1]; i++) {
    std::string dataset_div_post = "Div/CA3-BCCCK/CA3-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BCCCK[0];
    div_CA3_BCCCK_CA3_BCCCK.emplace(i - IDrange_CA3_BCCCK[0], div_data );
}

// CA3-Bistratified -> CA3_BCCCK
std::cout << "Loading CA3_BisC to CA3_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_CA3_BisC_CA3_BCCCK;
for (int i = IDrange_CA3_BisC[0]; i <= IDrange_CA3_BisC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-Bistratified/CA3-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BCCCK[0];
    div_CA3_BisC_CA3_BCCCK.emplace(i - IDrange_CA3_BisC[0], div_data );
}

// CA3-MFA -> CA3_BCCCK
std::cout << "Loading CA3_MFA to CA3_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_CA3_MFA_CA3_BCCCK;
for (int i = IDrange_CA3_MFA[0]; i <= IDrange_CA3_MFA[1]; i++) {
    std::string dataset_div_post = "Div/CA3-MFA/CA3-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BCCCK[0];
    div_CA3_MFA_CA3_BCCCK.emplace(i - IDrange_CA3_MFA[0], div_data );
}

// CA3-OLM -> CA3_BCCCK
std::cout << "Loading CA3_OLM to CA3_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_CA3_OLM_CA3_BCCCK;
for (int i = IDrange_CA3_OLM[0]; i <= IDrange_CA3_OLM[1]; i++) {
    std::string dataset_div_post = "Div/CA3-OLM/CA3-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BCCCK[0];
    div_CA3_OLM_CA3_BCCCK.emplace(i - IDrange_CA3_OLM[0], div_data );
}

// CA3-Trilaminar -> CA3_BCCCK
std::cout << "Loading CA3_TL to CA3_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_CA3_TL_CA3_BCCCK;
for (int i = IDrange_CA3_TL[0]; i <= IDrange_CA3_TL[1]; i++) {
    std::string dataset_div_post = "Div/CA3-Trilaminar/CA3-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BCCCK[0];
    div_CA3_TL_CA3_BCCCK.emplace(i - IDrange_CA3_TL[0], div_data );
}

// Register PRE maps (targets: CA3_BCCCK)
div_DG_GC.emplace("CA3_BCCCK", div_DG_GC_CA3_BCCCK );
div_CA3_PC.emplace("CA3_BCCCK", div_CA3_PC_CA3_BCCCK );
div_CA3_BC.emplace("CA3_BCCCK", div_CA3_BC_CA3_BCCCK );
div_CA3_BCCCK.emplace("CA3_BCCCK", div_CA3_BCCCK_CA3_BCCCK );
div_CA3_BisC.emplace("CA3_BCCCK", div_CA3_BisC_CA3_BCCCK );
div_CA3_MFA.emplace("CA3_BCCCK", div_CA3_MFA_CA3_BCCCK );
div_CA3_OLM.emplace("CA3_BCCCK", div_CA3_OLM_CA3_BCCCK );
div_CA3_TL.emplace("CA3_BCCCK", div_CA3_TL_CA3_BCCCK );


// ==========================================================================
// CA3_BisC: PRE ∈ { DG_GC, CA3_PC, CA3_BC, CA3_BisC, CA3_MFA, CA3_OLM, CA3_TL }
// ==========================================================================

// DG-GC -> CA3_BisC
std::cout << "Loading DG_GC to CA3_BisC" << std::endl;
std::map<int, std::vector<int>> div_DG_GC_CA3_BisC;
for (int i = IDrange_DG_GC[0]; i <= IDrange_DG_GC[1]; i++) {
    std::string dataset_div_post = "Div/DG-GC/CA3-Bistratified/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BisC[0];
    div_DG_GC_CA3_BisC.emplace(i - IDrange_DG_GC[0], div_data );
}

// CA3-PC -> CA3_BisC
std::cout << "Loading CA3_PC to CA3_BisC" << std::endl;
std::map<int, std::vector<int>> div_CA3_PC_CA3_BisC;
for (int i = IDrange_CA3_PC[0]; i <= IDrange_CA3_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-PC/CA3-Bistratified/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BisC[0];
    div_CA3_PC_CA3_BisC.emplace(i - IDrange_CA3_PC[0], div_data );
}

// CA3-BC -> CA3_BisC
std::cout << "Loading CA3_BC to CA3_BisC" << std::endl;
std::map<int, std::vector<int>> div_CA3_BC_CA3_BisC;
for (int i = IDrange_CA3_BC[0]; i <= IDrange_CA3_BC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-BC/CA3-Bistratified/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BisC[0];
    div_CA3_BC_CA3_BisC.emplace(i - IDrange_CA3_BC[0], div_data );
}

// CA3-BCCCK -> CA3_BisC
std::cout << "Loading CA3_BCCCK to CA3_BisC" << std::endl;
std::map<int, std::vector<int>> div_CA3_BCCCK_CA3_BisC;
for (int i = IDrange_CA3_BCCCK[0]; i <= IDrange_CA3_BCCCK[1]; i++) {
    std::string dataset_div_post = "Div/CA3-BCCCK/CA3-Bistratified/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BisC[0];
    div_CA3_BCCCK_CA3_BisC.emplace(i - IDrange_CA3_BCCCK[0], div_data );
}

// CA3-BisC -> CA3_BisC
std::cout << "Loading CA3_BisC to CA3_BisC" << std::endl;
std::map<int, std::vector<int>> div_CA3_BisC_CA3_BisC;
for (int i = IDrange_CA3_BisC[0]; i <= IDrange_CA3_BisC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-Bistratified/CA3-Bistratified/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BisC[0];
    div_CA3_BisC_CA3_BisC.emplace(i - IDrange_CA3_BisC[0], div_data );
}

// CA3-MFA -> CA3_BisC
std::cout << "Loading CA3_MFA to CA3_BisC" << std::endl;
std::map<int, std::vector<int>> div_CA3_MFA_CA3_BisC;
for (int i = IDrange_CA3_MFA[0]; i <= IDrange_CA3_MFA[1]; i++) {
    std::string dataset_div_post = "Div/CA3-MFA/CA3-Bistratified/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BisC[0];
    div_CA3_MFA_CA3_BisC.emplace(i - IDrange_CA3_MFA[0], div_data );
}

// CA3-OLM -> CA3_BisC
std::cout << "Loading CA3_OLM to CA3_BisC" << std::endl;
std::map<int, std::vector<int>> div_CA3_OLM_CA3_BisC;
for (int i = IDrange_CA3_OLM[0]; i <= IDrange_CA3_OLM[1]; i++) {
    std::string dataset_div_post = "Div/CA3-OLM/CA3-Bistratified/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BisC[0];
    div_CA3_OLM_CA3_BisC.emplace(i - IDrange_CA3_OLM[0], div_data );
}

// CA3-Trilaminar -> CA3_BisC
std::cout << "Loading CA3_TL to CA3_BisC" << std::endl;
std::map<int, std::vector<int>> div_CA3_TL_CA3_BisC;
for (int i = IDrange_CA3_TL[0]; i <= IDrange_CA3_TL[1]; i++) {
    std::string dataset_div_post = "Div/CA3-Trilaminar/CA3-Bistratified/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_BisC[0];
    div_CA3_TL_CA3_BisC.emplace(i - IDrange_CA3_TL[0], div_data );
}

// Register PRE maps (targets: CA3_BisC)
div_DG_GC.emplace("CA3_BisC", div_DG_GC_CA3_BisC );
div_CA3_PC.emplace("CA3_BisC", div_CA3_PC_CA3_BisC );
div_CA3_BC.emplace("CA3_BisC", div_CA3_BC_CA3_BisC );
div_CA3_BCCCK.emplace("CA3_BisC", div_CA3_BCCCK_CA3_BisC );
div_CA3_BisC.emplace("CA3_BisC", div_CA3_BisC_CA3_BisC );
div_CA3_MFA.emplace("CA3_BisC", div_CA3_MFA_CA3_BisC );
div_CA3_OLM.emplace("CA3_BisC", div_CA3_OLM_CA3_BisC );
div_CA3_TL.emplace("CA3_BisC", div_CA3_TL_CA3_BisC );


// ==========================================================================
// CA3_MFA: PRE ∈ { DG_GC, CA3_PC, CA3_BC, CA3_BCCCK, CA3_BisC,
//                  CA3_MFA, CA3_OLM, CA3_TL }
// ==========================================================================

// DG-GC -> CA3_MFA
std::cout << "Loading DG_GC to CA3_MFA" << std::endl;
std::map<int, std::vector<int>> div_DG_GC_CA3_MFA;
for (int i = IDrange_DG_GC[0]; i <= IDrange_DG_GC[1]; i++) {
    std::string dataset_div_post = "Div/DG-GC/CA3-MFA/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_MFA[0];
    div_DG_GC_CA3_MFA.emplace(i - IDrange_DG_GC[0], div_data );
}

// CA3-PC -> CA3_MFA
std::cout << "Loading CA3_PC to CA3_MFA" << std::endl;
std::map<int, std::vector<int>> div_CA3_PC_CA3_MFA;
for (int i = IDrange_CA3_PC[0]; i <= IDrange_CA3_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-PC/CA3-MFA/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_MFA[0];
    div_CA3_PC_CA3_MFA.emplace(i - IDrange_CA3_PC[0], div_data );
}

// CA3-BC -> CA3_MFA
std::cout << "Loading CA3_BC to CA3_MFA" << std::endl;
std::map<int, std::vector<int>> div_CA3_BC_CA3_MFA;
for (int i = IDrange_CA3_BC[0]; i <= IDrange_CA3_BC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-BC/CA3-MFA/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_MFA[0];
    div_CA3_BC_CA3_MFA.emplace(i - IDrange_CA3_BC[0], div_data );
}

// CA3-BCCCK -> CA3_MFA
std::cout << "Loading CA3_BCCCK to CA3_MFA" << std::endl;
std::map<int, std::vector<int>> div_CA3_BCCCK_CA3_MFA;
for (int i = IDrange_CA3_BCCCK[0]; i <= IDrange_CA3_BCCCK[1]; i++) {
    std::string dataset_div_post = "Div/CA3-BCCCK/CA3-MFA/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_MFA[0];
    div_CA3_BCCCK_CA3_MFA.emplace(i - IDrange_CA3_BCCCK[0], div_data );
}

// CA3-Bistratified -> CA3_MFA
std::cout << "Loading CA3_BisC to CA3_MFA" << std::endl;
std::map<int, std::vector<int>> div_CA3_BisC_CA3_MFA;
for (int i = IDrange_CA3_BisC[0]; i <= IDrange_CA3_BisC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-Bistratified/CA3-MFA/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_MFA[0];
    div_CA3_BisC_CA3_MFA.emplace(i - IDrange_CA3_BisC[0], div_data );
}

// CA3-MFA -> CA3_MFA
std::cout << "Loading CA3_MFA to CA3_MFA" << std::endl;
std::map<int, std::vector<int>> div_CA3_MFA_CA3_MFA;
for (int i = IDrange_CA3_MFA[0]; i <= IDrange_CA3_MFA[1]; i++) {
    std::string dataset_div_post = "Div/CA3-MFA/CA3-MFA/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_MFA[0];
    div_CA3_MFA_CA3_MFA.emplace(i - IDrange_CA3_MFA[0], div_data );
}

// CA3-OLM -> CA3_MFA
std::cout << "Loading CA3_OLM to CA3_MFA" << std::endl;
std::map<int, std::vector<int>> div_CA3_OLM_CA3_MFA;
for (int i = IDrange_CA3_OLM[0]; i <= IDrange_CA3_OLM[1]; i++) {
    std::string dataset_div_post = "Div/CA3-OLM/CA3-MFA/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_MFA[0];
    div_CA3_OLM_CA3_MFA.emplace(i - IDrange_CA3_OLM[0], div_data );
}

// CA3-Trilaminar -> CA3_MFA
std::cout << "Loading CA3_TL to CA3_MFA" << std::endl;
std::map<int, std::vector<int>> div_CA3_TL_CA3_MFA;
for (int i = IDrange_CA3_TL[0]; i <= IDrange_CA3_TL[1]; i++) {
    std::string dataset_div_post = "Div/CA3-Trilaminar/CA3-MFA/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_MFA[0];
    div_CA3_TL_CA3_MFA.emplace(i - IDrange_CA3_TL[0], div_data );
}

// Register PRE maps (targets: CA3_MFA)
div_DG_GC.emplace("CA3_MFA", div_DG_GC_CA3_MFA );
div_CA3_PC.emplace("CA3_MFA", div_CA3_PC_CA3_MFA );
div_CA3_BC.emplace("CA3_MFA", div_CA3_BC_CA3_MFA );
div_CA3_BCCCK.emplace("CA3_MFA", div_CA3_BCCCK_CA3_MFA );
div_CA3_BisC.emplace("CA3_MFA", div_CA3_BisC_CA3_MFA );
div_CA3_MFA.emplace("CA3_MFA", div_CA3_MFA_CA3_MFA );
div_CA3_OLM.emplace("CA3_MFA", div_CA3_OLM_CA3_MFA );
div_CA3_TL.emplace("CA3_MFA", div_CA3_TL_CA3_MFA );


// ==========================================================================
// CA3_OLM: PRE ∈ { CA3_PC, CA3_BisC, CA3_OLM, CA3_TL }
// ==========================================================================

// CA3-PC -> CA3_OLM
std::cout << "Loading CA3_PC to CA3_OLM" << std::endl;
std::map<int, std::vector<int>> div_CA3_PC_CA3_OLM;
for (int i = IDrange_CA3_PC[0]; i <= IDrange_CA3_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-PC/CA3-OLM/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_OLM[0];
    div_CA3_PC_CA3_OLM.emplace(i - IDrange_CA3_PC[0], div_data );
}

// CA3-BisC -> CA3_OLM
std::cout << "Loading CA3_BisC to CA3_OLM" << std::endl;
std::map<int, std::vector<int>> div_CA3_BisC_CA3_OLM;
for (int i = IDrange_CA3_BisC[0]; i <= IDrange_CA3_BisC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-Bistratified/CA3-OLM/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_OLM[0];
    div_CA3_BisC_CA3_OLM.emplace(i - IDrange_CA3_BisC[0], div_data );
}

// CA3-OLM -> CA3_OLM
std::cout << "Loading CA3_OLM to CA3_OLM" << std::endl;
std::map<int, std::vector<int>> div_CA3_OLM_CA3_OLM;
for (int i = IDrange_CA3_OLM[0]; i <= IDrange_CA3_OLM[1]; i++) {
    std::string dataset_div_post = "Div/CA3-OLM/CA3-OLM/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_OLM[0];
    div_CA3_OLM_CA3_OLM.emplace(i - IDrange_CA3_OLM[0], div_data );
}

// CA3-Trilaminar -> CA3_OLM
std::cout << "Loading CA3_TL to CA3_OLM" << std::endl;
std::map<int, std::vector<int>> div_CA3_TL_CA3_OLM;
for (int i = IDrange_CA3_TL[0]; i <= IDrange_CA3_TL[1]; i++) {
    std::string dataset_div_post = "Div/CA3-Trilaminar/CA3-OLM/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_OLM[0];
    div_CA3_TL_CA3_OLM.emplace(i - IDrange_CA3_TL[0], div_data );
}

// Register PRE maps (targets: CA3_OLM)
div_CA3_PC.emplace("CA3_OLM", div_CA3_PC_CA3_OLM );
div_CA3_BisC.emplace("CA3_OLM", div_CA3_BisC_CA3_OLM );
div_CA3_OLM.emplace("CA3_OLM", div_CA3_OLM_CA3_OLM );
div_CA3_TL.emplace("CA3_OLM", div_CA3_TL_CA3_OLM );


// ==========================================================================
// CA3_TL: PRE ∈ { CA3_PC }   (only, per convergence snippet)
// ==========================================================================

// CA3-PC -> CA3_TL
std::cout << "Loading CA3_PC to CA3_TL" << std::endl;
std::map<int, std::vector<int>> div_CA3_PC_CA3_TL;
for (int i = IDrange_CA3_PC[0]; i <= IDrange_CA3_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-PC/CA3-Trilaminar/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_TL[0];
    div_CA3_PC_CA3_TL.emplace(i - IDrange_CA3_PC[0], div_data );
}

// CA3-BisC -> CA3_TL
std::cout << "Loading CA3_BisC to CA3_TL" << std::endl;
std::map<int, std::vector<int>> div_CA3_BisC_CA3_TL;
for (int i = IDrange_CA3_BisC[0]; i <= IDrange_CA3_BisC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-Bistratified/CA3-Trilaminar/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_TL[0];
    div_CA3_BisC_CA3_TL.emplace(i - IDrange_CA3_BisC[0], div_data );
}

// CA3-OLM -> CA3_TL
std::cout << "Loading CA3_OLM to CA3_TL" << std::endl;
std::map<int, std::vector<int>> div_CA3_OLM_CA3_TL;
for (int i = IDrange_CA3_OLM[0]; i <= IDrange_CA3_OLM[1]; i++) {
    std::string dataset_div_post = "Div/CA3-OLM/CA3-Trilaminar/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_TL[0];
    div_CA3_OLM_CA3_TL.emplace(i - IDrange_CA3_OLM[0], div_data );
}

// CA3-TL -> CA3_TL
std::cout << "Loading CA3_TL to CA3_TL" << std::endl;
std::map<int, std::vector<int>> div_CA3_TL_CA3_TL;
for (int i = IDrange_CA3_TL[0]; i <= IDrange_CA3_TL[1]; i++) {
    std::string dataset_div_post = "Div/CA3-Trilaminar/CA3-Trilaminar/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA3_TL[0];
    div_CA3_TL_CA3_TL.emplace(i - IDrange_CA3_TL[0], div_data );
}

// Register PRE maps (targets: CA3_TL)
div_CA3_PC.emplace("CA3_TL", div_CA3_PC_CA3_TL );
div_CA3_BisC.emplace("CA3_TL", div_CA3_BisC_CA3_TL );
div_CA3_OLM.emplace("CA3_TL", div_CA3_OLM_CA3_TL );
div_CA3_TL.emplace("CA3_TL", div_CA3_TL_CA3_TL );


// ==========================================================================
// Finally add divergence maps into big map
// ==========================================================================

map_bigcon.emplace("EC_LEC",   div_EC_LEC );
map_bigcon.emplace("EC_MEC",   div_EC_MEC );
map_bigcon.emplace("DG_GC",    div_DG_GC );
map_bigcon.emplace("CA3_PC",   div_CA3_PC );
map_bigcon.emplace("CA3_BC",   div_CA3_BC );
map_bigcon.emplace("CA3_AAC",  div_CA3_AAC );
map_bigcon.emplace("CA3_BCCCK",div_CA3_BCCCK );
map_bigcon.emplace("CA3_BisC", div_CA3_BisC );
map_bigcon.emplace("CA3_MFA",  div_CA3_MFA );
map_bigcon.emplace("CA3_OLM",  div_CA3_OLM );
map_bigcon.emplace("CA3_TL",   div_CA3_TL );

///////////////////////////////////////////////////////////////////////////////
// Insert Weights Value
///////////////////////////////////////////////////////////////////////////////

// --------------------------- EC_LEC ---------------------------
// Phase 3.5 getScale
auto getScale = [&](const std::string& name) -> float {
    auto it = ::hippomodel::initial_scaling_factors.find(name);
    return (it != ::hippomodel::initial_scaling_factors.end()) ? it->second : 1.0f;
};

std::map<std::string, float> weights_EC_LEC;
weights_EC_LEC.insert(std::pair<std::string, float>("CA3_PC", baselineWts["LEC_CA3PC"] * getScale("LEC_CA3PC"))); // was 0.625(b) - 0.2 for type5 and c
weights_EC_LEC.insert(std::pair<std::string, float>("CA3_AAC", baselineWts["LEC_CA3AAC"] * getScale("LEC_CA3AAC"))); // was 1.4 - 0.1
weights_EC_LEC.insert(std::pair<std::string, float>("CA3_BC", baselineWts["LEC_CA3BC"] * getScale("LEC_CA3BC"))); // was 1.322 / 8
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("EC_LEC", weights_EC_LEC));

// --------------------------- EC_MEC ---------------------------
std::map<std::string, float> weights_EC_MEC;
weights_EC_MEC.insert(std::pair<std::string, float>("CA3_PC", baselineWts["MEC_CA3PC"] * getScale("MEC_CA3PC"))); // was 0.625(b) - 0.2 for type5 and c
weights_EC_MEC.insert(std::pair<std::string, float>("CA3_AAC", baselineWts["MEC_CA3AAC"] * getScale("MEC_CA3AAC"))); // was 1.4 - 0.1
weights_EC_MEC.insert(std::pair<std::string, float>("CA3_BC", baselineWts["MEC_CA3BC"] * getScale("MEC_CA3BC"))); // was 1.322 / 8
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("EC_MEC", weights_EC_MEC));

// --------------------------- DG_GC ----------------------------
std::map<std::string, float> weights_DG_GC;
weights_DG_GC.insert(std::pair<std::string, float>("CA3_PC", baselineWts["DGGC_CA3PC"] * getScale("DGGC_CA3PC")));  // was 1.44(b) - 0.996 - 0.6 for type5 and c
weights_DG_GC.insert(std::pair<std::string, float>("CA3_AAC", baselineWts["DGGC_CA3AAC"] * getScale("DGGC_CA3AAC")));  // was 1.596 / 8
weights_DG_GC.insert(std::pair<std::string, float>("CA3_BC", baselineWts["DGGC_CA3BC"] * getScale("DGGC_CA3BC")));  // was 1.596 / 8
weights_DG_GC.insert(std::pair<std::string, float>("CA3_BCCCK", baselineWts["DGGC_CA3BCCCK"] * getScale("DGGC_CA3BCCCK")));  // was 1.627
weights_DG_GC.insert(std::pair<std::string, float>("CA3_BisC", baselineWts["DGGC_CA3BisC"] * getScale("DGGC_CA3BisC")));  // was 1.355 / 8
weights_DG_GC.insert(std::pair<std::string, float>("CA3_MFA", baselineWts["DGGC_CA3MFA"] * getScale("DGGC_CA3MFA"))); // was 0.5 (note: comment said 1.954 - 0.165)
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("DG_GC", weights_DG_GC));

// --------------------------- CA3_PC ---------------------------
std::map<std::string, float> weights_CA3_PC;
weights_CA3_PC.insert(std::pair<std::string, float>("CA3_PC", baselineWts["CA3PC_CA3PC"] * getScale("CA3PC_CA3PC"))); // was 0.0007 (0.497 baseline; start from 0.1%-0.6%)
weights_CA3_PC.insert(std::pair<std::string, float>("CA3_AAC", baselineWts["CA3PC_CA3AAC"] * getScale("CA3PC_CA3AAC"))); // was 1.813 - 0.11
weights_CA3_PC.insert(std::pair<std::string, float>("CA3_BC", baselineWts["CA3PC_CA3BC"] * getScale("CA3PC_CA3BC"))); // was 1.231 / 8
weights_CA3_PC.insert(std::pair<std::string, float>("CA3_BCCCK", baselineWts["CA3PC_CA3BCCCK"] * getScale("CA3PC_CA3BCCCK"))); // was 2.291
weights_CA3_PC.insert(std::pair<std::string, float>("CA3_BisC", baselineWts["CA3PC_CA3BisC"] * getScale("CA3PC_CA3BisC"))); // was 1.478 / 8
weights_CA3_PC.insert(std::pair<std::string, float>("CA3_MFA", baselineWts["CA3PC_CA3MFA"] * getScale("CA3PC_CA3MFA"))); // was 0.3
weights_CA3_PC.insert(std::pair<std::string, float>("CA3_OLM", baselineWts["CA3PC_CA3OLM"] * getScale("CA3PC_CA3OLM"))); // was 0.25
weights_CA3_PC.insert(std::pair<std::string, float>("CA3_TL", baselineWts["CA3PC_CA3TL"] * getScale("CA3PC_CA3TL"))); // was 0.25
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("CA3_PC", weights_CA3_PC));

// --------------------------- CA3_AAC --------------------------
std::map<std::string, float> weights_CA3_AAC;
weights_CA3_AAC.insert(std::pair<std::string, float>("CA3_PC", baselineWts["CA3AAC_CA3PC"] * getScale("CA3AAC_CA3PC"))); // was 2.027
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("CA3_AAC", weights_CA3_AAC));

// --------------------------- CA3_BC ---------------------------
std::map<std::string, float> weights_CA3_BC;
weights_CA3_BC.insert(std::pair<std::string, float>("CA3_PC", baselineWts["CA3BC_CA3PC"] * getScale("CA3BC_CA3PC"))); // was 2.027
weights_CA3_BC.insert(std::pair<std::string, float>("CA3_BC", baselineWts["CA3BC_CA3BC"] * getScale("CA3BC_CA3BC"))); // was 5.98
weights_CA3_BC.insert(std::pair<std::string, float>("CA3_BCCCK", baselineWts["CA3BC_CA3BCCCK"] * getScale("CA3BC_CA3BCCCK"))); // was 4.259
weights_CA3_BC.insert(std::pair<std::string, float>("CA3_BisC", baselineWts["CA3BC_CA3BisC"] * getScale("CA3BC_CA3BisC"))); // was 8.003
weights_CA3_BC.insert(std::pair<std::string, float>("CA3_MFA", baselineWts["CA3BC_CA3MFA"] * getScale("CA3BC_CA3MFA"))); // was 1.568 (comment said 5.68)
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("CA3_BC", weights_CA3_BC));

// --------------------------- CA3_BCCCK ------------------------
std::map<std::string, float> weights_CA3_BCCCK;
weights_CA3_BCCCK.insert(std::pair<std::string, float>("CA3_PC", baselineWts["CA3BCCCK_CA3PC"] * getScale("CA3BCCCK_CA3PC"))); // was 2.027
weights_CA3_BCCCK.insert(std::pair<std::string, float>("CA3_AAC", baselineWts["CA3BCCCK_CA3AAC"] * getScale("CA3BCCCK_CA3AAC"))); // was 10.492
weights_CA3_BCCCK.insert(std::pair<std::string, float>("CA3_BC", baselineWts["CA3BCCCK_CA3BC"] * getScale("CA3BCCCK_CA3BC"))); // was 5.98
weights_CA3_BCCCK.insert(std::pair<std::string, float>("CA3_BCCCK", baselineWts["CA3BCCCK_CA3BCCCK"] * getScale("CA3BCCCK_CA3BCCCK"))); // was 4.259
weights_CA3_BCCCK.insert(std::pair<std::string, float>("CA3_BisC", baselineWts["CA3BCCCK_CA3BisC"] * getScale("CA3BCCCK_CA3BisC"))); // was 8.003
weights_CA3_BCCCK.insert(std::pair<std::string, float>("CA3_MFA", baselineWts["CA3BCCCK_CA3MFA"] * getScale("CA3BCCCK_CA3MFA"))); // was 1.8 (comment said 5.68)
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("CA3_BCCCK", weights_CA3_BCCCK));

// --------------------------- CA3_BisC -------------------------
std::map<std::string, float> weights_CA3_BisC;
weights_CA3_BisC.insert(std::pair<std::string, float>("CA3_PC", baselineWts["CA3BisC_CA3PC"] * getScale("CA3BisC_CA3PC"))); // was 2.027
weights_CA3_BisC.insert(std::pair<std::string, float>("CA3_AAC", baselineWts["CA3BisC_CA3AAC"] * getScale("CA3BisC_CA3AAC"))); // was 10.492
weights_CA3_BisC.insert(std::pair<std::string, float>("CA3_BC", baselineWts["CA3BisC_CA3BC"] * getScale("CA3BisC_CA3BC"))); // was 5.98
weights_CA3_BisC.insert(std::pair<std::string, float>("CA3_BCCCK", baselineWts["CA3BisC_CA3BCCCK"] * getScale("CA3BisC_CA3BCCCK"))); // was 4.259
weights_CA3_BisC.insert(std::pair<std::string, float>("CA3_BisC", baselineWts["CA3BisC_CA3BisC"] * getScale("CA3BisC_CA3BisC"))); // was 8.003
weights_CA3_BisC.insert(std::pair<std::string, float>("CA3_MFA", baselineWts["CA3BisC_CA3MFA"] * getScale("CA3BisC_CA3MFA"))); // was 1.8 (comment said 5.68)
weights_CA3_BisC.insert(std::pair<std::string, float>("CA3_OLM", baselineWts["CA3BisC_CA3OLM"] * getScale("CA3BisC_CA3OLM"))); // was 0.5
weights_CA3_BisC.insert(std::pair<std::string, float>("CA3_TL", baselineWts["CA3BisC_CA3TL"] * getScale("CA3BisC_CA3TL"))); // was 3.0
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("CA3_BisC", weights_CA3_BisC));

// --------------------------- CA3_MFA --------------------------
std::map<std::string, float> weights_CA3_MFA; // 0.116*3 - 0 Hz
weights_CA3_MFA.insert(std::pair<std::string, float>("CA3_PC", baselineWts["CA3MFA_CA3PC"] * getScale("CA3MFA_CA3PC"))); // was 0.1 (comment said 2.027)
weights_CA3_MFA.insert(std::pair<std::string, float>("CA3_BC", baselineWts["CA3MFA_CA3BC"] * getScale("CA3MFA_CA3BC"))); // was 2.5 (comment said 5.98)
weights_CA3_MFA.insert(std::pair<std::string, float>("CA3_BCCCK", baselineWts["CA3MFA_CA3BCCCK"] * getScale("CA3MFA_CA3BCCCK"))); // was 1.4 (comment said 4.259)
weights_CA3_MFA.insert(std::pair<std::string, float>("CA3_BisC", baselineWts["CA3MFA_CA3BisC"] * getScale("CA3MFA_CA3BisC"))); // was 1.8 (comment said 8.003)
weights_CA3_MFA.insert(std::pair<std::string, float>("CA3_MFA", baselineWts["CA3MFA_CA3MFA"] * getScale("CA3MFA_CA3MFA"))); // was 1.8 (comment said 5.68)
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("CA3_MFA", weights_CA3_MFA));

// --------------------------- CA3_OLM --------------------------
std::map<std::string, float> weights_CA3_OLM; // 0.104*5 - 46 Hz
weights_CA3_OLM.insert(std::pair<std::string, float>("CA3_PC", baselineWts["CA3OLM_CA3PC"] * getScale("CA3OLM_CA3PC"))); // was 0.1
weights_CA3_OLM.insert(std::pair<std::string, float>("CA3_AAC", baselineWts["CA3OLM_CA3AAC"] * getScale("CA3OLM_CA3AAC"))); // was 2.0 (comment said 10.492)
weights_CA3_OLM.insert(std::pair<std::string, float>("CA3_BC", baselineWts["CA3OLM_CA3BC"] * getScale("CA3OLM_CA3BC"))); // was 2.5 (comment said 5.98)
weights_CA3_OLM.insert(std::pair<std::string, float>("CA3_BCCCK", baselineWts["CA3OLM_CA3BCCCK"] * getScale("CA3OLM_CA3BCCCK"))); // was 1.4 (comment said 4.259)
weights_CA3_OLM.insert(std::pair<std::string, float>("CA3_BisC", baselineWts["CA3OLM_CA3BisC"] * getScale("CA3OLM_CA3BisC"))); // was 1.8 (comment said 8.003)
weights_CA3_OLM.insert(std::pair<std::string, float>("CA3_MFA", baselineWts["CA3OLM_CA3MFA"] * getScale("CA3OLM_CA3MFA"))); // was 1.8 (comment said 5.68)
weights_CA3_OLM.insert(std::pair<std::string, float>("CA3_OLM", baselineWts["CA3OLM_CA3OLM"] * getScale("CA3OLM_CA3OLM"))); // was 0.7 (comment said 2.932)
weights_CA3_OLM.insert(std::pair<std::string, float>("CA3_TL", baselineWts["CA3OLM_CA3TL"] * getScale("CA3OLM_CA3TL"))); // was 3.0 (comment said 9.011)
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("CA3_OLM", weights_CA3_OLM));

// --------------------------- CA3_TL ---------------------------
std::map<std::string, float> weights_CA3_TL; // 0.113/90 - 95 Hz
weights_CA3_TL.insert(std::pair<std::string, float>("CA3_PC", baselineWts["CA3TL_CA3PC"] * getScale("CA3TL_CA3PC"))); // was 0.1
weights_CA3_TL.insert(std::pair<std::string, float>("CA3_AAC", baselineWts["CA3TL_CA3AAC"] * getScale("CA3TL_CA3AAC"))); // was 2.0 (comment said 10.492)
weights_CA3_TL.insert(std::pair<std::string, float>("CA3_BC", baselineWts["CA3TL_CA3BC"] * getScale("CA3TL_CA3BC"))); // was 2.5 (comment said 5.98)
weights_CA3_TL.insert(std::pair<std::string, float>("CA3_BCCCK", baselineWts["CA3TL_CA3BCCCK"] * getScale("CA3TL_CA3BCCCK"))); // was 0.4 (comment said 4.259)
weights_CA3_TL.insert(std::pair<std::string, float>("CA3_BisC", baselineWts["CA3TL_CA3BisC"] * getScale("CA3TL_CA3BisC"))); // was 0.8 (comment said 8.003)
weights_CA3_TL.insert(std::pair<std::string, float>("CA3_MFA", baselineWts["CA3TL_CA3MFA"] * getScale("CA3TL_CA3MFA"))); // was 1.8 (comment said 5.68)
weights_CA3_TL.insert(std::pair<std::string, float>("CA3_OLM", baselineWts["CA3TL_CA3OLM"] * getScale("CA3TL_CA3OLM"))); // was 0.7 (comment said 2.932)
weights_CA3_TL.insert(std::pair<std::string, float>("CA3_TL", baselineWts["CA3TL_CA3TL"] * getScale("CA3TL_CA3TL"))); // was 3.0 (comment said 9.011)
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("CA3_TL", weights_CA3_TL));

	
// 61 variables
	
//Sim: PC 0.76, BC 3.04, AAC 1.07, BCCCK 3.66, Bist 23.6, OLM 15.6(CA1 OLM), Tri 8.5(CA3 movemrnt). 19.0(CA1 Tri)
//Tar: PC 0.69, BC 20.0, AAC 19.7, BCCCK 2.17, Bist 23.6, OLM 15.6(CA1 OLM), Tri 8.5(CA3 movemrnt). 19.0(CA1 Tri)[1]
//[1]Katona L, Hartwich K, Tomioka R, Somogyi J, Roberts JDB, Wagner K, Joshi A, Klausberger T, Rockland KS, Somogyi P. Synaptic organisation and behaviour-dependent activity of mGluR8a-innervated GABAergic trilaminar cells projecting from the hippocampus to the subiculum. Brain Struct Funct. 2020 Mar;225(2):705-734.

MyConnection* myConn = new MyConnection;
// Connections for CA3_PC
connectionIDs["LEC_CA3PC"] = sim.connect(EC_LEC, CA3_PC, myConn, 1.0, 0.268, SYN_FIXED);//0.268
connectionIDs["MEC_CA3PC"] = sim.connect(EC_MEC, CA3_PC, myConn, 1.0, 0.268, SYN_FIXED);//0.268
connectionIDs["DGGC_CA3PC"] = sim.connect(DG_GC, CA3_PC, myConn, 1.0, 1.633, SYN_FIXED);//EPSC ratio = 0.88
connectionIDs["CA3PC_CA3PC"] = sim.connect(CA3_PC, CA3_PC, myConn, 1.0, 0.97, SYN_FIXED);
connectionIDs["CA3AAC_CA3PC"] = sim.connect(CA3_AAC, CA3_PC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3BC_CA3PC"] = sim.connect(CA3_BC, CA3_PC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3BCCCK_CA3PC"] = sim.connect(CA3_BCCCK, CA3_PC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA3BisC_CA3PC"] = sim.connect(CA3_BisC, CA3_PC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3MFA_CA3PC"] = sim.connect(CA3_MFA, CA3_PC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA3OLM_CA3PC"] = sim.connect(CA3_OLM, CA3_PC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3TL_CA3PC"] = sim.connect(CA3_TL, CA3_PC, myConn, 1.0, 0.0, SYN_FIXED);

// Connections for CA3_AAC
connectionIDs["LEC_CA3AAC"] = sim.connect(EC_LEC, CA3_AAC, myConn, 1.0, 0.769, SYN_FIXED);
connectionIDs["MEC_CA3AAC"] = sim.connect(EC_MEC, CA3_AAC, myConn, 1.0, 0.769, SYN_FIXED);
connectionIDs["DGGC_CA3AAC"] = sim.connect(DG_GC, CA3_AAC, myConn, 1.0, 0.769, SYN_FIXED);
connectionIDs["CA3PC_CA3AAC"] = sim.connect(CA3_PC, CA3_AAC, myConn, 1.0, 0.769, SYN_FIXED);
connectionIDs["CA3BCCCK_CA3AAC"] = sim.connect(CA3_BCCCK, CA3_AAC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA3BisC_CA3AAC"] = sim.connect(CA3_BisC, CA3_AAC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3OLM_CA3AAC"] = sim.connect(CA3_OLM, CA3_AAC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3TL_CA3AAC"] = sim.connect(CA3_TL, CA3_AAC, myConn, 1.0, 0.0, SYN_FIXED);

// Connections for CA3_BC
connectionIDs["LEC_CA3BC"] = sim.connect(EC_LEC, CA3_BC, myConn, 1.0, 0.769, SYN_FIXED);
connectionIDs["MEC_CA3BC"] = sim.connect(EC_MEC, CA3_BC, myConn, 1.0, 0.769, SYN_FIXED);
connectionIDs["DGGC_CA3BC"] = sim.connect(DG_GC, CA3_BC, myConn, 1.0, 0.769, SYN_FIXED);
connectionIDs["CA3PC_CA3BC"] = sim.connect(CA3_PC, CA3_BC, myConn, 1.0, 0.769, SYN_FIXED);
connectionIDs["CA3BC_CA3BC"] = sim.connect(CA3_BC, CA3_BC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3BCCCK_CA3BC"] = sim.connect(CA3_BCCCK, CA3_BC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA3BisC_CA3BC"] = sim.connect(CA3_BisC, CA3_BC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3MFA_CA3BC"] = sim.connect(CA3_MFA, CA3_BC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA3OLM_CA3BC"] = sim.connect(CA3_OLM, CA3_BC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3TL_CA3BC"] = sim.connect(CA3_TL, CA3_BC, myConn, 1.0, 0.0, SYN_FIXED);


// Connections for CA3_BCCCK
connectionIDs["DGGC_CA3BCCCK"] = sim.connect(DG_GC, CA3_BCCCK, myConn, 1.0, 1.045, SYN_FIXED);
connectionIDs["CA3PC_CA3BCCCK"] = sim.connect(CA3_PC, CA3_BCCCK, myConn, 1.0, 1.045, SYN_FIXED);
connectionIDs["CA3BC_CA3BCCCK"] = sim.connect(CA3_BC, CA3_BCCCK, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3BCCCK_CA3BCCCK"] = sim.connect(CA3_BCCCK, CA3_BCCCK, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA3BisC_CA3BCCCK"] = sim.connect(CA3_BisC, CA3_BCCCK, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3MFA_CA3BCCCK"] = sim.connect(CA3_MFA, CA3_BCCCK, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA3OLM_CA3BCCCK"] = sim.connect(CA3_OLM, CA3_BCCCK, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3TL_CA3BCCCK"] = sim.connect(CA3_TL, CA3_BCCCK, myConn, 1.0, 0.0, SYN_FIXED);

// Connections for CA3_BisC
connectionIDs["DGGC_CA3BisC"] = sim.connect(DG_GC, CA3_BisC, myConn, 1.0, 0.81, SYN_FIXED);
connectionIDs["CA3PC_CA3BisC"] = sim.connect(CA3_PC, CA3_BisC, myConn, 1.0, 0.81, SYN_FIXED);
connectionIDs["CA3BC_CA3BisC"] = sim.connect(CA3_BC, CA3_BisC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3BCCCK_CA3BisC"] = sim.connect(CA3_BCCCK, CA3_BisC, myConn, 1.0, 0.07, SYN_FIXED); // Add CCK-BisC
connectionIDs["CA3BisC_CA3BisC"] = sim.connect(CA3_BisC, CA3_BisC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3MFA_CA3BisC"] = sim.connect(CA3_MFA, CA3_BisC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA3OLM_CA3BisC"] = sim.connect(CA3_OLM, CA3_BisC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3TL_CA3BisC"] = sim.connect(CA3_TL, CA3_BisC, myConn, 1.0, 0.0, SYN_FIXED);

// Connections for CA3_MFA
connectionIDs["DGGC_CA3MFA"] = sim.connect(DG_GC, CA3_MFA, myConn, 1.0, 1.045, SYN_FIXED);
connectionIDs["CA3PC_CA3MFA"] = sim.connect(CA3_PC, CA3_MFA, myConn, 1.0, 1.045, SYN_FIXED);
connectionIDs["CA3BC_CA3MFA"] = sim.connect(CA3_BC, CA3_MFA, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3BCCCK_CA3MFA"] = sim.connect(CA3_BCCCK, CA3_MFA, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA3BisC_CA3MFA"] = sim.connect(CA3_BisC, CA3_MFA, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3MFA_CA3MFA"] = sim.connect(CA3_MFA, CA3_MFA, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA3OLM_CA3MFA"] = sim.connect(CA3_OLM, CA3_MFA, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3TL_CA3MFA"] = sim.connect(CA3_TL, CA3_MFA, myConn, 1.0, 0.0, SYN_FIXED);

// Connections for CA3_OLM
connectionIDs["CA3PC_CA3OLM"] = sim.connect(CA3_PC, CA3_OLM, myConn, 1.0, 0.9, SYN_FIXED);
connectionIDs["CA3BisC_CA3OLM"] = sim.connect(CA3_BisC, CA3_OLM, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3OLM_CA3OLM"] = sim.connect(CA3_OLM, CA3_OLM, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3TL_CA3OLM"] = sim.connect(CA3_TL, CA3_OLM, myConn, 1.0, 0.0, SYN_FIXED);

// Connections for CA3_TL
connectionIDs["CA3PC_CA3TL"] = sim.connect(CA3_PC, CA3_TL, myConn, 1.0, 0.9, SYN_FIXED);
connectionIDs["CA3BisC_CA3TL"] = sim.connect(CA3_BisC, CA3_TL, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3OLM_CA3TL"] = sim.connect(CA3_OLM, CA3_TL, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA3TL_CA3TL"] = sim.connect(CA3_TL, CA3_TL, myConn, 1.0, 0.0, SYN_FIXED);
