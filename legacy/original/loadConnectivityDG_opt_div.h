//------------------ load connectivity ---------------------------------//
std::map<std::string, std::map<int, std::vector<int>>> div_EC_LEC;
std::map<std::string, std::map<int, std::vector<int>>> div_EC_MEC;
std::map<std::string, std::map<int, std::vector<int>>> div_DG_GC;
std::map<std::string, std::map<int, std::vector<int>>> div_DG_MC;
std::map<std::string, std::map<int, std::vector<int>>> div_DG_BC;
std::map<std::string, std::map<int, std::vector<int>>> div_DG_AAC;
std::map<std::string, std::map<int, std::vector<int>>> div_DG_BCCCK;
std::map<std::string, std::map<int, std::vector<int>>> div_DG_HICAP;
std::map<std::string, std::map<int, std::vector<int>>> div_DG_HIPP;
std::map<std::string, std::map<int, std::vector<int>>> div_DG_MOPP;
std::map<std::string, std::map<int, std::vector<int>>> div_DG_TML;

// ------------------------------------------------------------
// DG_GC (Granule Cells)
// ------------------------------------------------------------

// EC-LEC -> DG_GC
std::cout << "Loading EC_LEC to DG_GC" << std::endl;
std::map<int, std::vector<int>> div_EC_LEC_DG_GC;
for (int i = IDrange_EC_LEC[0]; i <= IDrange_EC_LEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-LEC/DG-GC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_GC[0];
    }
    div_EC_LEC_DG_GC.emplace(i - IDrange_EC_LEC[0], div_data );
}

// EC-MEC -> DG_GC
std::cout << "Loading EC_MEC to DG_GC" << std::endl;
std::map<int, std::vector<int>> div_EC_MEC_DG_GC;
for (int i = IDrange_EC_MEC[0]; i <= IDrange_EC_MEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-MEC/DG-GC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_GC[0];
    }
    div_EC_MEC_DG_GC.emplace(i - IDrange_EC_MEC[0], div_data );
}

// DG-MC -> DG_GC
std::map<int, std::vector<int>> div_DG_MC_DG_GC;
for (int i = IDrange_DG_MC[0]; i <= IDrange_DG_MC[1]; i++) {
    std::string dataset_div_post = "Div/DG-MC/DG-GC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_GC[0];
    }
    div_DG_MC_DG_GC.emplace(i - IDrange_DG_MC[0], div_data );
}

// DG-BC -> DG_GC
std::map<int, std::vector<int>> div_DG_BC_DG_GC;
for (int i = IDrange_DG_BC[0]; i <= IDrange_DG_BC[1]; i++) {
    std::string dataset_div_post = "Div/DG-BC/DG-GC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_GC[0];
    }
    div_DG_BC_DG_GC.emplace(i - IDrange_DG_BC[0], div_data );
}

// DG-AAC -> DG_GC
std::map<int, std::vector<int>> div_DG_AAC_DG_GC;
for (int i = IDrange_DG_AAC[0]; i <= IDrange_DG_AAC[1]; i++) {
    std::string dataset_div_post = "Div/DG-AAC/DG-GC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_GC[0];
    }
    div_DG_AAC_DG_GC.emplace(i - IDrange_DG_AAC[0], div_data );
}

// DG-BCCCK -> DG_GC
std::map<int, std::vector<int>> div_DG_BCCCK_DG_GC;
for (int i = IDrange_DG_BCCCK[0]; i <= IDrange_DG_BCCCK[1]; i++) {
    std::string dataset_div_post = "Div/DG-BCCCK/DG-GC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_GC[0];
    }
    div_DG_BCCCK_DG_GC.emplace(i - IDrange_DG_BCCCK[0], div_data );
}

// DG-HICAP -> DG_GC
std::cout << "Loading DG_HICAP to DG_GC" << std::endl;
std::map<int, std::vector<int>> div_DG_HICAP_DG_GC;
for (int i = IDrange_DG_HICAP[0]; i <= IDrange_DG_HICAP[1]; i++) {
    std::string dataset_div_post = "Div/DG-HICAP/DG-GC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_GC[0];
    div_DG_HICAP_DG_GC.emplace(i - IDrange_DG_HICAP[0], div_data );
}

// DG-HIPP -> DG_GC
std::cout << "Loading DG_HIPP to DG_GC" << std::endl;
std::map<int, std::vector<int>> div_DG_HIPP_DG_GC;
for (int i = IDrange_DG_HIPP[0]; i <= IDrange_DG_HIPP[1]; i++) {
    std::string dataset_div_post = "Div/DG-HIPP/DG-GC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_GC[0];
    div_DG_HIPP_DG_GC.emplace(i - IDrange_DG_HIPP[0], div_data );
}

// DG-MOPP -> DG_GC
std::cout << "Loading DG_MOPP to DG_GC" << std::endl;
std::map<int, std::vector<int>> div_DG_MOPP_DG_GC;
for (int i = IDrange_DG_MOPP[0]; i <= IDrange_DG_MOPP[1]; i++) {
    std::string dataset_div_post = "Div/DG-MOPP/DG-GC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_GC[0];
    div_DG_MOPP_DG_GC.emplace(i - IDrange_DG_MOPP[0], div_data );
}

// DG-TML -> DG_GC
std::cout << "Loading DG_TML to DG_GC" << std::endl;
std::map<int, std::vector<int>> div_DG_TML_DG_GC;
for (int i = IDrange_DG_TML[0]; i <= IDrange_DG_TML[1]; i++) {
    std::string dataset_div_post = "Div/DG-TML/DG-GC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_GC[0];
    div_DG_TML_DG_GC.emplace(i - IDrange_DG_TML[0], div_data );
}


// Insert DG_GC into divergence maps
div_EC_LEC.emplace("DG_GC", div_EC_LEC_DG_GC );
div_EC_MEC.emplace("DG_GC", div_EC_MEC_DG_GC );
div_DG_MC.emplace("DG_GC",  div_DG_MC_DG_GC );
div_DG_BC.emplace("DG_GC",  div_DG_BC_DG_GC );
div_DG_AAC.emplace("DG_GC", div_DG_AAC_DG_GC );
div_DG_BCCCK.emplace("DG_GC", div_DG_BCCCK_DG_GC );
div_DG_HICAP.emplace("DG_GC", div_DG_HICAP_DG_GC );
div_DG_HIPP.emplace("DG_GC", div_DG_HIPP_DG_GC );
div_DG_MOPP.emplace("DG_GC", div_DG_MOPP_DG_GC );
div_DG_TML.emplace("DG_GC", div_DG_TML_DG_GC );

// ------------------------------------------------------------
// DG_MC (Mossy Cells)
// ------------------------------------------------------------

// DG-GC -> DG_MC
std::map<int, std::vector<int>> div_DG_GC_DG_MC;
for (int i = IDrange_DG_GC[0]; i <= IDrange_DG_GC[1]; i++) {
    std::string dataset_div_post = "Div/DG-GC/DG-MC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_MC[0];
    }
    div_DG_GC_DG_MC.emplace(i - IDrange_DG_GC[0], div_data );
}

// DG-MC -> DG_MC
std::map<int, std::vector<int>> div_DG_MC_DG_MC;
for (int i = IDrange_DG_MC[0]; i <= IDrange_DG_MC[1]; i++) {
    std::string dataset_div_post = "Div/DG-MC/DG-MC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_MC[0];
    }
    div_DG_MC_DG_MC.emplace(i - IDrange_DG_MC[0], div_data );
}

// DG-AAC -> DG_MC
std::map<int, std::vector<int>> div_DG_AAC_DG_MC;
for (int i = IDrange_DG_AAC[0]; i <= IDrange_DG_AAC[1]; i++) {
    std::string dataset_div_post = "Div/DG-AAC/DG-MC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_MC[0];
    }
    div_DG_AAC_DG_MC.emplace(i - IDrange_DG_AAC[0], div_data );
}

// DG-TML -> DG_MC
std::cout << "Loading DG_TML to DG_MC" << std::endl;
std::map<int, std::vector<int>> div_DG_TML_DG_MC;
for (int i = IDrange_DG_TML[0]; i <= IDrange_DG_TML[1]; i++) {
    std::string dataset_div_post = "Div/DG-TML/DG-MC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_MC[0];
    div_DG_TML_DG_MC.emplace(i - IDrange_DG_TML[0], div_data );
}


// Insert DG_MC into divergence maps
div_DG_GC.emplace("DG_MC",  div_DG_GC_DG_MC );
div_DG_MC.emplace("DG_MC",  div_DG_MC_DG_MC );
div_DG_AAC.emplace("DG_MC", div_DG_AAC_DG_MC );
div_DG_TML.emplace("DG_MC", div_DG_TML_DG_MC );

// ------------------------------------------------------------
// DG_BC (DG Basket Cells)
// ------------------------------------------------------------

// EC-LEC -> DG_BC
std::map<int, std::vector<int>> div_EC_LEC_DG_BC;
for (int i = IDrange_EC_LEC[0]; i <= IDrange_EC_LEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-LEC/DG-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_BC[0];
    }
    div_EC_LEC_DG_BC.emplace(i - IDrange_EC_LEC[0], div_data );
}

// EC-MEC -> DG_BC
std::map<int, std::vector<int>> div_EC_MEC_DG_BC;
for (int i = IDrange_EC_MEC[0]; i <= IDrange_EC_MEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-MEC/DG-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_BC[0];
    }
    div_EC_MEC_DG_BC.emplace(i - IDrange_EC_MEC[0], div_data );
}

// DG-MC -> DG_BC
std::map<int, std::vector<int>> div_DG_MC_DG_BC;
for (int i = IDrange_DG_MC[0]; i <= IDrange_DG_MC[1]; i++) {
    std::string dataset_div_post = "Div/DG-MC/DG-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_BC[0];
    }
    div_DG_MC_DG_BC.emplace(i - IDrange_DG_MC[0], div_data );
}

// DG-BC -> DG-BC
std::map<int, std::vector<int>> div_DG_BC_DG_BC;
for (int i = IDrange_DG_BC[0]; i <= IDrange_DG_BC[1]; i++) {
    std::string dataset_div_post = "Div/DG-BC/DG-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_BC[0];
    }
    div_DG_BC_DG_BC.emplace(i - IDrange_DG_BC[0], div_data );
}

// DG-GC -> DG_BC in Hippo
std::map<int, std::vector<int>> div_DG_GC_DG_BC;
for (int i = IDrange_DG_GC[0]; i <= IDrange_DG_GC[1]; i++){
   std::string dataset_div_post = "Div/DG-GC/DG-BC/"+std::to_string(i);
   std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_BC[0];
    }
    div_DG_GC_DG_BC.emplace(i - IDrange_DG_GC[0], div_data );
}
   
// DG-BCCCK -> DG_BC
std::map<int, std::vector<int>> div_DG_BCCCK_DG_BC;
for (int i = IDrange_DG_BCCCK[0]; i <= IDrange_DG_BCCCK[1]; i++) {
    std::string dataset_div_post = "Div/DG-BCCCK/DG-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_BC[0];
    }
    div_DG_BCCCK_DG_BC.emplace(i - IDrange_DG_BCCCK[0], div_data );
}

// DG-HICAP -> DG_BC
std::cout << "Loading DG_HICAP to DG_BC" << std::endl;
std::map<int, std::vector<int>> div_DG_HICAP_DG_BC;
for (int i = IDrange_DG_HICAP[0]; i <= IDrange_DG_HICAP[1]; i++) {
    std::string dataset_div_post = "Div/DG-HICAP/DG-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_BC[0];
    div_DG_HICAP_DG_BC.emplace(i - IDrange_DG_HICAP[0], div_data );
}

// DG-HIPP -> DG_BC
std::cout << "Loading DG_HIPP to DG_BC" << std::endl;
std::map<int, std::vector<int>> div_DG_HIPP_DG_BC;
for (int i = IDrange_DG_HIPP[0]; i <= IDrange_DG_HIPP[1]; i++) {
    std::string dataset_div_post = "Div/DG-HIPP/DG-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_BC[0];
    div_DG_HIPP_DG_BC.emplace(i - IDrange_DG_HIPP[0], div_data );
}

// DG-MOPP -> DG_BC
std::cout << "Loading DG_MOPP to DG_BC" << std::endl;
std::map<int, std::vector<int>> div_DG_MOPP_DG_BC;
for (int i = IDrange_DG_MOPP[0]; i <= IDrange_DG_MOPP[1]; i++) {
    std::string dataset_div_post = "Div/DG-MOPP/DG-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_BC[0];
    div_DG_MOPP_DG_BC.emplace(i - IDrange_DG_MOPP[0], div_data );
}

// DG-TML -> DG_BC
std::cout << "Loading DG_TML to DG_BC" << std::endl;
std::map<int, std::vector<int>> div_DG_TML_DG_BC;
for (int i = IDrange_DG_TML[0]; i <= IDrange_DG_TML[1]; i++) {
    std::string dataset_div_post = "Div/DG-TML/DG-BC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_BC[0];
    div_DG_TML_DG_BC.emplace(i - IDrange_DG_TML[0], div_data );
}

// Insert DG_BC into divergence maps
div_EC_LEC.emplace("DG_BC", div_EC_LEC_DG_BC );
div_EC_MEC.emplace("DG_BC", div_EC_MEC_DG_BC );
div_DG_MC.emplace("DG_BC",  div_DG_MC_DG_BC );
div_DG_GC.emplace("DG_BC", div_DG_GC_DG_BC ); // commented out in your snippet
div_DG_BC.emplace("DG_BC",  div_DG_BC_DG_BC );
div_DG_BCCCK.emplace("DG_BC",  div_DG_BCCCK_DG_BC );
div_DG_HICAP.emplace("DG_BC", div_DG_HICAP_DG_BC );
div_DG_HIPP.emplace("DG_BC", div_DG_HIPP_DG_BC );
div_DG_MOPP.emplace("DG_BC", div_DG_MOPP_DG_BC );
div_DG_TML.emplace("DG_BC",  div_DG_TML_DG_BC );

// ------------------------------------------------------------
// DG_AAC (DG Axo-Axonic Cells)
// ------------------------------------------------------------

// EC-LEC -> DG_AAC
std::map<int, std::vector<int>> div_EC_LEC_DG_AAC;
for (int i = IDrange_EC_LEC[0]; i <= IDrange_EC_LEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-LEC/DG-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_AAC[0];
    }
    div_EC_LEC_DG_AAC.emplace(i - IDrange_EC_LEC[0], div_data );
}

// EC-MEC -> DG_AAC
std::map<int, std::vector<int>> div_EC_MEC_DG_AAC;
for (int i = IDrange_EC_MEC[0]; i <= IDrange_EC_MEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-MEC/DG-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_AAC[0];
    }
    div_EC_MEC_DG_AAC.emplace(i - IDrange_EC_MEC[0], div_data );
}

// DG-GC -> DG_AAC
std::map<int, std::vector<int>> div_DG_GC_DG_AAC;
for (int i = IDrange_DG_GC[0]; i <= IDrange_DG_GC[1]; i++) {
    std::string dataset_div_post = "Div/DG-GC/DG-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_AAC[0];
    }
    div_DG_GC_DG_AAC.emplace(i - IDrange_DG_GC[0], div_data );
}

// DG-MC -> DG_AAC
std::map<int, std::vector<int>> div_DG_MC_DG_AAC;
for (int i = IDrange_DG_MC[0]; i <= IDrange_DG_MC[1]; i++) {
    std::string dataset_div_post = "Div/DG-MC/DG-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_AAC[0];
    }
    div_DG_MC_DG_AAC.emplace(i - IDrange_DG_MC[0], div_data );
}

// DG-BC -> DG_AAC
std::map<int, std::vector<int>> div_DG_BC_DG_AAC;
for (int i = IDrange_DG_BC[0]; i <= IDrange_DG_BC[1]; i++) {
    std::string dataset_div_post = "Div/DG-BC/DG-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_AAC[0];
    }
    div_DG_BC_DG_AAC.emplace(i - IDrange_DG_BC[0], div_data );
}

// DG-BCCCK -> DG_AAC
std::map<int, std::vector<int>> div_DG_BCCCK_DG_AAC;
for (int i = IDrange_DG_BCCCK[0]; i <= IDrange_DG_BCCCK[1]; i++) {
    std::string dataset_div_post = "Div/DG-BCCCK/DG-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_AAC[0];
    }
    div_DG_BCCCK_DG_AAC.emplace(i - IDrange_DG_BCCCK[0], div_data );
}

// DG-HICAP -> DG_AAC
std::cout << "Loading DG_HICAP to DG_AAC" << std::endl;
std::map<int, std::vector<int>> div_DG_HICAP_DG_AAC;
for (int i = IDrange_DG_HICAP[0]; i <= IDrange_DG_HICAP[1]; i++) {
    std::string dataset_div_post = "Div/DG-HICAP/DG-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_AAC[0];
    div_DG_HICAP_DG_AAC.emplace(i - IDrange_DG_HICAP[0], div_data );
}

// DG-HIPP -> DG_AAC
std::cout << "Loading DG_HIPP to DG_AAC" << std::endl;
std::map<int, std::vector<int>> div_DG_HIPP_DG_AAC;
for (int i = IDrange_DG_HIPP[0]; i <= IDrange_DG_HIPP[1]; i++) {
    std::string dataset_div_post = "Div/DG-HIPP/DG-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_AAC[0];
    div_DG_HIPP_DG_AAC.emplace(i - IDrange_DG_HIPP[0], div_data );
}

// DG-MOPP -> DG_AAC
std::cout << "Loading DG_MOPP to DG_AAC" << std::endl;
std::map<int, std::vector<int>> div_DG_MOPP_DG_AAC;
for (int i = IDrange_DG_MOPP[0]; i <= IDrange_DG_MOPP[1]; i++) {
    std::string dataset_div_post = "Div/DG-MOPP/DG-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_AAC[0];
    div_DG_MOPP_DG_AAC.emplace(i - IDrange_DG_MOPP[0], div_data );
}

// DG-TML -> DG_AAC
std::cout << "Loading DG_TML to DG_AAC" << std::endl;
std::map<int, std::vector<int>> div_DG_TML_DG_AAC;
for (int i = IDrange_DG_TML[0]; i <= IDrange_DG_TML[1]; i++) {
    std::string dataset_div_post = "Div/DG-TML/DG-AAC/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_AAC[0];
    div_DG_TML_DG_AAC.emplace(i - IDrange_DG_TML[0], div_data );
}


// Insert DG_AAC into divergence maps
div_EC_LEC.emplace("DG_AAC", div_EC_LEC_DG_AAC );
div_EC_MEC.emplace("DG_AAC", div_EC_MEC_DG_AAC );
div_DG_GC.emplace("DG_AAC",  div_DG_GC_DG_AAC );
div_DG_MC.emplace("DG_AAC",  div_DG_MC_DG_AAC );
div_DG_BC.emplace("DG_AAC",  div_DG_BC_DG_AAC );
div_DG_BCCCK.emplace("DG_AAC",  div_DG_BCCCK_DG_AAC );
div_DG_HICAP.emplace("DG_AAC", div_DG_HICAP_DG_AAC );
div_DG_HIPP.emplace("DG_AAC", div_DG_HIPP_DG_AAC );
div_DG_MOPP.emplace("DG_AAC", div_DG_MOPP_DG_AAC );
div_DG_TML.emplace("DG_AAC",  div_DG_TML_DG_AAC );

// ------------------------------------------------------------
// DG_BCCCK (DG Basket CCK)
// ------------------------------------------------------------

// EC-LEC -> DG_BCCCK
std::map<int, std::vector<int>> div_EC_LEC_DG_BCCCK;
for (int i = IDrange_EC_LEC[0]; i <= IDrange_EC_LEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-LEC/DG-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_BCCCK[0];
    }
    div_EC_LEC_DG_BCCCK.emplace(i - IDrange_EC_LEC[0], div_data );
}

// EC-MEC -> DG_BCCCK
std::map<int, std::vector<int>> div_EC_MEC_DG_BCCCK;
for (int i = IDrange_EC_MEC[0]; i <= IDrange_EC_MEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-MEC/DG-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_BCCCK[0];
    }
    div_EC_MEC_DG_BCCCK.emplace(i - IDrange_EC_MEC[0], div_data );
}

// DG-GC -> DG_BCCCK
std::map<int, std::vector<int>> div_DG_GC_DG_BCCCK;
for (int i = IDrange_DG_GC[0]; i <= IDrange_DG_GC[1]; i++) {
    std::string dataset_div_post = "Div/DG-GC/DG-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_BCCCK[0];
    }
    div_DG_GC_DG_BCCCK.emplace(i - IDrange_DG_GC[0], div_data );
}

// DG-AAC -> DG_BCCCK
std::map<int, std::vector<int>> div_DG_AAC_DG_BCCCK;
for (int i = IDrange_DG_AAC[0]; i <= IDrange_DG_AAC[1]; i++) {
    std::string dataset_div_post = "Div/DG-AAC/DG-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_BCCCK[0];
    }
    div_DG_AAC_DG_BCCCK.emplace(i - IDrange_DG_AAC[0], div_data );
}

// DG-BC -> DG_BCCCK
std::map<int, std::vector<int>> div_DG_BC_DG_BCCCK;
for (int i = IDrange_DG_BC[0]; i <= IDrange_DG_BC[1]; i++) {
    std::string dataset_div_post = "Div/DG-BC/DG-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_BCCCK[0];
    }
    div_DG_BC_DG_BCCCK.emplace(i - IDrange_DG_BC[0], div_data );
}

// DG-BCCCK -> DG_BCCCK
std::map<int, std::vector<int>> div_DG_BCCCK_DG_BCCCK;
for (int i = IDrange_DG_BCCCK[0]; i <= IDrange_DG_BCCCK[1]; i++) {
    std::string dataset_div_post = "Div/DG-BCCCK/DG-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < div_data.size(); j++) {
        div_data[j] -= IDrange_DG_BCCCK[0];
    }
    div_DG_BCCCK_DG_BCCCK.emplace(i - IDrange_DG_BCCCK[0], div_data );
}

// DG-HICAP -> DG_BCCCK
std::cout << "Loading DG_HICAP to DG_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_DG_HICAP_DG_BCCCK;
for (int i = IDrange_DG_HICAP[0]; i <= IDrange_DG_HICAP[1]; i++) {
    std::string dataset_div_post = "Div/DG-HICAP/DG-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_BCCCK[0];
    div_DG_HICAP_DG_BCCCK.emplace(i - IDrange_DG_HICAP[0], div_data );
}

// DG-HIPP -> DG_BCCCK
std::cout << "Loading DG_HIPP to DG_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_DG_HIPP_DG_BCCCK;
for (int i = IDrange_DG_HIPP[0]; i <= IDrange_DG_HIPP[1]; i++) {
    std::string dataset_div_post = "Div/DG-HIPP/DG-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_BCCCK[0];
    div_DG_HIPP_DG_BCCCK.emplace(i - IDrange_DG_HIPP[0], div_data );
}

// DG-MOPP -> DG_BCCCK
std::cout << "Loading DG_MOPP to DG_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_DG_MOPP_DG_BCCCK;
for (int i = IDrange_DG_MOPP[0]; i <= IDrange_DG_MOPP[1]; i++) {
    std::string dataset_div_post = "Div/DG-MOPP/DG-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_BCCCK[0];
    div_DG_MOPP_DG_BCCCK.emplace(i - IDrange_DG_MOPP[0], div_data );
}

// DG-TML -> DG_BCCCK
std::cout << "Loading DG_TML to DG_BCCCK" << std::endl;
std::map<int, std::vector<int>> div_DG_TML_DG_BCCCK;
for (int i = IDrange_DG_TML[0]; i <= IDrange_DG_TML[1]; i++) {
    std::string dataset_div_post = "Div/DG-TML/DG-BCCCK/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_BCCCK[0];
    div_DG_TML_DG_BCCCK.emplace(i - IDrange_DG_TML[0], div_data );
}


// Insert DG_BCCCK into divergence maps
div_EC_LEC.emplace("DG_BCCCK", div_EC_LEC_DG_BCCCK );
div_EC_MEC.emplace("DG_BCCCK", div_EC_MEC_DG_BCCCK );
div_DG_GC.emplace("DG_BCCCK", div_DG_GC_DG_BCCCK );
div_DG_AAC.emplace("DG_BCCCK", div_DG_AAC_DG_BCCCK );
div_DG_BC.emplace("DG_BCCCK", div_DG_BC_DG_BCCCK );
div_DG_BCCCK.emplace("DG_BCCCK", div_DG_BCCCK_DG_BCCCK );
div_DG_HICAP.emplace("DG_BCCCK", div_DG_HICAP_DG_BCCCK );
div_DG_HIPP.emplace("DG_BCCCK", div_DG_HIPP_DG_BCCCK );
div_DG_MOPP.emplace("DG_BCCCK", div_DG_MOPP_DG_BCCCK );
div_DG_TML.emplace("DG_BCCCK",  div_DG_TML_DG_BCCCK );

// ------------------------------------------------------------
// DG_HICAP
// Presyn: EC_LEC, EC_MEC, DG_GC, DG_MC, DG_BC, DG_BCCCK, DG_HICAP, DG_HIPP, DG_MOPP, DG_TML
// ------------------------------------------------------------

std::cout << "Loading EC_LEC to DG_HICAP" << std::endl;
std::map<int, std::vector<int>> div_EC_LEC_DG_HICAP;
for (int i = IDrange_EC_LEC[0]; i <= IDrange_EC_LEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-LEC/DG-HICAP/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_HICAP[0];
    div_EC_LEC_DG_HICAP.emplace(i - IDrange_EC_LEC[0], div_data );
}

std::cout << "Loading EC_MEC to DG_HICAP" << std::endl;
std::map<int, std::vector<int>> div_EC_MEC_DG_HICAP;
for (int i = IDrange_EC_MEC[0]; i <= IDrange_EC_MEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-MEC/DG-HICAP/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_HICAP[0];
    div_EC_MEC_DG_HICAP.emplace(i - IDrange_EC_MEC[0], div_data );
}

std::cout << "Loading DG_GC to DG_HICAP" << std::endl;
std::map<int, std::vector<int>> div_DG_GC_DG_HICAP;
for (int i = IDrange_DG_GC[0]; i <= IDrange_DG_GC[1]; i++) {
    std::string dataset_div_post = "Div/DG-GC/DG-HICAP/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_HICAP[0];
    div_DG_GC_DG_HICAP.emplace(i - IDrange_DG_GC[0], div_data );
}

std::cout << "Loading DG_MC to DG_HICAP" << std::endl;
std::map<int, std::vector<int>> div_DG_MC_DG_HICAP;
for (int i = IDrange_DG_MC[0]; i <= IDrange_DG_MC[1]; i++) {
    std::string dataset_div_post = "Div/DG-MC/DG-HICAP/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_HICAP[0];
    div_DG_MC_DG_HICAP.emplace(i - IDrange_DG_MC[0], div_data );
}

std::cout << "Loading DG_BC to DG_HICAP" << std::endl;
std::map<int, std::vector<int>> div_DG_BC_DG_HICAP;
for (int i = IDrange_DG_BC[0]; i <= IDrange_DG_BC[1]; i++) {
    std::string dataset_div_post = "Div/DG-BC/DG-HICAP/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_HICAP[0];
    div_DG_BC_DG_HICAP.emplace(i - IDrange_DG_BC[0], div_data );
}

std::cout << "Loading DG_BCCCK to DG_HICAP" << std::endl;
std::map<int, std::vector<int>> div_DG_BCCCK_DG_HICAP;
for (int i = IDrange_DG_BCCCK[0]; i <= IDrange_DG_BCCCK[1]; i++) {
    std::string dataset_div_post = "Div/DG-BCCCK/DG-HICAP/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_HICAP[0];
    div_DG_BCCCK_DG_HICAP.emplace(i - IDrange_DG_BCCCK[0], div_data );
}

std::cout << "Loading DG_HICAP to DG_HICAP" << std::endl;
std::map<int, std::vector<int>> div_DG_HICAP_DG_HICAP;
for (int i = IDrange_DG_HICAP[0]; i <= IDrange_DG_HICAP[1]; i++) {
    std::string dataset_div_post = "Div/DG-HICAP/DG-HICAP/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_HICAP[0];
    div_DG_HICAP_DG_HICAP.emplace(i - IDrange_DG_HICAP[0], div_data );
}

std::cout << "Loading DG_HIPP to DG_HICAP" << std::endl;
std::map<int, std::vector<int>> div_DG_HIPP_DG_HICAP;
for (int i = IDrange_DG_HIPP[0]; i <= IDrange_DG_HIPP[1]; i++) {
    std::string dataset_div_post = "Div/DG-HIPP/DG-HICAP/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_HICAP[0];
    div_DG_HIPP_DG_HICAP.emplace(i - IDrange_DG_HIPP[0], div_data );
}

std::cout << "Loading DG_MOPP to DG_HICAP" << std::endl;
std::map<int, std::vector<int>> div_DG_MOPP_DG_HICAP;
for (int i = IDrange_DG_MOPP[0]; i <= IDrange_DG_MOPP[1]; i++) {
    std::string dataset_div_post = "Div/DG-MOPP/DG-HICAP/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_HICAP[0];
    div_DG_MOPP_DG_HICAP.emplace(i - IDrange_DG_MOPP[0], div_data );
}

std::cout << "Loading DG_TML to DG_HICAP" << std::endl;
std::map<int, std::vector<int>> div_DG_TML_DG_HICAP;
for (int i = IDrange_DG_TML[0]; i <= IDrange_DG_TML[1]; i++) {
    std::string dataset_div_post = "Div/DG-TML/DG-HICAP/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_HICAP[0];
    div_DG_TML_DG_HICAP.emplace(i - IDrange_DG_TML[0], div_data );
}

// Collect
div_EC_LEC.emplace("DG_HICAP", div_EC_LEC_DG_HICAP );
div_EC_MEC.emplace("DG_HICAP", div_EC_MEC_DG_HICAP );
div_DG_GC.emplace("DG_HICAP",  div_DG_GC_DG_HICAP );
div_DG_MC.emplace("DG_HICAP",  div_DG_MC_DG_HICAP );
div_DG_BC.emplace("DG_HICAP",  div_DG_BC_DG_HICAP );
div_DG_BCCCK.emplace("DG_HICAP", div_DG_BCCCK_DG_HICAP );
div_DG_HICAP.emplace("DG_HICAP", div_DG_HICAP_DG_HICAP );
div_DG_HIPP.emplace("DG_HICAP", div_DG_HIPP_DG_HICAP );
div_DG_MOPP.emplace("DG_HICAP", div_DG_MOPP_DG_HICAP );
div_DG_TML.emplace("DG_HICAP", div_DG_TML_DG_HICAP );


// ------------------------------------------------------------
// DG_HIPP
// Presyn: DG_GC, DG_MC, DG_TML
// ------------------------------------------------------------

std::cout << "Loading DG_GC to DG_HIPP" << std::endl;
std::map<int, std::vector<int>> div_DG_GC_DG_HIPP;
for (int i = IDrange_DG_GC[0]; i <= IDrange_DG_GC[1]; i++) {
    std::string dataset_div_post = "Div/DG-GC/DG-HIPP/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_HIPP[0];
    div_DG_GC_DG_HIPP.emplace(i - IDrange_DG_GC[0], div_data );
}

std::cout << "Loading DG_MC to DG_HIPP" << std::endl;
std::map<int, std::vector<int>> div_DG_MC_DG_HIPP;
for (int i = IDrange_DG_MC[0]; i <= IDrange_DG_MC[1]; i++) {
    std::string dataset_div_post = "Div/DG-MC/DG-HIPP/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_HIPP[0];
    div_DG_MC_DG_HIPP.emplace(i - IDrange_DG_MC[0], div_data );
}

std::cout << "Loading DG_TML to DG_HIPP" << std::endl;
std::map<int, std::vector<int>> div_DG_TML_DG_HIPP;
for (int i = IDrange_DG_TML[0]; i <= IDrange_DG_TML[1]; i++) {
    std::string dataset_div_post = "Div/DG-TML/DG-HIPP/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_HIPP[0];
    div_DG_TML_DG_HIPP.emplace(i - IDrange_DG_TML[0], div_data );
}

// Collect
div_DG_GC.emplace("DG_HIPP", div_DG_GC_DG_HIPP );
div_DG_MC.emplace("DG_HIPP", div_DG_MC_DG_HIPP );
div_DG_TML.emplace("DG_HIPP", div_DG_TML_DG_HIPP );


// ------------------------------------------------------------
// DG_MOPP
// Presyn: EC_LEC, EC_MEC, DG_HIPP, DG_MOPP, DG_TML
// ------------------------------------------------------------

std::cout << "Loading EC_LEC to DG_MOPP" << std::endl;
std::map<int, std::vector<int>> div_EC_LEC_DG_MOPP;
for (int i = IDrange_EC_LEC[0]; i <= IDrange_EC_LEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-LEC/DG-MOPP/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_MOPP[0];
    div_EC_LEC_DG_MOPP.emplace(i - IDrange_EC_LEC[0], div_data );
}

std::cout << "Loading EC_MEC to DG_MOPP" << std::endl;
std::map<int, std::vector<int>> div_EC_MEC_DG_MOPP;
for (int i = IDrange_EC_MEC[0]; i <= IDrange_EC_MEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-MEC/DG-MOPP/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_MOPP[0];
    div_EC_MEC_DG_MOPP.emplace(i - IDrange_EC_MEC[0], div_data );
}

std::cout << "Loading DG_HIPP to DG_MOPP" << std::endl;
std::map<int, std::vector<int>> div_DG_HIPP_DG_MOPP;
for (int i = IDrange_DG_HIPP[0]; i <= IDrange_DG_HIPP[1]; i++) {
    std::string dataset_div_post = "Div/DG-HIPP/DG-MOPP/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_MOPP[0];
    div_DG_HIPP_DG_MOPP.emplace(i - IDrange_DG_HIPP[0], div_data );
}

std::cout << "Loading DG_MOPP to DG_MOPP" << std::endl;
std::map<int, std::vector<int>> div_DG_MOPP_DG_MOPP;
for (int i = IDrange_DG_MOPP[0]; i <= IDrange_DG_MOPP[1]; i++) {
    std::string dataset_div_post = "Div/DG-MOPP/DG-MOPP/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_MOPP[0];
    div_DG_MOPP_DG_MOPP.emplace(i - IDrange_DG_MOPP[0], div_data );
}

std::cout << "Loading DG_TML to DG_MOPP" << std::endl;
std::map<int, std::vector<int>> div_DG_TML_DG_MOPP;
for (int i = IDrange_DG_TML[0]; i <= IDrange_DG_TML[1]; i++) {
    std::string dataset_div_post = "Div/DG-TML/DG-MOPP/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_MOPP[0];
    div_DG_TML_DG_MOPP.emplace(i - IDrange_DG_TML[0], div_data );
}

// Collect
div_EC_LEC.emplace("DG_MOPP", div_EC_LEC_DG_MOPP );
div_EC_MEC.emplace("DG_MOPP", div_EC_MEC_DG_MOPP );
div_DG_HIPP.emplace("DG_MOPP", div_DG_HIPP_DG_MOPP );
div_DG_MOPP.emplace("DG_MOPP", div_DG_MOPP_DG_MOPP );
div_DG_TML.emplace("DG_MOPP", div_DG_TML_DG_MOPP );


// ------------------------------------------------------------
// DG_TML
// Presyn: EC_LEC, EC_MEC, DG_HICAP, DG_HIPP, DG_MOPP, DG_TML
// ------------------------------------------------------------

std::cout << "Loading EC_LEC to DG_TML" << std::endl;
std::map<int, std::vector<int>> div_EC_LEC_DG_TML;
for (int i = IDrange_EC_LEC[0]; i <= IDrange_EC_LEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-LEC/DG-TML/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_TML[0];
    div_EC_LEC_DG_TML.emplace(i - IDrange_EC_LEC[0], div_data );
}

std::cout << "Loading EC_MEC to DG_TML" << std::endl;
std::map<int, std::vector<int>> div_EC_MEC_DG_TML;
for (int i = IDrange_EC_MEC[0]; i <= IDrange_EC_MEC[1]; i++) {
    std::string dataset_div_post = "Div/EC-MEC/DG-TML/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_TML[0];
    div_EC_MEC_DG_TML.emplace(i - IDrange_EC_MEC[0], div_data );
}

std::cout << "Loading DG_HICAP to DG_TML" << std::endl;
std::map<int, std::vector<int>> div_DG_HICAP_DG_TML;
for (int i = IDrange_DG_HICAP[0]; i <= IDrange_DG_HICAP[1]; i++) {
    std::string dataset_div_post = "Div/DG-HICAP/DG-TML/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_TML[0];
    div_DG_HICAP_DG_TML.emplace(i - IDrange_DG_HICAP[0], div_data );
}

std::cout << "Loading DG_HIPP to DG_TML" << std::endl;
std::map<int, std::vector<int>> div_DG_HIPP_DG_TML;
for (int i = IDrange_DG_HIPP[0]; i <= IDrange_DG_HIPP[1]; i++) {
    std::string dataset_div_post = "Div/DG-HIPP/DG-TML/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_TML[0];
    div_DG_HIPP_DG_TML.emplace(i - IDrange_DG_HIPP[0], div_data );
}

std::cout << "Loading DG_MOPP to DG_TML" << std::endl;
std::map<int, std::vector<int>> div_DG_MOPP_DG_TML;
for (int i = IDrange_DG_MOPP[0]; i <= IDrange_DG_MOPP[1]; i++) {
    std::string dataset_div_post = "Div/DG-MOPP/DG-TML/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_TML[0];
    div_DG_MOPP_DG_TML.emplace(i - IDrange_DG_MOPP[0], div_data );
}

std::cout << "Loading DG_TML to DG_TML" << std::endl;
std::map<int, std::vector<int>> div_DG_TML_DG_TML;
for (int i = IDrange_DG_TML[0]; i <= IDrange_DG_TML[1]; i++) {
    std::string dataset_div_post = "Div/DG-TML/DG-TML/" + std::to_string(i);
    std::vector<int> div_data = tryReadVector(file, dataset_div_post);
    for (int j = 0; j < (int)div_data.size(); j++) div_data[j] -= IDrange_DG_TML[0];
    div_DG_TML_DG_TML.emplace(i - IDrange_DG_TML[0], div_data );
}

// Collect
div_EC_LEC.emplace("DG_TML", div_EC_LEC_DG_TML );
div_EC_MEC.emplace("DG_TML", div_EC_MEC_DG_TML );
div_DG_HICAP.emplace("DG_TML", div_DG_HICAP_DG_TML );
div_DG_HIPP.emplace("DG_TML", div_DG_HIPP_DG_TML );
div_DG_MOPP.emplace("DG_TML", div_DG_MOPP_DG_TML );
div_DG_TML.emplace("DG_TML",  div_DG_TML_DG_TML );


// Finally add divergence maps into big map
map_bigcon.emplace("EC_LEC", div_EC_LEC);
map_bigcon.emplace("EC_MEC", div_EC_MEC );
map_bigcon.emplace("DG_GC", div_DG_GC );
map_bigcon.emplace("DG_MC", div_DG_MC );
map_bigcon.emplace("DG_BC", div_DG_BC );
map_bigcon.emplace("DG_AAC", div_DG_AAC );
map_bigcon.emplace("DG_BCCCK", div_DG_BCCCK );
map_bigcon.emplace("DG_HICAP",div_DG_HICAP);
map_bigcon.emplace("DG_HIPP", div_DG_HIPP );
map_bigcon.emplace("DG_MOPP", div_DG_MOPP );
map_bigcon.emplace("DG_TML",  div_DG_TML  );

// ------------------------------------------------------------
// EC_LEC as PRE (7)
// baselineWts[0..6]
// ------------------------------------------------------------
// Phase 3.5 getScale
auto getScale = [&](const std::string& name) -> float {
    auto it = ::hippomodel::initial_scaling_factors.find(name);
    return (it != ::hippomodel::initial_scaling_factors.end()) ? it->second : 1.0f;
};

std::map<std::string, float> weights_EC_LEC; //0.85, 0.065, 0.11, 0.04 - DGGC=0.8Hz, large
weights_EC_LEC.insert(std::pair<std::string, float>("DG_GC", baselineWts["LEC_DGGC"] * getScale("LEC_DGGC"))); //0.051(Gene,modify a,b)
weights_EC_LEC.insert(std::pair<std::string, float>("DG_AAC", baselineWts["LEC_DGAAC"] * getScale("LEC_DGAAC"))); //0.97(Gene)
weights_EC_LEC.insert(std::pair<std::string, float>("DG_BC", baselineWts["LEC_DGBC"] * getScale("LEC_DGBC"))); //1.7(Gene)
weights_EC_LEC.insert(std::pair<std::string, float>("DG_BCCCK", baselineWts["LEC_DGBCCCK"] * getScale("LEC_DGBCCCK"))); //1.198(Gene)
weights_EC_LEC.insert(std::pair<std::string, float>("DG_HICAP", baselineWts["LEC_DGHICAP"] * getScale("LEC_DGHICAP"))); //0.451(Gene)
weights_EC_LEC.insert(std::pair<std::string, float>("DG_MOPP", baselineWts["LEC_DGMOPP"] * getScale("LEC_DGMOPP"))); //0.607(Gene)
weights_EC_LEC.insert(std::pair<std::string, float>("DG_TML", baselineWts["LEC_DGTML"] * getScale("LEC_DGTML"))); //2.1(Gene)
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("EC_LEC", weights_EC_LEC));


// ------------------------------------------------------------
// EC_MEC as PRE (7)
// baselineWts[7..13]
// ------------------------------------------------------------
std::map<std::string, float> weights_EC_MEC;
weights_EC_MEC.insert(std::pair<std::string, float>("DG_GC", baselineWts["MEC_DGGC"] * getScale("MEC_DGGC")));  //0.051(Gene,modify a,b)
weights_EC_MEC.insert(std::pair<std::string, float>("DG_AAC", baselineWts["MEC_DGAAC"] * getScale("MEC_DGAAC")));  //0.97(Gene)
weights_EC_MEC.insert(std::pair<std::string, float>("DG_BC", baselineWts["MEC_DGBC"] * getScale("MEC_DGBC")));  //1.7(Gene)
weights_EC_MEC.insert(std::pair<std::string, float>("DG_BCCCK", baselineWts["MEC_DGBCCCK"] * getScale("MEC_DGBCCCK"))); //1.198(Gene)
weights_EC_MEC.insert(std::pair<std::string, float>("DG_HICAP", baselineWts["MEC_DGHICAP"] * getScale("MEC_DGHICAP"))); //0.451(Gene)
weights_EC_MEC.insert(std::pair<std::string, float>("DG_MOPP", baselineWts["MEC_DGMOPP"] * getScale("MEC_DGMOPP"))); //0.607(Gene)
weights_EC_MEC.insert(std::pair<std::string, float>("DG_TML", baselineWts["MEC_DGTML"] * getScale("MEC_DGTML"))); //2.1(Gene)
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("EC_MEC", weights_EC_MEC));


// ------------------------------------------------------------
// DG_GC as PRE (5)  [DGGC -> DGBCCCK kept commented-out]
// baselineWts[14..18]
// ------------------------------------------------------------
std::map<std::string, float> weights_DG_GC;
weights_DG_GC.insert(std::pair<std::string, float>("DG_MC", baselineWts["DGGC_DGMC"] * getScale("DGGC_DGMC"))); //9.32 - 0.43 (0.2% MC-, 1.2 = 0.3Hz)
weights_DG_GC.insert(std::pair<std::string, float>("DG_AAC", baselineWts["DGGC_DGAAC"] * getScale("DGGC_DGAAC"))); //3.77(Gene)
weights_DG_GC.insert(std::pair<std::string, float>("DG_BC", baselineWts["DGGC_DGBC"] * getScale("DGGC_DGBC"))); //6.7(Gene)
//weights_DG_GC.insert(std::pair<std::string, float>("DG_BCCCK", baselineWts[??])); //6.7(Gene) - need to check!  // KEEP COMMENTED-OUT
weights_DG_GC.insert(std::pair<std::string, float>("DG_HICAP", baselineWts["DGGC_DGHICAP"] * getScale("DGGC_DGHICAP"))); //1.824(Gene)
weights_DG_GC.insert(std::pair<std::string, float>("DG_HIPP", baselineWts["DGGC_DGHIPP"] * getScale("DGGC_DGHIPP"))); //4.328(Gene)
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("DG_GC", weights_DG_GC));


// ------------------------------------------------------------
// DG_MC as PRE (6)
// baselineWts[19..24]
// ------------------------------------------------------------
// DG_MC as PRE (0.2%, 0.4%, 0.5% works; start to see some oscilation at 0.7%; 0.8% with some modified make it obvious 1.5Hz oscillation)
//(1.5% of original is too large! GPT suggest at least 0.25%, and should be around 0.05% - 0.1%)
// Even suppose 5% of the 1182 inputs (59) effectively align, then 1.5% mean 59*unitary EPSP, even EPSP is small 0.1mV, it will generate 0.18mV big!
std::map<std::string, float> weights_DG_MC;
weights_DG_MC.insert(std::pair<std::string, float>("DG_GC", baselineWts["DGMC_DGGC"] * getScale("DGMC_DGGC"))); //1.798 - 0.007(0.4%), 0.0126(0.7%), 0.0141(<0.8%)
weights_DG_MC.insert(std::pair<std::string, float>("DG_MC", baselineWts["DGMC_DGMC"] * getScale("DGMC_DGMC"))); //2.3 - 0.009(0.4%), 0.0161(0.7%), 0.0184(0.8%)
weights_DG_MC.insert(std::pair<std::string, float>("DG_AAC", baselineWts["DGMC_DGAAC"] * getScale("DGMC_DGAAC"))); //3.75 - 0.015(0.4%), 0.026(0.7%), 0.03(0.8%)
weights_DG_MC.insert(std::pair<std::string, float>("DG_BC", baselineWts["DGMC_DGBC"] * getScale("DGMC_DGBC"))); //6.66 - 0.0267(0.4%), 0.047(0.7%), 0.053(0.8%)
weights_DG_MC.insert(std::pair<std::string, float>("DG_HICAP", baselineWts["DGMC_DGHICAP"] * getScale("DGMC_DGHICAP"))); //0.46 - 0.0018(0.4%), 0.0032(0.7%), 0.0037(0.8%)
weights_DG_MC.insert(std::pair<std::string, float>("DG_HIPP", baselineWts["DGMC_DGHIPP"] * getScale("DGMC_DGHIPP"))); //2.479 - 0.0099(0.4%), 0.0174(0.7%), 0.02(0.8%)
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("DG_MC", weights_DG_MC));


// ------------------------------------------------------------
// DG_AAC as PRE (3)
// baselineWts[25..27]
// ------------------------------------------------------------
std::map<std::string, float> weights_DG_AAC;
weights_DG_AAC.insert(std::pair<std::string, float>("DG_GC", baselineWts["DGAAC_DGGC"] * getScale("DGAAC_DGGC"))); //0.358(type1 GABAa Gene,modify ab)
weights_DG_AAC.insert(std::pair<std::string, float>("DG_MC", baselineWts["DGAAC_DGMC"] * getScale("DGAAC_DGMC"))); //2.76 - use optimized ratio estimate it as 0.528
weights_DG_AAC.insert(std::pair<std::string, float>("DG_BCCCK", baselineWts["DGAAC_DGBCCCK"] * getScale("DGAAC_DGBCCCK"))); //1.087
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("DG_AAC", weights_DG_AAC));


// ------------------------------------------------------------
// DG_BC as PRE (5)
// baselineWts[28..32]
// ------------------------------------------------------------
std::map<std::string, float> weights_DG_BC;
weights_DG_BC.insert(std::pair<std::string, float>("DG_GC", baselineWts["DGBC_DGGC"] * getScale("DGBC_DGGC"))); //0.358(type1 GABAa Gene,modify ab)
weights_DG_BC.insert(std::pair<std::string, float>("DG_AAC", baselineWts["DGBC_DGAAC"] * getScale("DGBC_DGAAC"))); //0.736
weights_DG_BC.insert(std::pair<std::string, float>("DG_BC", baselineWts["DGBC_DGBC"] * getScale("DGBC_DGBC"))); //1.623
weights_DG_BC.insert(std::pair<std::string, float>("DG_BCCCK", baselineWts["DGBC_DGBCCCK"] * getScale("DGBC_DGBCCCK"))); //1.087
weights_DG_BC.insert(std::pair<std::string, float>("DG_HICAP", baselineWts["DGBC_DGHICAP"] * getScale("DGBC_DGHICAP"))); //0.678
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("DG_BC", weights_DG_BC));


// ------------------------------------------------------------
// DG_BCCCK as PRE (5)
// baselineWts[33..37]
// ------------------------------------------------------------
std::map<std::string, float> weights_DG_BCCCK;
weights_DG_BCCCK.insert(std::pair<std::string, float>("DG_GC", baselineWts["DGBCCCK_DGGC"] * getScale("DGBCCCK_DGGC"))); //0.358(type1 GABAa Gene,modify ab)
weights_DG_BCCCK.insert(std::pair<std::string, float>("DG_AAC", baselineWts["DGBCCCK_DGAAC"] * getScale("DGBCCCK_DGAAC"))); //0.736
weights_DG_BCCCK.insert(std::pair<std::string, float>("DG_BC", baselineWts["DGBCCCK_DGBC"] * getScale("DGBCCCK_DGBC"))); //1.623
weights_DG_BCCCK.insert(std::pair<std::string, float>("DG_BCCCK", baselineWts["DGBCCCK_DGBCCCK"] * getScale("DGBCCCK_DGBCCCK"))); //1.087
weights_DG_BCCCK.insert(std::pair<std::string, float>("DG_HICAP", baselineWts["DGBCCCK_DGHICAP"] * getScale("DGBCCCK_DGHICAP"))); //0.678
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("DG_BCCCK", weights_DG_BCCCK));


// ------------------------------------------------------------
// DG_HICAP as PRE (6)
// baselineWts[38..43]
// ------------------------------------------------------------
std::map<std::string, float> weights_DG_HICAP;
weights_DG_HICAP.insert(std::pair<std::string, float>("DG_GC", baselineWts["DGHICAP_DGGC"] * getScale("DGHICAP_DGGC"))); //0.358(type1 GABAa Gene,modify ab)
weights_DG_HICAP.insert(std::pair<std::string, float>("DG_AAC", baselineWts["DGHICAP_DGAAC"] * getScale("DGHICAP_DGAAC"))); //0.736
weights_DG_HICAP.insert(std::pair<std::string, float>("DG_BC", baselineWts["DGHICAP_DGBC"] * getScale("DGHICAP_DGBC"))); //1.623
weights_DG_HICAP.insert(std::pair<std::string, float>("DG_BCCCK", baselineWts["DGHICAP_DGBCCCK"] * getScale("DGHICAP_DGBCCCK"))); //1.087
weights_DG_HICAP.insert(std::pair<std::string, float>("DG_HICAP", baselineWts["DGHICAP_DGHICAP"] * getScale("DGHICAP_DGHICAP"))); //0.678
weights_DG_HICAP.insert(std::pair<std::string, float>("DG_TML", baselineWts["DGHICAP_DGTML"] * getScale("DGHICAP_DGTML"))); //1.912
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("DG_HICAP", weights_DG_HICAP));


// ------------------------------------------------------------
// DG_HIPP as PRE (7)
// baselineWts[44..50]
// ------------------------------------------------------------
std::map<std::string, float> weights_DG_HIPP; //too large!
weights_DG_HIPP.insert(std::pair<std::string, float>("DG_GC", baselineWts["DGHIPP_DGGC"] * getScale("DGHIPP_DGGC"))); //0.358(type1 GABAa Gene,modify ab)
weights_DG_HIPP.insert(std::pair<std::string, float>("DG_AAC", baselineWts["DGHIPP_DGAAC"] * getScale("DGHIPP_DGAAC"))); //0.736
weights_DG_HIPP.insert(std::pair<std::string, float>("DG_BC", baselineWts["DGHIPP_DGBC"] * getScale("DGHIPP_DGBC"))); //1.623
weights_DG_HIPP.insert(std::pair<std::string, float>("DG_BCCCK", baselineWts["DGHIPP_DGBCCCK"] * getScale("DGHIPP_DGBCCCK"))); //1.087
weights_DG_HIPP.insert(std::pair<std::string, float>("DG_HICAP", baselineWts["DGHIPP_DGHICAP"] * getScale("DGHIPP_DGHICAP"))); //0.678
weights_DG_HIPP.insert(std::pair<std::string, float>("DG_MOPP", baselineWts["DGHIPP_DGMOPP"] * getScale("DGHIPP_DGMOPP"))); //1.92
weights_DG_HIPP.insert(std::pair<std::string, float>("DG_TML", baselineWts["DGHIPP_DGTML"] * getScale("DGHIPP_DGTML"))); //1.912
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("DG_HIPP", weights_DG_HIPP));


// ------------------------------------------------------------
// DG_MOPP as PRE (7)
// baselineWts[51..57]
// ------------------------------------------------------------
std::map<std::string, float> weights_DG_MOPP;
weights_DG_MOPP.insert(std::pair<std::string, float>("DG_GC", baselineWts["DGMOPP_DGGC"] * getScale("DGMOPP_DGGC"))); //0.358(type1 GABAa Gene,modify ab)
weights_DG_MOPP.insert(std::pair<std::string, float>("DG_AAC", baselineWts["DGMOPP_DGAAC"] * getScale("DGMOPP_DGAAC"))); //0.736
weights_DG_MOPP.insert(std::pair<std::string, float>("DG_BC", baselineWts["DGMOPP_DGBC"] * getScale("DGMOPP_DGBC"))); //1.623
weights_DG_MOPP.insert(std::pair<std::string, float>("DG_BCCCK", baselineWts["DGMOPP_DGBCCCK"] * getScale("DGMOPP_DGBCCCK"))); //1.087
weights_DG_MOPP.insert(std::pair<std::string, float>("DG_HICAP", baselineWts["DGMOPP_DGHICAP"] * getScale("DGMOPP_DGHICAP"))); //0.678
weights_DG_MOPP.insert(std::pair<std::string, float>("DG_MOPP", baselineWts["DGMOPP_DGMOPP"] * getScale("DGMOPP_DGMOPP"))); //1.92
weights_DG_MOPP.insert(std::pair<std::string, float>("DG_TML", baselineWts["DGMOPP_DGTML"] * getScale("DGMOPP_DGTML"))); //1.912
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("DG_MOPP", weights_DG_MOPP));


// ------------------------------------------------------------
// DG_TML as PRE (9)
// baselineWts[58..66]
// ------------------------------------------------------------
std::map<std::string, float> weights_DG_TML;
weights_DG_TML.insert(std::pair<std::string, float>("DG_GC", baselineWts["DGTML_DGGC"] * getScale("DGTML_DGGC"))); //0.358(type1 GABAa Gene,modify ab)
weights_DG_TML.insert(std::pair<std::string, float>("DG_MC", baselineWts["DGTML_DGMC"] * getScale("DGTML_DGMC"))); //2.76 - use optimized ratio estimate it as 0.528
weights_DG_TML.insert(std::pair<std::string, float>("DG_AAC", baselineWts["DGTML_DGAAC"] * getScale("DGTML_DGAAC"))); //0.736
weights_DG_TML.insert(std::pair<std::string, float>("DG_BC", baselineWts["DGTML_DGBC"] * getScale("DGTML_DGBC"))); //1.623
weights_DG_TML.insert(std::pair<std::string, float>("DG_BCCCK", baselineWts["DGTML_DGBCCCK"] * getScale("DGTML_DGBCCCK"))); //1.087
weights_DG_TML.insert(std::pair<std::string, float>("DG_HICAP", baselineWts["DGTML_DGHICAP"] * getScale("DGTML_DGHICAP"))); //0.678
weights_DG_TML.insert(std::pair<std::string, float>("DG_HIPP", baselineWts["DGTML_DGHIPP"] * getScale("DGTML_DGHIPP"))); //1.4
weights_DG_TML.insert(std::pair<std::string, float>("DG_MOPP", baselineWts["DGTML_DGMOPP"] * getScale("DGTML_DGMOPP"))); //1.92
weights_DG_TML.insert(std::pair<std::string, float>("DG_TML", baselineWts["DGTML_DGTML"] * getScale("DGTML_DGTML"))); //1.912
map_weight.insert(std::pair<std::string, std::map<std::string, float>>("DG_TML", weights_DG_TML));

MyConnection* myConn = new MyConnection;
connectionIDs["LEC_DGGC"] = sim.connect(EC_LEC, DG_GC, myConn, 1.0, 0.11, SYN_FIXED);//0.38(young) or 0.11(mature)
connectionIDs["MEC_DGGC"] = sim.connect(EC_MEC, DG_GC, myConn, 1.0, 0.11, SYN_FIXED);//0.38(young) or 0.11(mature)
connectionIDs["DGMC_DGGC"] = sim.connect(DG_MC, DG_GC, myConn, 1.0, 0.11, SYN_FIXED);//0.38(young) or 0.11(mature)
connectionIDs["DGAAC_DGGC"] = sim.connect(DG_AAC, DG_GC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGBC_DGGC"] = sim.connect(DG_BC, DG_GC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGBCCCK_DGGC"] = sim.connect(DG_BCCCK, DG_GC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["DGHICAP_DGGC"] = sim.connect(DG_HICAP, DG_GC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["DGHIPP_DGGC"] = sim.connect(DG_HIPP, DG_GC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGMOPP_DGGC"] = sim.connect(DG_MOPP, DG_GC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGTML_DGGC"] = sim.connect(DG_TML, DG_GC, myConn, 1.0, 0.0, SYN_FIXED);

connectionIDs["DGGC_DGMC"] = sim.connect(DG_GC, DG_MC, myConn, 1.0, 0.11, SYN_FIXED);//0.38(young) or 0.11(mature)
connectionIDs["DGMC_DGMC"] = sim.connect(DG_MC, DG_MC, myConn, 1.0, 0.11, SYN_FIXED);
connectionIDs["DGAAC_DGMC"] = sim.connect(DG_AAC, DG_MC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGTML_DGMC"] = sim.connect(DG_TML, DG_MC, myConn, 1.0, 0.0, SYN_FIXED);

connectionIDs["LEC_DGAAC"] = sim.connect(EC_LEC, DG_AAC, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["MEC_DGAAC"] = sim.connect(EC_MEC, DG_AAC, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["DGGC_DGAAC"] = sim.connect(DG_GC, DG_AAC, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["DGMC_DGAAC"] = sim.connect(DG_MC, DG_AAC, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["DGBC_DGAAC"] = sim.connect(DG_BC, DG_AAC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGBCCCK_DGAAC"] = sim.connect(DG_BCCCK, DG_AAC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["DGHICAP_DGAAC"] = sim.connect(DG_HICAP, DG_AAC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["DGHIPP_DGAAC"] = sim.connect(DG_HIPP, DG_AAC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGMOPP_DGAAC"] = sim.connect(DG_MOPP, DG_AAC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGTML_DGAAC"] = sim.connect(DG_TML, DG_AAC, myConn, 1.0, 0.0, SYN_FIXED);

connectionIDs["LEC_DGBC"] = sim.connect(EC_LEC, DG_BC, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["MEC_DGBC"] = sim.connect(EC_MEC, DG_BC, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["DGGC_DGBC"] = sim.connect(DG_GC, DG_BC, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["DGMC_DGBC"] = sim.connect(DG_MC, DG_BC, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["DGBC_DGBC"] = sim.connect(DG_BC, DG_BC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGBCCCK_DGBC"] = sim.connect(DG_BCCCK, DG_BC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["DGHICAP_DGBC"] = sim.connect(DG_HICAP, DG_BC, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["DGHIPP_DGBC"] = sim.connect(DG_HIPP, DG_BC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGMOPP_DGBC"] = sim.connect(DG_MOPP, DG_BC, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGTML_DGBC"] = sim.connect(DG_TML, DG_BC, myConn, 1.0, 0.0, SYN_FIXED);

connectionIDs["LEC_DGBCCCK"] = sim.connect(EC_LEC, DG_BCCCK, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["MEC_DGBCCCK"] = sim.connect(EC_MEC, DG_BCCCK, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["DGAAC_DGBCCCK"] = sim.connect(DG_AAC, DG_BCCCK, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGBC_DGBCCCK"] = sim.connect(DG_BC, DG_BCCCK, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGBCCCK_DGBCCCK"] = sim.connect(DG_BCCCK, DG_BCCCK, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["DGHICAP_DGBCCCK"] = sim.connect(DG_HICAP, DG_BCCCK, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["DGHIPP_DGBCCCK"] = sim.connect(DG_HIPP, DG_BCCCK, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGMOPP_DGBCCCK"] = sim.connect(DG_MOPP, DG_BCCCK, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGTML_DGBCCCK"] = sim.connect(DG_TML, DG_BCCCK, myConn, 1.0, 0.0, SYN_FIXED);

connectionIDs["LEC_DGHICAP"] = sim.connect(EC_LEC, DG_HICAP, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["MEC_DGHICAP"] = sim.connect(EC_MEC, DG_HICAP, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["DGGC_DGHICAP"] = sim.connect(DG_GC, DG_HICAP, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["DGMC_DGHICAP"] = sim.connect(DG_MC, DG_HICAP, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["DGBC_DGHICAP"] = sim.connect(DG_BC, DG_HICAP, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGBCCCK_DGHICAP"] = sim.connect(DG_BCCCK, DG_HICAP, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["DGHICAP_DGHICAP"] = sim.connect(DG_HICAP, DG_HICAP, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["DGHIPP_DGHICAP"] = sim.connect(DG_HIPP, DG_HICAP, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGMOPP_DGHICAP"] = sim.connect(DG_MOPP, DG_HICAP, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGTML_DGHICAP"] = sim.connect(DG_TML, DG_HICAP, myConn, 1.0, 0.0, SYN_FIXED);

connectionIDs["DGGC_DGHIPP"] = sim.connect(DG_GC, DG_HIPP, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["DGMC_DGHIPP"] = sim.connect(DG_MC, DG_HIPP, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["DGTML_DGHIPP"] = sim.connect(DG_TML, DG_HIPP, myConn, 1.0, 0.0, SYN_FIXED);

connectionIDs["LEC_DGMOPP"] = sim.connect(EC_LEC, DG_MOPP, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["MEC_DGMOPP"] = sim.connect(EC_MEC, DG_MOPP, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["DGHIPP_DGMOPP"] = sim.connect(DG_HIPP, DG_MOPP, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGMOPP_DGMOPP"] = sim.connect(DG_MOPP, DG_MOPP, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGTML_DGMOPP"] = sim.connect(DG_TML, DG_MOPP, myConn, 1.0, 0.0, SYN_FIXED);

connectionIDs["LEC_DGTML"] = sim.connect(EC_LEC, DG_TML, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["MEC_DGTML"] = sim.connect(EC_MEC, DG_TML, myConn, 1.0, 0.39, SYN_FIXED);
connectionIDs["DGHICAP_DGTML"] = sim.connect(DG_HICAP, DG_TML, myConn, 1.0, 0.07, SYN_FIXED);
connectionIDs["DGHIPP_DGTML"] = sim.connect(DG_HIPP, DG_TML, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGMOPP_DGTML"] = sim.connect(DG_MOPP, DG_TML, myConn, 1.0, 0.0, SYN_FIXED);
connectionIDs["DGTML_DGTML"] = sim.connect(DG_TML, DG_TML, myConn, 1.0, 0.0, SYN_FIXED);
	
