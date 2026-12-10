//-----------------------------------------------------------------------
// MAIN CONNECTIVITY-LOADING SNIPPET (DIVERGENCE STYLE: PRE -> POST) — CA1
//-----------------------------------------------------------------------

std::map<std::string, std::map<int, std::vector<int>>> div_EC_LEC3;
std::map<std::string, std::map<int, std::vector<int>>> div_EC_MEC3;
std::map<std::string, std::map<int, std::vector<int>>> div_CA3_PC;
std::map<std::string, std::map<int, std::vector<int>>> div_CA1_PC;
std::map<std::string, std::map<int, std::vector<int>>> div_CA1_BC;
std::map<std::string, std::map<int, std::vector<int>>> div_CA1_AAC;
std::map<std::string, std::map<int, std::vector<int>>> div_CA1_BCCCK;
std::map<std::string, std::map<int, std::vector<int>>> div_CA1_BisC;
std::map<std::string, std::map<int, std::vector<int>>> div_CA1_NG;
std::map<std::string, std::map<int, std::vector<int>>> div_CA1_OLM;
std::map<std::string, std::map<int, std::vector<int>>> div_CA1_TL;


// ==========================================================================
// CA1_PC: PRE ∈ { EC_LEC3, EC_MEC3, CA3_PC, CA1_PC, CA1_BC, CA1_AAC,
//                 CA1_BCCCK, CA1_BisC, CA1_OLM, CA1_TL, CA1_NG }
// ==========================================================================

// EC-LEC3 -> CA1_PC
std::cout << "Loading EC_LEC3 to CA1_PC" << std::endl;
std::map<int, std::vector<int>> div_EC_LEC3_CA1_PC;
for (int i = IDrange_EC_LEC3[0]; i <= IDrange_EC_LEC3[1]; i++) {
    std::string dataset_div_post = "Div/EC-LEC3/CA1-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_PC[0];
    div_EC_LEC3_CA1_PC.emplace(i - IDrange_EC_LEC3[0], div_data );
}

// EC-MEC3 -> CA1_PC
std::cout << "Loading EC_MEC3 to CA1_PC" << std::endl;
std::map<int, std::vector<int>> div_EC_MEC3_CA1_PC;
for (int i = IDrange_EC_MEC3[0]; i <= IDrange_EC_MEC3[1]; i++) {
    std::string dataset_div_post = "Div/EC-MEC3/CA1-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_PC[0];
    div_EC_MEC3_CA1_PC.emplace(i - IDrange_EC_MEC3[0], div_data );
}

// CA3-PC -> CA1_PC
std::cout << "Loading CA3_PC to CA1_PC" << std::endl;
std::map<int, std::vector<int>> div_CA3_PC_CA1_PC;
for (int i = IDrange_CA3_PC[0]; i <= IDrange_CA3_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-PC/CA1-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_PC[0];
    div_CA3_PC_CA1_PC.emplace(i - IDrange_CA3_PC[0], div_data );
}

// CA1-PC -> CA1_PC
std::cout << "Loading CA1_PC to CA1_PC" << std::endl;
std::map<int, std::vector<int>> div_CA1_PC_CA1_PC;
for (int i = IDrange_CA1_PC[0]; i <= IDrange_CA1_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-PC/CA1-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_PC[0];
    div_CA1_PC_CA1_PC.emplace(i - IDrange_CA1_PC[0], div_data );
}

// CA1-BC -> CA1_PC
std::cout << "Loading CA1_BC to CA1_PC" << std::endl;
std::map<int, std::vector<int>> div_CA1_BC_CA1_PC;
for (int i = IDrange_CA1_BC[0]; i <= IDrange_CA1_BC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-BC/CA1-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_PC[0];
    div_CA1_BC_CA1_PC.emplace(i - IDrange_CA1_BC[0], div_data );
}

// CA1-AAC -> CA1_PC
std::cout << "Loading CA1_AAC to CA1_PC" << std::endl;
std::map<int, std::vector<int>> div_CA1_AAC_CA1_PC;
for (int i = IDrange_CA1_AAC[0]; i <= IDrange_CA1_AAC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-AAC/CA1-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_PC[0];
    div_CA1_AAC_CA1_PC.emplace(i - IDrange_CA1_AAC[0], div_data );
}

// CA1-BCCCK -> CA1_PC
std::cout << "Loading CA1_BCCCK to CA1_PC" << std::endl;
std::map<int, std::vector<int>> div_CA1_BCCCK_CA1_PC;
for (int i = IDrange_CA1_BCCCK[0]; i <= IDrange_CA1_BCCCK[1]; i++) {
    std::string dataset_div_post = "Div/CA1-BCCCK/CA1-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_PC[0];
    div_CA1_BCCCK_CA1_PC.emplace(i - IDrange_CA1_BCCCK[0], div_data );
}

// CA1-Bistratified -> CA1_PC
std::cout << "Loading CA1_BisC to CA1_PC" << std::endl;
std::map<int, std::vector<int>> div_CA1_BisC_CA1_PC;
for (int i = IDrange_CA1_BisC[0]; i <= IDrange_CA1_BisC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Bistratified/CA1-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_PC[0];
    div_CA1_BisC_CA1_PC.emplace(i - IDrange_CA1_BisC[0], div_data );
}

// CA1-OLM -> CA1_PC
std::cout << "Loading CA1_OLM to CA1_PC" << std::endl;
std::map<int, std::vector<int>> div_CA1_OLM_CA1_PC;
for (int i = IDrange_CA1_OLM[0]; i <= IDrange_CA1_OLM[1]; i++) {
    std::string dataset_div_post = "Div/CA1-OLM/CA1-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_PC[0];
    div_CA1_OLM_CA1_PC.emplace(i - IDrange_CA1_OLM[0], div_data );
}

// CA1-Trilaminar -> CA1_PC
std::cout << "Loading CA1_TL to CA1_PC" << std::endl;
std::map<int, std::vector<int>> div_CA1_TL_CA1_PC;
for (int i = IDrange_CA1_TL[0]; i <= IDrange_CA1_TL[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Trilaminar/CA1-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_PC[0];
    div_CA1_TL_CA1_PC.emplace(i - IDrange_CA1_TL[0], div_data );
}

// CA1-Neurogliaform -> CA1_PC
std::cout << "Loading CA1_NG to CA1_PC" << std::endl;
std::map<int, std::vector<int>> div_CA1_NG_CA1_PC;
for (int i = IDrange_CA1_NG[0]; i <= IDrange_CA1_NG[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Neurogliaform/CA1-PC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_PC[0];
    div_CA1_NG_CA1_PC.emplace(i - IDrange_CA1_NG[0], div_data );
}

// Register PRE maps (targets: CA1_PC)
div_EC_LEC3.emplace("CA1_PC", div_EC_LEC3_CA1_PC );
div_EC_MEC3.emplace("CA1_PC", div_EC_MEC3_CA1_PC );
div_CA3_PC.emplace("CA1_PC", div_CA3_PC_CA1_PC );
div_CA1_PC.emplace("CA1_PC", div_CA1_PC_CA1_PC );
div_CA1_BC.emplace("CA1_PC", div_CA1_BC_CA1_PC );
div_CA1_AAC.emplace("CA1_PC", div_CA1_AAC_CA1_PC );
div_CA1_BCCCK.emplace("CA1_PC", div_CA1_BCCCK_CA1_PC );
div_CA1_BisC.emplace("CA1_PC", div_CA1_BisC_CA1_PC );
div_CA1_OLM.emplace("CA1_PC", div_CA1_OLM_CA1_PC );
div_CA1_TL.emplace("CA1_PC", div_CA1_TL_CA1_PC );
div_CA1_NG.emplace("CA1_PC", div_CA1_NG_CA1_PC );


// ==========================================================================
// CA1_AAC: PRE ∈ { EC_LEC3, EC_MEC3, CA3_PC, CA1_PC, CA1_BC, CA1_BCCCK,
//                  CA1_BisC, CA1_NG, CA1_OLM, CA1_TL }
// ==========================================================================

// EC-LEC3 -> CA1_AAC
std::cout << "Loading EC_LEC3 to CA1_AAC" << std::endl;
std::map<int, std::vector<int>> div_EC_LEC3_CA1_AAC;
for (int i = IDrange_EC_LEC3[0]; i <= IDrange_EC_LEC3[1]; i++) {
    std::string dataset_div_post = "Div/EC-LEC3/CA1-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_AAC[0];
    div_EC_LEC3_CA1_AAC.emplace(i - IDrange_EC_LEC3[0], div_data );
}

// EC-MEC3 -> CA1_AAC
std::cout << "Loading EC_MEC3 to CA1_AAC" << std::endl;
std::map<int, std::vector<int>> div_EC_MEC3_CA1_AAC;
for (int i = IDrange_EC_MEC3[0]; i <= IDrange_EC_MEC3[1]; i++) {
    std::string dataset_div_post = "Div/EC-MEC3/CA1-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_AAC[0];
    div_EC_MEC3_CA1_AAC.emplace(i - IDrange_EC_MEC3[0], div_data );
}

// CA3-PC -> CA1_AAC
std::cout << "Loading CA3_PC to CA1_AAC" << std::endl;
std::map<int, std::vector<int>> div_CA3_PC_CA1_AAC;
for (int i = IDrange_CA3_PC[0]; i <= IDrange_CA3_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-PC/CA1-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_AAC[0];
    div_CA3_PC_CA1_AAC.emplace(i - IDrange_CA3_PC[0], div_data );
}

// CA1-PC -> CA1_AAC
std::cout << "Loading CA1_PC to CA1_AAC" << std::endl;
std::map<int, std::vector<int>> div_CA1_PC_CA1_AAC;
for (int i = IDrange_CA1_PC[0]; i <= IDrange_CA1_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-PC/CA1-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_AAC[0];
    div_CA1_PC_CA1_AAC.emplace(i - IDrange_CA1_PC[0], div_data );
}

// CA1-BC -> CA1_AAC
std::cout << "Loading CA1_BC to CA1_AAC" << std::endl;
std::map<int, std::vector<int>> div_CA1_BC_CA1_AAC;
for (int i = IDrange_CA1_BC[0]; i <= IDrange_CA1_BC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-BC/CA1-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_AAC[0];
    div_CA1_BC_CA1_AAC.emplace(i - IDrange_CA1_BC[0], div_data );
}

// CA1-BCCCK -> CA1_AAC
std::cout << "Loading CA1_BCCCK to CA1_AAC" << std::endl;
std::map<int, std::vector<int>> div_CA1_BCCCK_CA1_AAC;
for (int i = IDrange_CA1_BCCCK[0]; i <= IDrange_CA1_BCCCK[1]; i++) {
    std::string dataset_div_post = "Div/CA1-BCCCK/CA1-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_AAC[0];
    div_CA1_BCCCK_CA1_AAC.emplace(i - IDrange_CA1_BCCCK[0], div_data );
}

// CA1-Bistratified -> CA1_AAC
std::cout << "Loading CA1_BisC to CA1_AAC" << std::endl;
std::map<int, std::vector<int>> div_CA1_BisC_CA1_AAC;
for (int i = IDrange_CA1_BisC[0]; i <= IDrange_CA1_BisC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Bistratified/CA1-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_AAC[0];
    div_CA1_BisC_CA1_AAC.emplace(i - IDrange_CA1_BisC[0], div_data );
}

// CA1-Neurogliaform -> CA1_AAC
std::cout << "Loading CA1_NG to CA1_AAC" << std::endl;
std::map<int, std::vector<int>> div_CA1_NG_CA1_AAC;
for (int i = IDrange_CA1_NG[0]; i <= IDrange_CA1_NG[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Neurogliaform/CA1-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_AAC[0];
    div_CA1_NG_CA1_AAC.emplace(i - IDrange_CA1_NG[0], div_data );
}

// CA1-OLM -> CA1_AAC
std::cout << "Loading CA1_OLM to CA1_AAC" << std::endl;
std::map<int, std::vector<int>> div_CA1_OLM_CA1_AAC;
for (int i = IDrange_CA1_OLM[0]; i <= IDrange_CA1_OLM[1]; i++) {
    std::string dataset_div_post = "Div/CA1-OLM/CA1-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_AAC[0];
    div_CA1_OLM_CA1_AAC.emplace(i - IDrange_CA1_OLM[0], div_data );
}

// CA1-Trilaminar -> CA1_AAC
std::cout << "Loading CA1_TL to CA1_AAC" << std::endl;
std::map<int, std::vector<int>> div_CA1_TL_CA1_AAC;
for (int i = IDrange_CA1_TL[0]; i <= IDrange_CA1_TL[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Trilaminar/CA1-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_AAC[0];
    div_CA1_TL_CA1_AAC.emplace(i - IDrange_CA1_TL[0], div_data );
}

// Register PRE maps (targets: CA1_AAC)
div_EC_LEC3.emplace("CA1_AAC", div_EC_LEC3_CA1_AAC );
div_EC_MEC3.emplace("CA1_AAC", div_EC_MEC3_CA1_AAC );
div_CA3_PC.emplace("CA1_AAC", div_CA3_PC_CA1_AAC );
div_CA1_PC.emplace("CA1_AAC", div_CA1_PC_CA1_AAC );
div_CA1_BC.emplace("CA1_AAC", div_CA1_BC_CA1_AAC );
div_CA1_BCCCK.emplace("CA1_AAC", div_CA1_BCCCK_CA1_AAC );
div_CA1_BisC.emplace("CA1_AAC", div_CA1_BisC_CA1_AAC );
div_CA1_NG.emplace("CA1_AAC", div_CA1_NG_CA1_AAC );
div_CA1_OLM.emplace("CA1_AAC", div_CA1_OLM_CA1_AAC );
div_CA1_TL.emplace("CA1_AAC", div_CA1_TL_CA1_AAC );


// ==========================================================================
// CA1_BC: PRE ∈ { EC_LEC3, EC_MEC3, CA3_PC, CA1_PC, CA1_BC, CA1_BCCCK,
//                 CA1_BisC, CA1_NG, CA1_OLM, CA1_TL }
// ==========================================================================

// EC-LEC3 -> CA1_BC
std::cout << "Loading EC_LEC3 to CA1_BC" << std::endl;
std::map<int, std::vector<int>> div_EC_LEC3_CA1_BC;
for (int i = IDrange_EC_LEC3[0]; i <= IDrange_EC_LEC3[1]; i++) {
    std::string dataset_div_post = "Div/EC-LEC3/CA1-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BC[0];
    div_EC_LEC3_CA1_BC.emplace(i - IDrange_EC_LEC3[0], div_data );
}

// EC-MEC3 -> CA1_BC
std::cout << "Loading EC_MEC3 to CA1_BC" << std::endl;
std::map<int, std::vector<int>> div_EC_MEC3_CA1_BC;
for (int i = IDrange_EC_MEC3[0]; i <= IDrange_EC_MEC3[1]; i++) {
    std::string dataset_div_post = "Div/EC-MEC3/CA1-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BC[0];
    div_EC_MEC3_CA1_BC.emplace(i - IDrange_EC_MEC3[0], div_data );
}

// CA3-PC -> CA1_BC
std::cout << "Loading CA3_PC to CA1_BC" << std::endl;
std::map<int, std::vector<int>> div_CA3_PC_CA1_BC;
for (int i = IDrange_CA3_PC[0]; i <= IDrange_CA3_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-PC/CA1-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BC[0];
    div_CA3_PC_CA1_BC.emplace(i - IDrange_CA3_PC[0], div_data );
}

// CA1-PC -> CA1_BC
std::cout << "Loading CA1_PC to CA1_BC" << std::endl;
std::map<int, std::vector<int>> div_CA1_PC_CA1_BC;
for (int i = IDrange_CA1_PC[0]; i <= IDrange_CA1_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-PC/CA1-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BC[0];
    div_CA1_PC_CA1_BC.emplace(i - IDrange_CA1_PC[0], div_data );
}

// CA1-BC -> CA1_BC
std::cout << "Loading CA1_BC to CA1_BC" << std::endl;
std::map<int, std::vector<int>> div_CA1_BC_CA1_BC;
for (int i = IDrange_CA1_BC[0]; i <= IDrange_CA1_BC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-BC/CA1-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BC[0];
    div_CA1_BC_CA1_BC.emplace(i - IDrange_CA1_BC[0], div_data );
}

// CA1-BCCCK -> CA1_BC
std::cout << "Loading CA1_BCCCK to CA1_BC" << std::endl;
std::map<int, std::vector<int>> div_CA1_BCCCK_CA1_BC;
for (int i = IDrange_CA1_BCCCK[0]; i <= IDrange_CA1_BCCCK[1]; i++) {
    std::string dataset_div_post = "Div/CA1-BCCCK/CA1-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BC[0];
    div_CA1_BCCCK_CA1_BC.emplace(i - IDrange_CA1_BCCCK[0], div_data );
}

// CA1-Bistratified -> CA1_BC
std::cout << "Loading CA1_BisC to CA1_BC" << std::endl;
std::map<int, std::vector<int>> div_CA1_BisC_CA1_BC;
for (int i = IDrange_CA1_BisC[0]; i <= IDrange_CA1_BisC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Bistratified/CA1-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BC[0];
    div_CA1_BisC_CA1_BC.emplace(i - IDrange_CA1_BisC[0], div_data );
}

// CA1-Neurogliaform -> CA1_BC
std::cout << "Loading CA1_NG to CA1_BC" << std::endl;
std::map<int, std::vector<int>> div_CA1_NG_CA1_BC;
for (int i = IDrange_CA1_NG[0]; i <= IDrange_CA1_NG[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Neurogliaform/CA1-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BC[0];
    div_CA1_NG_CA1_BC.emplace(i - IDrange_CA1_NG[0], div_data );
}

// CA1-OLM -> CA1_BC
std::cout << "Loading CA1_OLM to CA1_BC" << std::endl;
std::map<int, std::vector<int>> div_CA1_OLM_CA1_BC;
for (int i = IDrange_CA1_OLM[0]; i <= IDrange_CA1_OLM[1]; i++) {
    std::string dataset_div_post = "Div/CA1-OLM/CA1-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BC[0];
    div_CA1_OLM_CA1_BC.emplace(i - IDrange_CA1_OLM[0], div_data );
}

// CA1-Trilaminar -> CA1_BC
std::cout << "Loading CA1_TL to CA1_BC" << std::endl;
std::map<int, std::vector<int>> div_CA1_TL_CA1_BC;
for (int i = IDrange_CA1_TL[0]; i <= IDrange_CA1_TL[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Trilaminar/CA1-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BC[0];
    div_CA1_TL_CA1_BC.emplace(i - IDrange_CA1_TL[0], div_data );
}

// Register PRE maps (targets: CA1_BC)
div_EC_LEC3.emplace("CA1_BC", div_EC_LEC3_CA1_BC );
div_EC_MEC3.emplace("CA1_BC", div_EC_MEC3_CA1_BC );
div_CA3_PC.emplace("CA1_BC", div_CA3_PC_CA1_BC );
div_CA1_PC.emplace("CA1_BC", div_CA1_PC_CA1_BC );
div_CA1_BC.emplace("CA1_BC", div_CA1_BC_CA1_BC );
div_CA1_BCCCK.emplace("CA1_BC", div_CA1_BCCCK_CA1_BC );
div_CA1_BisC.emplace("CA1_BC", div_CA1_BisC_CA1_BC );
div_CA1_NG.emplace("CA1_BC", div_CA1_NG_CA1_BC );
div_CA1_OLM.emplace("CA1_BC", div_CA1_OLM_CA1_BC );
div_CA1_TL.emplace("CA1_BC", div_CA1_TL_CA1_BC );


// ==========================================================================
// CA1_BCCCK: PRE ∈ { EC_LEC3, EC_MEC3, CA3_PC, CA1_PC, CA1_BC, CA1_BCCCK,
//                    CA1_BisC, CA1_NG, CA1_OLM, CA1_TL }
// ==========================================================================

// EC-LEC3 -> CA1_BCCCK
std::cout << "Loading EC_LEC3 to CA1_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_EC_LEC3_CA1_BCCCK;
for (int i = IDrange_EC_LEC3[0]; i <= IDrange_EC_LEC3[1]; i++) {
    std::string dataset_div_post = "Div/EC-LEC3/CA1-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BCCCK[0];
    div_EC_LEC3_CA1_BCCCK.emplace(i - IDrange_EC_LEC3[0], div_data );
}

// EC-MEC3 -> CA1_BCCCK
std::cout << "Loading EC_MEC3 to CA1_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_EC_MEC3_CA1_BCCCK;
for (int i = IDrange_EC_MEC3[0]; i <= IDrange_EC_MEC3[1]; i++) {
    std::string dataset_div_post = "Div/EC-MEC3/CA1-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BCCCK[0];
    div_EC_MEC3_CA1_BCCCK.emplace(i - IDrange_EC_MEC3[0], div_data );
}

// CA3-PC -> CA1_BCCCK
std::cout << "Loading CA3_PC to CA1_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_CA3_PC_CA1_BCCCK;
for (int i = IDrange_CA3_PC[0]; i <= IDrange_CA3_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-PC/CA1-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BCCCK[0];
    div_CA3_PC_CA1_BCCCK.emplace(i - IDrange_CA3_PC[0], div_data );
}

// CA1-PC -> CA1_BCCCK
std::cout << "Loading CA1_PC to CA1_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_CA1_PC_CA1_BCCCK;
for (int i = IDrange_CA1_PC[0]; i <= IDrange_CA1_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-PC/CA1-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BCCCK[0];
    div_CA1_PC_CA1_BCCCK.emplace(i - IDrange_CA1_PC[0], div_data );
}

// CA1-BC -> CA1_BCCCK
std::cout << "Loading CA1_BC to CA1_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_CA1_BC_CA1_BCCCK;
for (int i = IDrange_CA1_BC[0]; i <= IDrange_CA1_BC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-BC/CA1-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BCCCK[0];
    div_CA1_BC_CA1_BCCCK.emplace(i - IDrange_CA1_BC[0], div_data );
}

// CA1-BCCCK -> CA1_BCCCK
std::cout << "Loading CA1_BCCCK to CA1_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_CA1_BCCCK_CA1_BCCCK;
for (int i = IDrange_CA1_BCCCK[0]; i <= IDrange_CA1_BCCCK[1]; i++) {
    std::string dataset_div_post = "Div/CA1-BCCCK/CA1-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BCCCK[0];
    div_CA1_BCCCK_CA1_BCCCK.emplace(i - IDrange_CA1_BCCCK[0], div_data );
}

// CA1-Bistratified -> CA1_BCCCK
std::cout << "Loading CA1_BisC to CA1_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_CA1_BisC_CA1_BCCCK;
for (int i = IDrange_CA1_BisC[0]; i <= IDrange_CA1_BisC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Bistratified/CA1-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BCCCK[0];
    div_CA1_BisC_CA1_BCCCK.emplace(i - IDrange_CA1_BisC[0], div_data );
}

// CA1-Neurogliaform -> CA1_BCCCK
std::cout << "Loading CA1_NG to CA1_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_CA1_NG_CA1_BCCCK;
for (int i = IDrange_CA1_NG[0]; i <= IDrange_CA1_NG[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Neurogliaform/CA1-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BCCCK[0];
    div_CA1_NG_CA1_BCCCK.emplace(i - IDrange_CA1_NG[0], div_data );
}

// CA1-OLM -> CA1_BCCCK
std::cout << "Loading CA1_OLM to CA1_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_CA1_OLM_CA1_BCCCK;
for (int i = IDrange_CA1_OLM[0]; i <= IDrange_CA1_OLM[1]; i++) {
    std::string dataset_div_post = "Div/CA1-OLM/CA1-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BCCCK[0];
    div_CA1_OLM_CA1_BCCCK.emplace(i - IDrange_CA1_OLM[0], div_data );
}

// CA1-Trilaminar -> CA1_BCCCK
std::cout << "Loading CA1_TL to CA1_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_CA1_TL_CA1_BCCCK;
for (int i = IDrange_CA1_TL[0]; i <= IDrange_CA1_TL[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Trilaminar/CA1-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BCCCK[0];
    div_CA1_TL_CA1_BCCCK.emplace(i - IDrange_CA1_TL[0], div_data );
}

// Register PRE maps (targets: CA1_BCCCK)
div_EC_LEC3.emplace("CA1_BCCCK", div_EC_LEC3_CA1_BCCCK );
div_EC_MEC3.emplace("CA1_BCCCK", div_EC_MEC3_CA1_BCCCK );
div_CA3_PC.emplace("CA1_BCCCK", div_CA3_PC_CA1_BCCCK );
div_CA1_PC.emplace("CA1_BCCCK", div_CA1_PC_CA1_BCCCK );
div_CA1_BC.emplace("CA1_BCCCK", div_CA1_BC_CA1_BCCCK );
div_CA1_BCCCK.emplace("CA1_BCCCK", div_CA1_BCCCK_CA1_BCCCK );
div_CA1_BisC.emplace("CA1_BCCCK", div_CA1_BisC_CA1_BCCCK );
div_CA1_NG.emplace("CA1_BCCCK", div_CA1_NG_CA1_BCCCK );
div_CA1_OLM.emplace("CA1_BCCCK", div_CA1_OLM_CA1_BCCCK );
div_CA1_TL.emplace("CA1_BCCCK", div_CA1_TL_CA1_BCCCK );


// ==========================================================================
// CA1_BisC: PRE ∈ { CA3_PC, CA1_PC, CA1_BC, CA1_BCCCK, CA1_BisC, CA1_TL }
// ==========================================================================

// CA3-PC -> CA1_BisC
std::cout << "Loading CA3_PC to CA1_BisC" << std::endl;
std::map<int, std::vector<int>> div_CA3_PC_CA1_BisC;
for (int i = IDrange_CA3_PC[0]; i <= IDrange_CA3_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-PC/CA1-Bistratified/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BisC[0];
    div_CA3_PC_CA1_BisC.emplace(i - IDrange_CA3_PC[0], div_data );
}

// CA1-PC -> CA1_BisC
std::cout << "Loading CA1_PC to CA1_BisC" << std::endl;
std::map<int, std::vector<int>> div_CA1_PC_CA1_BisC;
for (int i = IDrange_CA1_PC[0]; i <= IDrange_CA1_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-PC/CA1-Bistratified/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BisC[0];
    div_CA1_PC_CA1_BisC.emplace(i - IDrange_CA1_PC[0], div_data );
}

// CA1-BC -> CA1_BisC
std::cout << "Loading CA1_BC to CA1_BisC" << std::endl;
std::map<int, std::vector<int>> div_CA1_BC_CA1_BisC;
for (int i = IDrange_CA1_BC[0]; i <= IDrange_CA1_BC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-BC/CA1-Bistratified/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BisC[0];
    div_CA1_BC_CA1_BisC.emplace(i - IDrange_CA1_BC[0], div_data );
}

// CA1-BCCCK -> CA1_BisC
std::cout << "Loading CA1_BCCCK to CA1_BisC" << std::endl;
std::map<int, std::vector<int>> div_CA1_BCCCK_CA1_BisC;
for (int i = IDrange_CA1_BCCCK[0]; i <= IDrange_CA1_BCCCK[1]; i++) {
    std::string dataset_div_post = "Div/CA1-BCCCK/CA1-Bistratified/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BisC[0];
    div_CA1_BCCCK_CA1_BisC.emplace(i - IDrange_CA1_BCCCK[0], div_data );
}

// CA1-BisC -> CA1_BisC
std::cout << "Loading CA1_BisC to CA1_BisC" << std::endl;
std::map<int, std::vector<int>> div_CA1_BisC_CA1_BisC;
for (int i = IDrange_CA1_BisC[0]; i <= IDrange_CA1_BisC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Bistratified/CA1-Bistratified/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BisC[0];
    div_CA1_BisC_CA1_BisC.emplace(i - IDrange_CA1_BisC[0], div_data );
}

// CA1-Trilaminar -> CA1_BisC
std::cout << "Loading CA1_TL to CA1_BisC" << std::endl;
std::map<int, std::vector<int>> div_CA1_TL_CA1_BisC;
for (int i = IDrange_CA1_TL[0]; i <= IDrange_CA1_TL[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Trilaminar/CA1-Bistratified/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_BisC[0];
    div_CA1_TL_CA1_BisC.emplace(i - IDrange_CA1_TL[0], div_data );
}

// Register PRE maps (targets: CA1_BisC)
div_CA3_PC.emplace("CA1_BisC", div_CA3_PC_CA1_BisC );
div_CA1_PC.emplace("CA1_BisC", div_CA1_PC_CA1_BisC );
div_CA1_BC.emplace("CA1_BisC", div_CA1_BC_CA1_BisC );
div_CA1_BCCCK.emplace("CA1_BisC", div_CA1_BCCCK_CA1_BisC );
div_CA1_BisC.emplace("CA1_BisC", div_CA1_BisC_CA1_BisC );
div_CA1_TL.emplace("CA1_BisC", div_CA1_TL_CA1_BisC );


// ==========================================================================
// CA1_NG: PRE ∈ { EC_LEC3, EC_MEC3, CA1_NG, CA1_OLM }
// ==========================================================================

// EC-LEC3 -> CA1_NG
std::cout << "Loading EC_LEC3 to CA1_NG" << std::endl;
std::map<int, std::vector<int>> div_EC_LEC3_CA1_NG;
for (int i = IDrange_EC_LEC3[0]; i <= IDrange_EC_LEC3[1]; i++) {
    std::string dataset_div_post = "Div/EC-LEC3/CA1-Neurogliaform/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_NG[0];
    div_EC_LEC3_CA1_NG.emplace(i - IDrange_EC_LEC3[0], div_data );
}

// EC-MEC3 -> CA1_NG
std::cout << "Loading EC_MEC3 to CA1_NG" << std::endl;
std::map<int, std::vector<int>> div_EC_MEC3_CA1_NG;
for (int i = IDrange_EC_MEC3[0]; i <= IDrange_EC_MEC3[1]; i++) {
    std::string dataset_div_post = "Div/EC-MEC3/CA1-Neurogliaform/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_NG[0];
    div_EC_MEC3_CA1_NG.emplace(i - IDrange_EC_MEC3[0], div_data );
}

// CA1-NG -> CA1_NG
std::cout << "Loading CA1_NG to CA1_NG" << std::endl;
std::map<int, std::vector<int>> div_CA1_NG_CA1_NG;
for (int i = IDrange_CA1_NG[0]; i <= IDrange_CA1_NG[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Neurogliaform/CA1-Neurogliaform/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_NG[0];
    div_CA1_NG_CA1_NG.emplace(i - IDrange_CA1_NG[0], div_data );
}

// CA1-OLM -> CA1_NG
std::cout << "Loading CA1_OLM to CA1_NG" << std::endl;
std::map<int, std::vector<int>> div_CA1_OLM_CA1_NG;
for (int i = IDrange_CA1_OLM[0]; i <= IDrange_CA1_OLM[1]; i++) {
    std::string dataset_div_post = "Div/CA1-OLM/CA1-Neurogliaform/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_NG[0];
    div_CA1_OLM_CA1_NG.emplace(i - IDrange_CA1_OLM[0], div_data );
}

// Register PRE maps (targets: CA1_NG)
div_EC_LEC3.emplace("CA1_NG", div_EC_LEC3_CA1_NG );
div_EC_MEC3.emplace("CA1_NG", div_EC_MEC3_CA1_NG );
div_CA1_NG.emplace("CA1_NG", div_CA1_NG_CA1_NG );
div_CA1_OLM.emplace("CA1_NG", div_CA1_OLM_CA1_NG );


// ==========================================================================
// CA1_OLM: PRE ∈ { CA3_PC, CA1_PC, CA1_BisC, CA1_TL }
// ==========================================================================

// CA3-PC -> CA1_OLM
std::cout << "Loading CA3_PC to CA1_OLM" << std::endl;
std::map<int, std::vector<int>> div_CA3_PC_CA1_OLM;
for (int i = IDrange_CA3_PC[0]; i <= IDrange_CA3_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-PC/CA1-OLM/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_OLM[0];
    div_CA3_PC_CA1_OLM.emplace(i - IDrange_CA3_PC[0], div_data );
}

// CA1-PC -> CA1_OLM
std::cout << "Loading CA1_PC to CA1_OLM" << std::endl;
std::map<int, std::vector<int>> div_CA1_PC_CA1_OLM;
for (int i = IDrange_CA1_PC[0]; i <= IDrange_CA1_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-PC/CA1-OLM/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_OLM[0];
    div_CA1_PC_CA1_OLM.emplace(i - IDrange_CA1_PC[0], div_data );
}

// CA1-Bistratified -> CA1_OLM
std::cout << "Loading CA1_BisC to CA1_OLM" << std::endl;
std::map<int, std::vector<int>> div_CA1_BisC_CA1_OLM;
for (int i = IDrange_CA1_BisC[0]; i <= IDrange_CA1_BisC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Bistratified/CA1-OLM/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_OLM[0];
    div_CA1_BisC_CA1_OLM.emplace(i - IDrange_CA1_BisC[0], div_data );
}

// CA1-Trilaminar -> CA1_OLM
std::cout << "Loading CA1_TL to CA1_OLM" << std::endl;
std::map<int, std::vector<int>> div_CA1_TL_CA1_OLM;
for (int i = IDrange_CA1_TL[0]; i <= IDrange_CA1_TL[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Trilaminar/CA1-OLM/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_OLM[0];
    div_CA1_TL_CA1_OLM.emplace(i - IDrange_CA1_TL[0], div_data );
}

// Register PRE maps (targets: CA1_OLM)
div_CA3_PC.emplace("CA1_OLM", div_CA3_PC_CA1_OLM );
div_CA1_PC.emplace("CA1_OLM", div_CA1_PC_CA1_OLM );
div_CA1_BisC.emplace("CA1_OLM", div_CA1_BisC_CA1_OLM );
div_CA1_TL.emplace("CA1_OLM", div_CA1_TL_CA1_OLM );


// ==========================================================================
// CA1_TL: PRE ∈ { CA3_PC, CA1_PC, CA1_BisC, CA1_TL }
// ==========================================================================

// CA3-PC -> CA1_TL
std::cout << "Loading CA3_PC to CA1_TL" << std::endl;
std::map<int, std::vector<int>> div_CA3_PC_CA1_TL;
for (int i = IDrange_CA3_PC[0]; i <= IDrange_CA3_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA3-PC/CA1-Trilaminar/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_TL[0];
    div_CA3_PC_CA1_TL.emplace(i - IDrange_CA3_PC[0], div_data );
}

// CA1-PC -> CA1_TL
std::cout << "Loading CA1_PC to CA1_TL" << std::endl;
std::map<int, std::vector<int>> div_CA1_PC_CA1_TL;
for (int i = IDrange_CA1_PC[0]; i <= IDrange_CA1_PC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-PC/CA1-Trilaminar/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_TL[0];
    div_CA1_PC_CA1_TL.emplace(i - IDrange_CA1_PC[0], div_data );
}

// CA1-Bistratified -> CA1_TL
std::cout << "Loading CA1_BisC to CA1_TL" << std::endl;
std::map<int, std::vector<int>> div_CA1_BisC_CA1_TL;
for (int i = IDrange_CA1_BisC[0]; i <= IDrange_CA1_BisC[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Bistratified/CA1-Trilaminar/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_TL[0];
    div_CA1_BisC_CA1_TL.emplace(i - IDrange_CA1_BisC[0], div_data );
}

// CA1-TL -> CA1_TL
std::cout << "Loading CA1_TL to CA1_TL" << std::endl;
std::map<int, std::vector<int>> div_CA1_TL_CA1_TL;
for (int i = IDrange_CA1_TL[0]; i <= IDrange_CA1_TL[1]; i++) {
    std::string dataset_div_post = "Div/CA1-Trilaminar/CA1-Trilaminar/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_CA1_TL[0];
    div_CA1_TL_CA1_TL.emplace(i - IDrange_CA1_TL[0], div_data );
}

// Register PRE maps (targets: CA1_TL)
div_CA3_PC.emplace("CA1_TL", div_CA3_PC_CA1_TL );
div_CA1_PC.emplace("CA1_TL", div_CA1_PC_CA1_TL );
div_CA1_BisC.emplace("CA1_TL", div_CA1_BisC_CA1_TL );
div_CA1_TL.emplace("CA1_TL", div_CA1_TL_CA1_TL );


// ==========================================================================
// Finally add divergence maps into big map (CA1 + afferents)
// ==========================================================================

map_bigcon.emplace("EC_LEC3",   div_EC_LEC3 );
map_bigcon.emplace("EC_MEC3",   div_EC_MEC3 );
map_bigcon.emplace("CA3_PC",    div_CA3_PC );
map_bigcon.emplace("CA1_PC",    div_CA1_PC );
map_bigcon.emplace("CA1_BC",    div_CA1_BC );
map_bigcon.emplace("CA1_AAC",   div_CA1_AAC );
map_bigcon.emplace("CA1_BCCCK", div_CA1_BCCCK );
map_bigcon.emplace("CA1_BisC",  div_CA1_BisC );
map_bigcon.emplace("CA1_NG",    div_CA1_NG );
map_bigcon.emplace("CA1_OLM",   div_CA1_OLM );
map_bigcon.emplace("CA1_TL",    div_CA1_TL );


// ---------------------------------------------------------------------------
// WEIGHTS (DIVERGENCE STYLE: PRE -> POST) — variable names preserved
// ---------------------------------------------------------------------------

// EC_LEC3
// Phase 3.5 getScale
auto getScale = [&](const std::string& name) -> float {
    auto it = ::hippomodel::initial_scaling_factors.find(name);
    return (it != ::hippomodel::initial_scaling_factors.end()) ? it->second : 1.0f;
};

std::map<std::string, float> weights_EC_LEC3;
weights_EC_LEC3.insert(std::pair<std::string, float>("CA1_PC", baselineWts["LEC3_CA1PC"] * getScale("LEC3_CA1PC")));   
weights_EC_LEC3.insert(std::pair<std::string, float>("CA1_AAC", baselineWts["LEC3_CA1AAC"] * getScale("LEC3_CA1AAC")));  
weights_EC_LEC3.insert(std::pair<std::string, float>("CA1_BC", baselineWts["LEC3_CA1BC"] * getScale("LEC3_CA1BC")));   
weights_EC_LEC3.insert(std::pair<std::string, float>("CA1_BCCCK", baselineWts["LEC3_CA1BCCCK"] * getScale("LEC3_CA1BCCCK"))); 
weights_EC_LEC3.insert(std::pair<std::string, float>("CA1_NG", baselineWts["LEC3_CA1NG"] * getScale("LEC3_CA1NG")));   
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("EC_LEC3", weights_EC_LEC3));

// EC_MEC3
std::map<std::string, float> weights_EC_MEC3;
weights_EC_MEC3.insert(std::pair<std::string, float>("CA1_PC", baselineWts["MEC3_CA1PC"] * getScale("MEC3_CA1PC")));
weights_EC_MEC3.insert(std::pair<std::string, float>("CA1_AAC", baselineWts["MEC3_CA1AAC"] * getScale("MEC3_CA1AAC")));
weights_EC_MEC3.insert(std::pair<std::string, float>("CA1_BC", baselineWts["MEC3_CA1BC"] * getScale("MEC3_CA1BC")));
weights_EC_MEC3.insert(std::pair<std::string, float>("CA1_BCCCK", baselineWts["MEC3_CA1BCCCK"] * getScale("MEC3_CA1BCCCK")));
weights_EC_MEC3.insert(std::pair<std::string, float>("CA1_NG", baselineWts["MEC3_CA1NG"] * getScale("MEC3_CA1NG")));
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("EC_MEC3", weights_EC_MEC3));

// CA3_PC (as PRE into CA1)
std::map<std::string, float> weights_CA3_PC;
weights_CA3_PC.insert(std::pair<std::string, float>("CA1_PC", baselineWts["CA3PC_CA1PC"] * getScale("CA3PC_CA1PC")));
weights_CA3_PC.insert(std::pair<std::string, float>("CA1_AAC", baselineWts["CA3PC_CA1AAC"] * getScale("CA3PC_CA1AAC")));
weights_CA3_PC.insert(std::pair<std::string, float>("CA1_BC", baselineWts["CA3PC_CA1BC"] * getScale("CA3PC_CA1BC")));
weights_CA3_PC.insert(std::pair<std::string, float>("CA1_BCCCK", baselineWts["CA3PC_CA1BCCCK"] * getScale("CA3PC_CA1BCCCK")));
weights_CA3_PC.insert(std::pair<std::string, float>("CA1_BisC", baselineWts["CA3PC_CA1BisC"] * getScale("CA3PC_CA1BisC")));
weights_CA3_PC.insert(std::pair<std::string, float>("CA1_OLM", baselineWts["CA3PC_CA1OLM"] * getScale("CA3PC_CA1OLM")));
weights_CA3_PC.insert(std::pair<std::string, float>("CA1_TL", baselineWts["CA3PC_CA1TL"] * getScale("CA3PC_CA1TL")));
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("CA3_PC", weights_CA3_PC));

// CA1_PC (as PRE)
std::map<std::string, float> weights_CA1_PC;
weights_CA1_PC.insert(std::pair<std::string, float>("CA1_PC", baselineWts["CA1PC_CA1PC"] * getScale("CA1PC_CA1PC")));
weights_CA1_PC.insert(std::pair<std::string, float>("CA1_AAC", baselineWts["CA1PC_CA1AAC"] * getScale("CA1PC_CA1AAC")));
weights_CA1_PC.insert(std::pair<std::string, float>("CA1_BC", baselineWts["CA1PC_CA1BC"] * getScale("CA1PC_CA1BC")));
weights_CA1_PC.insert(std::pair<std::string, float>("CA1_BCCCK", baselineWts["CA1PC_CA1BCCCK"] * getScale("CA1PC_CA1BCCCK")));
weights_CA1_PC.insert(std::pair<std::string, float>("CA1_BisC", baselineWts["CA1PC_CA1BisC"] * getScale("CA1PC_CA1BisC")));
weights_CA1_PC.insert(std::pair<std::string, float>("CA1_OLM", baselineWts["CA1PC_CA1OLM"] * getScale("CA1PC_CA1OLM")));
weights_CA1_PC.insert(std::pair<std::string, float>("CA1_TL", baselineWts["CA1PC_CA1TL"] * getScale("CA1PC_CA1TL")));
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("CA1_PC", weights_CA1_PC));

// CA1_AAC (as PRE)
std::map<std::string, float> weights_CA1_AAC;
weights_CA1_AAC.insert(std::pair<std::string, float>("CA1_PC", baselineWts["CA1AAC_CA1PC"] * getScale("CA1AAC_CA1PC")));
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("CA1_AAC", weights_CA1_AAC));

// CA1_BC (as PRE)
std::map<std::string, float> weights_CA1_BC;
weights_CA1_BC.insert(std::pair<std::string, float>("CA1_PC", baselineWts["CA1BC_CA1PC"] * getScale("CA1BC_CA1PC")));
weights_CA1_BC.insert(std::pair<std::string, float>("CA1_AAC", baselineWts["CA1BC_CA1AAC"] * getScale("CA1BC_CA1AAC")));
weights_CA1_BC.insert(std::pair<std::string, float>("CA1_BC", baselineWts["CA1BC_CA1BC"] * getScale("CA1BC_CA1BC")));
weights_CA1_BC.insert(std::pair<std::string, float>("CA1_BCCCK", baselineWts["CA1BC_CA1BCCCK"] * getScale("CA1BC_CA1BCCCK")));
weights_CA1_BC.insert(std::pair<std::string, float>("CA1_BisC", baselineWts["CA1BC_CA1BisC"] * getScale("CA1BC_CA1BisC")));
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("CA1_BC", weights_CA1_BC));

// CA1_BCCCK (as PRE)
std::map<std::string, float> weights_CA1_BCCCK;
weights_CA1_BCCCK.insert(std::pair<std::string, float>("CA1_PC", baselineWts["CA1BCCCK_CA1PC"] * getScale("CA1BCCCK_CA1PC")));
weights_CA1_BCCCK.insert(std::pair<std::string, float>("CA1_AAC", baselineWts["CA1BCCCK_CA1AAC"] * getScale("CA1BCCCK_CA1AAC")));
weights_CA1_BCCCK.insert(std::pair<std::string, float>("CA1_BC", baselineWts["CA1BCCCK_CA1BC"] * getScale("CA1BCCCK_CA1BC")));//use BC-BC data
weights_CA1_BCCCK.insert(std::pair<std::string, float>("CA1_BCCCK", baselineWts["CA1BCCCK_CA1BCCCK"] * getScale("CA1BCCCK_CA1BCCCK")));
weights_CA1_BCCCK.insert(std::pair<std::string, float>("CA1_BisC", baselineWts["CA1BCCCK_CA1BisC"] * getScale("CA1BCCCK_CA1BisC")));//use BC-BisC data
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("CA1_BCCCK", weights_CA1_BCCCK));

// CA1_BisC (as PRE)
std::map<std::string, float> weights_CA1_BisC;
weights_CA1_BisC.insert(std::pair<std::string, float>("CA1_PC", baselineWts["CA1BisC_CA1PC"] * getScale("CA1BisC_CA1PC")));
weights_CA1_BisC.insert(std::pair<std::string, float>("CA1_AAC", baselineWts["CA1BisC_CA1AAC"] * getScale("CA1BisC_CA1AAC")));
weights_CA1_BisC.insert(std::pair<std::string, float>("CA1_BC", baselineWts["CA1BisC_CA1BC"] * getScale("CA1BisC_CA1BC")));
weights_CA1_BisC.insert(std::pair<std::string, float>("CA1_BCCCK", baselineWts["CA1BisC_CA1BCCCK"] * getScale("CA1BisC_CA1BCCCK")));//use BC-CCK data
weights_CA1_BisC.insert(std::pair<std::string, float>("CA1_BisC", baselineWts["CA1BisC_CA1BisC"] * getScale("CA1BisC_CA1BisC")));//we have BisC-BisC data, 1.747
weights_CA1_BisC.insert(std::pair<std::string, float>("CA1_OLM", baselineWts["CA1BisC_CA1OLM"] * getScale("CA1BisC_CA1OLM")));
weights_CA1_BisC.insert(std::pair<std::string, float>("CA1_TL", baselineWts["CA1BisC_CA1TL"] * getScale("CA1BisC_CA1TL")));//use general CA1BC-FSIN data
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("CA1_BisC", weights_CA1_BisC));

// CA1_NG (as PRE)
std::map<std::string, float> weights_CA1_NG;
weights_CA1_NG.insert(std::pair<std::string, float>("CA1_PC", baselineWts["CA1NG_CA1PC"] * getScale("CA1NG_CA1PC")));
weights_CA1_NG.insert(std::pair<std::string, float>("CA1_AAC", baselineWts["CA1NG_CA1AAC"] * getScale("CA1NG_CA1AAC")));
weights_CA1_NG.insert(std::pair<std::string, float>("CA1_BC", baselineWts["CA1NG_CA1BC"] * getScale("CA1NG_CA1BC")));//use BC-BC data
weights_CA1_NG.insert(std::pair<std::string, float>("CA1_BCCCK", baselineWts["CA1NG_CA1BCCCK"] * getScale("CA1NG_CA1BCCCK"))); // use BC-CCK data
weights_CA1_NG.insert(std::pair<std::string, float>("CA1_NG", baselineWts["CA1NG_CA1NG"] * getScale("CA1NG_CA1NG")));
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("CA1_NG", weights_CA1_NG));

// CA1_OLM (as PRE)
std::map<std::string, float> weights_CA1_OLM;
weights_CA1_OLM.insert(std::pair<std::string, float>("CA1_PC", baselineWts["CA1OLM_CA1PC"] * getScale("CA1OLM_CA1PC")));
weights_CA1_OLM.insert(std::pair<std::string, float>("CA1_AAC", baselineWts["CA1OLM_CA1AAC"] * getScale("CA1OLM_CA1AAC")));
weights_CA1_OLM.insert(std::pair<std::string, float>("CA1_BC", baselineWts["CA1OLM_CA1BC"] * getScale("CA1OLM_CA1BC")));//use BC-BC data
weights_CA1_OLM.insert(std::pair<std::string, float>("CA1_BCCCK", baselineWts["CA1OLM_CA1BCCCK"] * getScale("CA1OLM_CA1BCCCK")));// use BC-CCK data
weights_CA1_OLM.insert(std::pair<std::string, float>("CA1_NG", baselineWts["CA1OLM_CA1NG"] * getScale("CA1OLM_CA1NG")));
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("CA1_OLM", weights_CA1_OLM));

// CA1_TL (as PRE)
std::map<std::string, float> weights_CA1_TL;
weights_CA1_TL.insert(std::pair<std::string, float>("CA1_PC", baselineWts["CA1TL_CA1PC"] * getScale("CA1TL_CA1PC")));
weights_CA1_TL.insert(std::pair<std::string, float>("CA1_AAC", baselineWts["CA1TL_CA1AAC"] * getScale("CA1TL_CA1AAC")));
weights_CA1_TL.insert(std::pair<std::string, float>("CA1_BC", baselineWts["CA1TL_CA1BC"] * getScale("CA1TL_CA1BC")));//use BisC-BC data
weights_CA1_TL.insert(std::pair<std::string, float>("CA1_BCCCK", baselineWts["CA1TL_CA1BCCCK"] * getScale("CA1TL_CA1BCCCK")));// use BC-CCK data
weights_CA1_TL.insert(std::pair<std::string, float>("CA1_BisC", baselineWts["CA1TL_CA1BisC"] * getScale("CA1TL_CA1BisC")));//use BC-BisC data
weights_CA1_TL.insert(std::pair<std::string, float>("CA1_OLM", baselineWts["CA1TL_CA1OLM"] * getScale("CA1TL_CA1OLM")));
weights_CA1_TL.insert(std::pair<std::string, float>("CA1_TL", baselineWts["CA1TL_CA1TL"] * getScale("CA1TL_CA1TL")));//use general CA1BC-FSIN data
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("CA1_TL", weights_CA1_TL));

	

MyConnection* myConn = new MyConnection;
connectionIDs["LEC3_CA1PC"] = sim.connect(EC_LEC3, CA1_PC, myConn, 1.0, 0.268, SYN_FIXED);//0.268
connectionIDs["MEC3_CA1PC"] = sim.connect(EC_MEC3, CA1_PC, myConn, 1.0, 0.268, SYN_FIXED);//0.268
connectionIDs["CA3PC_CA1PC"] = sim.connect(CA3_PC, CA1_PC, myConn, 1.0, 0.608, SYN_FIXED);//0.608
connectionIDs["CA1PC_CA1PC"] = sim.connect(CA1_PC, CA1_PC, myConn, 1.0, 0.97, SYN_FIXED);
connectionIDs["CA1AAC_CA1PC"] = sim.connect(CA1_AAC, CA1_PC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA1BC_CA1PC"] = sim.connect(CA1_BC, CA1_PC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA1BCCCK_CA1PC"] = sim.connect(CA1_BCCCK, CA1_PC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA1BisC_CA1PC"] = sim.connect(CA1_BisC, CA1_PC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA1NG_CA1PC"] = sim.connect(CA1_NG, CA1_PC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA1OLM_CA1PC"] = sim.connect(CA1_OLM, CA1_PC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA1TL_CA1PC"] = sim.connect(CA1_TL, CA1_PC, myConn, 1.0, 0.0, SYN_FIXED);

connectionIDs["LEC3_CA1AAC"] = sim.connect(EC_LEC3, CA1_AAC, myConn, 1.0, 0.769, SYN_FIXED);
connectionIDs["MEC3_CA1AAC"] = sim.connect(EC_MEC3, CA1_AAC, myConn, 1.0, 0.769, SYN_FIXED);
connectionIDs["CA3PC_CA1AAC"] = sim.connect(CA3_PC, CA1_AAC, myConn, 1.0, 0.769, SYN_FIXED);
connectionIDs["CA1PC_CA1AAC"] = sim.connect(CA1_PC, CA1_AAC, myConn, 1.0, 0.769, SYN_FIXED);
connectionIDs["CA1BC_CA1AAC"] = sim.connect(CA1_BC, CA1_AAC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA1BCCCK_CA1AAC"] = sim.connect(CA1_BCCCK, CA1_AAC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA1BisC_CA1AAC"] = sim.connect(CA1_BisC, CA1_AAC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA1NG_CA1AAC"] = sim.connect(CA1_NG, CA1_AAC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA1OLM_CA1AAC"] = sim.connect(CA1_OLM, CA1_AAC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA1TL_CA1AAC"] = sim.connect(CA1_TL, CA1_AAC, myConn, 1.0, 0.0, SYN_FIXED);

connectionIDs["LEC3_CA1BC"] = sim.connect(EC_LEC3, CA1_BC, myConn, 1.0, 0.769, SYN_FIXED);
connectionIDs["MEC3_CA1BC"] = sim.connect(EC_MEC3, CA1_BC, myConn, 1.0, 0.769, SYN_FIXED);
connectionIDs["CA3PC_CA1BC"] = sim.connect(CA3_PC, CA1_BC, myConn, 1.0, 0.769, SYN_FIXED);
connectionIDs["CA1PC_CA1BC"] = sim.connect(CA1_PC, CA1_BC, myConn, 1.0, 0.769, SYN_FIXED);
connectionIDs["CA1BC_CA1BC"] = sim.connect(CA1_BC, CA1_BC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA1BCCCK_CA1BC"] = sim.connect(CA1_BCCCK, CA1_BC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA1BisC_CA1BC"] = sim.connect(CA1_BisC, CA1_BC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA1NG_CA1BC"] = sim.connect(CA1_NG, CA1_BC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA1OLM_CA1BC"] = sim.connect(CA1_OLM, CA1_BC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA1TL_CA1BC"] = sim.connect(CA1_TL, CA1_BC, myConn, 1.0, 0.0, SYN_FIXED);

connectionIDs["LEC3_CA1BCCCK"] = sim.connect(EC_LEC3, CA1_BCCCK, myConn, 1.0, 1.045, SYN_FIXED);
connectionIDs["MEC3_CA1BCCCK"] = sim.connect(EC_MEC3, CA1_BCCCK, myConn, 1.0, 1.045, SYN_FIXED);
connectionIDs["CA3PC_CA1BCCCK"] = sim.connect(CA3_PC, CA1_BCCCK, myConn, 1.0, 1.045, SYN_FIXED);
connectionIDs["CA1PC_CA1BCCCK"] = sim.connect(CA1_PC, CA1_BCCCK, myConn, 1.0, 1.045, SYN_FIXED);
connectionIDs["CA1BC_CA1BCCCK"] = sim.connect(CA1_BC, CA1_BCCCK, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA1BCCCK_CA1BCCCK"] = sim.connect(CA1_BCCCK, CA1_BCCCK, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA1BisC_CA1BCCCK"] = sim.connect(CA1_BisC, CA1_BCCCK, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA1NG_CA1BCCCK"] = sim.connect(CA1_NG, CA1_BCCCK, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA1OLM_CA1BCCCK"] = sim.connect(CA1_OLM, CA1_BCCCK, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA1TL_CA1BCCCK"] = sim.connect(CA1_TL, CA1_BCCCK, myConn, 1.0, 0.0, SYN_FIXED);

//No EC-CA1BisC in h5 connectivity matrix
connectionIDs["CA3PC_CA1BisC"] = sim.connect(CA3_PC, CA1_BisC, myConn, 1.0, 0.81, SYN_FIXED);
connectionIDs["CA1PC_CA1BisC"] = sim.connect(CA1_PC, CA1_BisC, myConn, 1.0, 0.81, SYN_FIXED);
connectionIDs["CA1BC_CA1BisC"] = sim.connect(CA1_BC, CA1_BisC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA1BCCCK_CA1BisC"] = sim.connect(CA1_BCCCK, CA1_BisC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA1BisC_CA1BisC"] = sim.connect(CA1_BisC, CA1_BisC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA1TL_CA1BisC"] = sim.connect(CA1_TL, CA1_BisC, myConn, 1.0, 0.0, SYN_FIXED);

connectionIDs["LEC3_CA1NG"] = sim.connect(EC_LEC3, CA1_NG, myConn, 1.0, 0.9, SYN_FIXED);
connectionIDs["MEC3_CA1NG"] = sim.connect(EC_MEC3, CA1_NG, myConn, 1.0, 0.9, SYN_FIXED);
connectionIDs["CA1NG_CA1NG"] = sim.connect(CA1_NG, CA1_NG, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["CA1OLM_CA1NG"] = sim.connect(CA1_OLM, CA1_NG, myConn, 1.0, 0.0, SYN_FIXED);

connectionIDs["CA3PC_CA1OLM"] = sim.connect(CA3_PC, CA1_OLM, myConn, 1.0, 0.9, SYN_FIXED);
connectionIDs["CA1PC_CA1OLM"] = sim.connect(CA1_PC, CA1_OLM, myConn, 1.0, 0.9, SYN_FIXED);
connectionIDs["CA1BisC_CA1OLM"] = sim.connect(CA1_BisC, CA1_OLM, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA1TL_CA1OLM"] = sim.connect(CA1_TL, CA1_OLM, myConn, 1.0, 0.0, SYN_FIXED);// for OLM, pre-OLM and OLM-post all has GABAb

connectionIDs["CA3PC_CA1TL"] = sim.connect(CA3_PC, CA1_TL, myConn, 1.0, 0.9, SYN_FIXED);//0.9 - 0.69 - (0,1)
connectionIDs["CA1PC_CA1TL"] = sim.connect(CA1_PC, CA1_TL, myConn, 1.0, 0.9, SYN_FIXED);//0.9 - 0.69 - (0,1)
connectionIDs["CA1BisC_CA1TL"] = sim.connect(CA1_BisC, CA1_TL, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["CA1TL_CA1TL"] = sim.connect(CA1_TL, CA1_TL, myConn, 1.0, 0.0, SYN_FIXED);	


