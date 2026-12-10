/* * Copyright (c) 2016 Regents of the University of California. All rights reserved.
*
* Redistribution and use in source and binary forms, with or without
* modification, are permitted provided that the following conditions
* are met:
*
* 1. Redistributions of source code must retain the above copyright
*    notice, this list of conditions and the following disclaimer.
*
* 2. Redistributions in binary form must reproduce the above copyright
*    notice, this list of conditions and the following disclaimer in the
*    documentation and/or other materials provided with the distribution.
*
* 3. The names of its contributors may not be used to endorse or promote
*    products derived from this software without specific prior written
*    permission.
*
* THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
* "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
* LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
* A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
* CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
* EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
* PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
* PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
* LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
* NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
* SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*
* *********************************************************************************************** *
* CARLsim
* created by: (MDR) Micah Richert, (JN) Jayram M. Nageswaran
* maintained by:
* (MA) Mike Avery <averym@uci.edu>
* (MB) Michael Beyeler <mbeyeler@uci.edu>,
* (KDC) Kristofor Carlson <kdcarlso@uci.edu>
* (TSC) Ting-Shuo Chou <tingshuc@uci.edu>
* (HK) Hirak J Kashyap <kashyaph@uci.edu>
*
* CARLsim v1.0: JM, MDR
* CARLsim v2.0/v2.1/v2.2: JM, MDR, MA, MB, KDC
* CARLsim3: MB, KDC, TSC
* CARLsim4: TSC, HK
* CARLsim5: HK, JX, KC
* CARLsim6: LN, JX, KC, KW
*
* CARLsim available from http://socsci.uci.edu/~jkrichma/CARLsim/
* Ver 12/31/2016
*/
#include <omp.h> // OpenMP

#include <carlsim.h>
#include <stopwatch.h>
#include <highfive/H5File.hpp>// include library for hdf5 i/o
using HighFive::File;
using HighFive::DataSet;
using namespace std;
#include <sstream>  // std::istringstream
#include <map>
#include <spikegen_from_file.h>
//#include <unordered_map>

#include "../Nelder_Mead_Opt_GD_modify_final.h"//include EI operation, and do reparameterization, record 'label' to identify excitatory and inhibitory connections
//#include "../Nelder_Mead_Opt_update.h"//no EI operation, and do reparameterization, record 'label' to identify excitatory and inhibitory connections
//#include "../Nelder_Mead_Opt_QG.h"//Include Nelder_Mead function with QG

#include "../generateVerticesCA3.h" // include function that generate vertices with both log uniform (random and +/-30%) and EI-shifted

#include <cassert>  // Include this for capturing error message
#include <random> // Include this to generate random initial guess values

namespace hippomodel {
    std::map<std::string, float> initial_scaling_factors;
}

// File name
const std::string FILE_NAME = "connectivity/CA1EC_scale2_DGMC_scale5_data_divergence_scale10.h5";//scale 10
//const std::string FILE_NAME = "connectivity/CA1_ECscale2_data_divergence_scale500.h5";//scale 500

// Global variable to access connectivity
std::map<std::string, std::map<std::string, std::map<int, std::vector<int>>>> map_bigcon;
std::map<std::string, int> map_IDoffset;
std::map<std::string, std::map<std::string, float>> map_weight;
std::map<int, std::vector<int>> bigcon;

// Global variable - seperate CA3PC as a, b and c (ab looks fine, only need c)
//std::vector<int> IDs_ab;  
std::vector<int> IDs_a; 
std::vector<int> IDs_b; 
std::vector<int> IDs_c;

// Global variable - Seperate DGGC 
std::vector<int> IDs_supra; 
std::vector<int> IDs_infra; 

// Defined the target value and acceptable ranges 
// targeted values are the mean value from all reported mean firing rate (freely moving rats)
// upper and lower bounds are minimum and maximal values from all literatures. Can found from 'Synaptic variable check - Firing rate'
const float targetMeanCA3PC = 0.9f; //
const float targetMeanCA3BC = 21.0f; //
const float targetMeanCA3AAC = 17.58f; //
const float targetMeanCA3BCCCK = 2.82f; // 
const float targetMeanCA3BisC = 30.44f; // use CA1 BisC
const float targetMeanCA3OLM = 6.14f; // use CA3 QuadLM
const float targetMeanCA3TL = 19.5f; // use CA1 TL
const float targetMeanCA3MFA = 2.82f; // No data available. Perplexity estimated 2-5Hz the firing rate is higher than PC but lower than PV+, 
// [1]: Leão RN, Mikulovic S, Leão KE, Munguba H, Gezelius H, Enjin A, Patra K, Eriksson A, Loew LM, Tort AB, Kullander K. OLM interneurons differentially modulate CA3 and entorhinal inputs to hippocampal CA1 neurons. Nat Neurosci. 2012 Nov;15(11):1524-30

//[2] Katona L, Hartwich K, Tomioka R, Somogyi J, Roberts JDB, Wagner K, Joshi A, Klausberger T, Rockland KS, Somogyi P. Synaptic organisation and behaviour-dependent activity of mGluR8a-innervated GABAergic trilaminar cells projecting from the hippocampus to the subiculum. Brain Struct Funct. 2020 Mar;225(2):705-734.

double upperCA3PC = 1.24f; double lowerCA3PC = 0.67f;
double upperCA3BC = 22.0f; double lowerCA3BC = 13.0f;
double upperCA3AAC = 22.0f; double lowerCA3AAC = 7.63f;
double upperCA3BCCCK = 8.0f; double lowerCA3BCCCK = 1.2f;
double upperCA3BisC = 26.0f; double lowerCA3BisC = 15.0f;
double upperCA3OLM = 25.0f; double lowerCA3OLM = 4.0f;
double upperCA3TL = 30.5f; double lowerCA3TL = 15.0f;// 4-19.5Hz
double upperCA3MFA = 8.0f; double lowerCA3MFA = 1.2f; // low firing INs, use BCCCK data

const float targetCA3PCcorr = 0.2f;// baseline: 0.2; low: 0.1; high: 0.8; (0.4 is low enough for 1/10)
const float targetCA3PCBeta = 0.3f;// baseline: 0.3; low: 0.1; high: 0.5
const float targetCA3PCGamma = 0.3f;// baseline: 0.3; low: 0.1; high: 0.5

const float targetCA3PCTheta = 0.2f;// baseline: 0.3; low: 0.1; high: 0.5
const float targetCA3PCTwoHz = 0.2f;// 0baseline: 0.3; low: 0.1; high: 0.5

// ============================================================================
// Correlation + Oscillation (PSD) settings 
// ============================================================================
static constexpr double DV_YMIN_MM         = 0.0;
static constexpr double DV_YMAX_MM         = 10.0;
static constexpr int    N_SLICES           = 50;   // 20 slices for scale 500; 500 for DG(scale 10);try 50 for type3 
static constexpr int    BIN_MS             = 5;     // 5ms bin size = 200Hz, Nyquist = 100Hz, so we can capture up to 100Hz
//static constexpr int    DOWNSAMPLE_RATIO   = 1;    // downsample 100 times of the principal neuron

// --- Real Data PSD Configuration ---
static const std::string TARGET_PSD_PATH = "/home/song/CARLsim/projects/largescalemodel/Real Data Visualization"; // change it to your file location
static const std::string TARGET_PSD_FILE = "target_DGGC_PSD_log_last5sec_singleSeg.txt";// need recompute! wrong!

// Oscillation band (Hz)
static constexpr double THETA_F1 = 4.0;//try 8
static constexpr double THETA_F2 = 8.0;

static constexpr double BETA_F1 = 10.0;//
static constexpr double BETA_F2 = 20.0;

static constexpr double GAMMA_F1 = 21.0;//try 22
static constexpr double GAMMA_F2 = 55.0;//try 55

static constexpr double REF_F1   = 1.0;
static constexpr double REF_F2   = 60.0;

static constexpr double LOW_F1 = 0.0;
static constexpr double LOW_F2 = 2.0;

// Weighting factors for MSE
static constexpr double WEIGHT_LOW_FREQ = 1.0; // Focus on 1-2 Hz
static constexpr double WEIGHT_THETA    = 1.0; // Focus on 7-10 Hz
static constexpr double WEIGHT_GAMMA    = 1.0; // Focus on 22-35 Hz
static constexpr double WEIGHT_DEFAULT  = 1.0;  // Rest of the spectrum

/*
// Type3 (wfa, weak adapting) baselineWts
float baselineWts[] = {
        // EC_LEC (3) 
        0.23, 2.11, 1.02, // 0.393, 2.11, 1.02,
        // EC_MEC (3) 
        0.23, 2.11, 1.02, // 0.393, 2.11, 1.02,
        // DG_GC (6) 
        1.05, 4.1, 1.405, 1.315, 1.02, 1.877, // 2.21, 4.1, 1.405, 1.315, 1.02, 1.877
        // CA3_PC (8) 
        0.00035, 2.8, 1.18, 3.64, 1.48, 5.29, 0.122, 0.134, //CA3PCPC=0.0005 is correct
        // CA3_AAC (1)
        4.24, //2.557
        // CA3_BC (5)
        4.24, 0.947, 0.469, 3.48, 0.582,
        // CA3_BCCCK (6)
        4.24, 1.567, 0.947, 0.469, 3.48, 0.582,
        // CA3_BisC (8)
        4.24, 1.567, 0.947, 0.469, 3.48, 0.582, 0.404, 5.4, //2.557, 1.567, 0.947, 0.469, 3.48, 0.582, 0.404, 5.4
        // CA3_MFA (5)
        4.24, 0.947, 0.469, 3.48, 0.582,
        // CA3_OLM (8)
        4.24, 1.567, 0.947, 0.469, 3.48, 0.582, 0.404, 5.4, 
        // CA3_TL (8)
        4.24, 1.567, 0.947, 0.469, 3.48, 0.582, 0.404, 5.4   
    };
*/


std::map<std::string, float> baselineWts = {
    // EC_LEC (3), borrow: divided by 10; 
    {"LEC_CA3PC",  0.23f},//0.1; 0.23 PSP
    {"LEC_CA3AAC", 0.211f},//0.1; 2.11 borrow PSP
    {"LEC_CA3BC",  0.102f},//0.05; 1.02 borrow PSP
    
    // EC_MEC (3), borrow: divided by 10; 
    {"MEC_CA3PC",  0.23f},//0.1; 0.23 PSP
    {"MEC_CA3AAC", 0.211f},//0.1; 2.11 borrow PSP
    {"MEC_CA3BC",  0.102f},//0.05; 1.02 borrow PSP
    
    // DG_GC (6), borrow: divided by 10; 
    {"DGGC_CA3PC",    1.05f},//0.2; 1.05 borrow PSP
    {"DGGC_CA3AAC",   0.41f},//0.2; 4.1 borrow PSP
    {"DGGC_CA3BC",    0.1405f},//0.07; 1.405 borrow PSP
    {"DGGC_CA3BCCCK", 0.1315f},//0.13; 1.315 borrow PSP
    {"DGGC_CA3BisC",  0.103f},//0.1; 1.03 borrow PSP
    {"DGGC_CA3MFA",   0.1877f},//0.18; 1.877 borrow PSP
    
    // CA3_PC (8), borrow: divided by 10;
    {"CA3PC_CA3PC",    0.0492f},//0.0005 correct; 0.246 PSP; Gene: 0.1%-0.5% (1/1000-1/200) correct; 1%-100% (1/100-1) too large; take 0.1%-100% (1/1000-1/1), inital guess 20% = 0.246/5=0.0492
    {"CA3PC_CA3AAC",   0.28f},//0.14; 2.8 borrow PSP
    {"CA3PC_CA3BC",    0.118f},//0.051; 1.18 borrow PSP
    {"CA3PC_CA3BCCCK", 0.364f},//0.36; 3.64 borrow PSP
    {"CA3PC_CA3BisC",  0.145f},//0.14; 1.45 borrow PSP
    {"CA3PC_CA3MFA",   0.529f},//0.53; 5.29 borrow PSP
    {"CA3PC_CA3OLM",   0.112f},//0.01; 0.112 (CA3PC-SO)
    {"CA3PC_CA3TL",    0.0268f},//0.01; 0.134 borrow PSP, divided by 5
    
    // CA3_AAC (1); borrow: divided by 5
    {"CA3AAC_CA3PC", 0.848f},//0.63; 4.24 borrow PSP, divided by 5 = 0.848
    
    // CA3_BC (5); borrow: divided by 5
    {"CA3BC_CA3PC",    0.848f},//0.63; 4.24 borrow PSP, divided by 5 = 0.848
    {"CA3BC_CA3BC",    0.1894f},//0.24; 0.947 borrow PSP from CA1
    {"CA3BC_CA3BCCCK", 0.0938f},//0.12; 0.469 borrow PSP from CA1
    {"CA3BC_CA3BisC",  0.668f},//0.87; 3.34 borrow PSP from CA1
    {"CA3BC_CA3MFA",   0.1164f},//0.15; 0.582 borrow PSP from CA1
    
    // CA3_BCCCK (6); borrow: divided by 5
    {"CA3BCCCK_CA3PC",    0.848f},//0.63; 4.24 borrow PSP, divided by 5 = 0.848
    {"CA3BCCCK_CA3AAC",   0.3134f},//0.39; 1.567 borrow PSP from CA1
    {"CA3BCCCK_CA3BC",    0.1894f},//0.19; 0.947 borrow PSP from CA1
    {"CA3BCCCK_CA3BCCCK", 0.0938f},//0.094; 0.469 borrow PSP from CA1
    {"CA3BCCCK_CA3BisC",  0.668f},//0.7; 3.34 borrow PSP from CA1
    {"CA3BCCCK_CA3MFA",   0.1164f},//0.11; 0.582 borrow PSP from CA1
    
    // CA3_BisC (8); borrow: divided by 8
    {"CA3BisC_CA3PC",    0.53f},//0.63; 4.24 borrow PSP, divided by 8 = 0.53
    {"CA3BisC_CA3AAC",   0.1959f},//0.19; 1.567 borrow PSP from CA1
    {"CA3BisC_CA3BC",    0.1184f},//0.12; 0.947 borrow PSP from CA1
    {"CA3BisC_CA3BCCCK", 0.0586f},//0.059; 0.469 borrow PSP from CA1
    {"CA3BisC_CA3BisC",  0.4175f},//0.435; 3.34 borrow PSP from CA1
    {"CA3BisC_CA3MFA",   0.073f},//0.073; 0.582 borrow PSP from CA1
    {"CA3BisC_CA3OLM",   0.051f},//0.05; 0.404 borrow PSP from CA1
    {"CA3BisC_CA3TL",    0.675f},//0.675; 5.4 borrow PSP from CA1
   
    // CA3_MFA (5); borrow: divided by 5
    {"CA3MFA_CA3PC",    0.848f},//0.63; 4.24 borrow PSP, divided by 5 = 0.848
    {"CA3MFA_CA3BC",    0.1894f},//0.19; 0.947 borrow PSP from CA1
    {"CA3MFA_CA3BCCCK", 0.0938f},//0.094; 0.469 borrow PSP from CA1
    {"CA3MFA_CA3BisC",  0.668f},//0.7; 3.34 borrow PSP from CA1
    {"CA3MFA_CA3MFA",   0.1164f},//0.11; 0.582 borrow PSP from CA1
    
    // CA3_OLM (8); borrow: divided by 5
    {"CA3OLM_CA3PC",    0.848f},//0.63; 4.24 borrow PSP, divided by 5 = 0.848
    {"CA3OLM_CA3AAC",   0.3134f},//0.39; 1.567 borrow PSP from CA1
    {"CA3OLM_CA3BC",    0.1894f},//0.19; 0.947 borrow PSP from CA1
    {"CA3OLM_CA3BCCCK", 0.0938f},//0.094; 0.469 borrow PSP from CA1
    {"CA3OLM_CA3BisC",  0.668f},//0.7; 3.34 borrow PSP from CA1
    {"CA3OLM_CA3MFA",   0.1164f},//0.11; 0.582 borrow PSP from CA1
    {"CA3OLM_CA3OLM",   0.081f},//0.101; 0.404 borrow PSP from CA1
    {"CA3OLM_CA3TL",    1.08f},//1.7; 5.4 borrow PSP from CA1
    
    // CA3_TL (8); borrow: divided by 8
    {"CA3TL_CA3PC",    0.53f},//0.63; 4.24 borrow PSP, divided by 8 = 0.53
    {"CA3TL_CA3AAC",   0.1959f},//0.19; 1.567 borrow PSP from CA1
    {"CA3TL_CA3BC",    0.1184f},//0.12; 0.947 borrow PSP from CA1
    {"CA3TL_CA3BCCCK", 0.0586f},//0.059; 0.469 borrow PSP from CA1
    {"CA3TL_CA3BisC",  0.4175f},//0.435; 3.34 borrow PSP from CA1
    {"CA3TL_CA3MFA",   0.073f},//0.073; 0.582 borrow PSP from CA1
    {"CA3TL_CA3OLM",   0.051f},//0.05; 0.404 borrow PSP from CA1
    {"CA3TL_CA3TL",    0.675f},//0.675; 5.4 borrow PSP from CA1
};        


int numVertices = (sizeof(baselineWts) / sizeof(baselineWts[0])) + 1;

// Error tolerance and maximal iteration times of optimization
double tolerance = 1.0;// 1%, stop criteria of optimization, low enough; In general, could stop at around 30 (30% percentage error)
int maxIterations = 400;//300
int numThreads = 1;  // Number of parallel runs
int seed = 42; //user defined randseed for both CARLsim and NM optimization


// Helper function for print optimized parameters
void printOptimizedParameters(const std::vector<double>& optimizedParams, const float baselineWts[]) {
    std::cout << "Optimized Scaling Factors: ";
    for (auto& scale : optimizedParams) {
        std::cout << scale << " ";
    }
    std::cout << std::endl;

    std::cout << "Optimized Weights: ";
    for (int i = 0; i < optimizedParams.size(); ++i) {
        std::cout << (baselineWts[i] * optimizedParams[i]) << " ";
    }
    std::cout << std::endl;
}

// Function to append objective values to a file
void logObjectiveValue(double objectiveValue, const std::string& filename = "objective_values.txt") {
    std::ofstream outFile(filename, std::ios::app);
    if (outFile.is_open()) {
        outFile << objectiveValue << "\n";
        outFile.close();
    } else {
        std::cerr << "Unable to open file: " << filename << std::endl;
    }
}

// Helper function to append the first four synaptic weights to a file
void logSynapticWeights(const std::vector<double>& params, const float baselineWts[], const std::string& filename = "synaptic_weights.txt") {
    std::ofstream outFile(filename, std::ios::app);
    if (outFile.is_open()) {
        for (int i = 0; i < 4; ++i) {// only take the first 4 synaptic weight for demonstration
            outFile << (params[i] * baselineWts[i]) << " ";
        }
        outFile << "\n";
        outFile.close();
    } else {
        std::cerr << "Unable to open file: " << filename << std::endl;
    }
}

// Logs iteration, then all entries of vector1, then all entries of vector2
void logFRAndError(
    int iteration,
    const std::vector<double>& meanFR,
    const std::vector<double>& errorPower,
    const std::string& filename)
{
    std::ofstream outFile(filename, std::ios::app);
    if (!outFile.is_open()) {
        std::cerr << "Unable to open file: " << filename << std::endl;
        return;
    }
    // Write iteration index
    outFile << iteration;

    // Write the mean firing rates
    for (double val : meanFR) {
        outFile << " " << val;
    }
    // Write the error powers
    for (double val : errorPower) {
        outFile << " " << val;
    }
    outFile << "\n";

    outFile.close();
}


// Helper function that tries to read a dataset. If it doesn’t exist, returns an empty vector.
std::vector<int> tryReadVector(File& file, const std::string& datasetName) {
    std::vector<int> con_data;
    try {
        file.getDataSet(datasetName).read(con_data);
    } catch (HighFive::Exception& e) {
        // If dataset doesn’t exist or can’t be read, return empty
        con_data.clear();
    }
    return con_data;
}

// Helper function: Save vertices to a CSV file
void saveVerticesToCSV(const std::vector<std::vector<double>>& vertices, const std::string &filename) {
    std::ofstream outFile(filename);
    if (!outFile.is_open()) {
        std::cerr << "Unable to open file " << filename << " for writing." << std::endl;
        return;
    }
    for (const auto &vertex : vertices) {
        for (size_t i = 0; i < vertex.size(); ++i) {
            outFile << vertex[i];
            if (i != vertex.size() - 1)
                outFile << ",";
        }
        outFile << "\n";
    }
    outFile.close();
}



// custom class for loading connectivity from hdf5 file
#include <algorithm> // for std::count, std::find
std::vector<float> locs_x_MEC,    locs_y_MEC;
std::vector<float> locs_x_LEC,    locs_y_LEC;
std::vector<float> locs_x_DGGC,   locs_y_DGGC;
std::vector<float> locs_x_CA3PC,   locs_y_CA3PC;
std::vector<float> locs_x_CA3AAC, locs_y_CA3AAC;
std::vector<float> locs_x_CA3BC,   locs_y_CA3BC;
std::vector<float> locs_x_CA3BCCCK, locs_y_CA3BCCCK;
std::vector<float> locs_x_CA3BisC, locs_y_CA3BisC;
std::vector<float> locs_x_CA3MFA,  locs_y_CA3MFA;
std::vector<float> locs_x_CA3OLM, locs_y_CA3OLM;
std::vector<float> locs_x_CA3TL,  locs_y_CA3TL;

class MyConnection : public ConnectionGenerator {
public:
    MyConnection() {}
    ~MyConnection() {}

    void connect(CARLsim* sim, int srcGrp, int i, int destGrp, int j, float& weight, float& maxWt, float& delay, bool& connected) {
        // Group names
        std::string name_src  = sim->getGroupName(srcGrp);
        std::string name_dest = sim->getGroupName(destGrp);

        // Global IDs
        int ID_pre  = i + map_IDoffset[name_src];
        int ID_post = j + map_IDoffset[name_dest];

        // Fan-out list for this post neuron from this source group
        auto& fanout = map_bigcon[name_src][name_dest][ID_pre];  // reduant: connected = (std::find(fanout.begin(), fanout.end(), ID_post) != fanout.end());
        // Example: if pre neuron 5 connects twice to post neuron 0, then fanout[0] = { 5, 5, 7, 8 };
        connected = true;// All iterated connections are true but need to set synaptic weight

        float w_0 = map_weight[name_src][name_dest]; // Don't need to count repeats for divergence
        float base_w = w_0;

        if (name_dest == "CA3_PC") { // IDs_c is global ID
            int post_gid = map_IDoffset["CA3_PC"] + j;   // global CA3_PC id
            const bool postIsC_c = (std::find(IDs_c.begin(), IDs_c.end(), post_gid) != IDs_c.end());

            if (postIsC_c) {
                if (name_src == "CA3_PC")                                base_w = w_0;         // unchanged
                else if (name_src == "EC_MEC" || name_src == "EC_LEC")   base_w = w_0 * 1.0f;  // unchanged
                else if (name_src == "DG_GC")                            base_w = w_0 * 1.8f;  // stronger DG→CA3c,1.8
                else                                                     base_w = w_0 * 0.8f;  // inhibitory to CA3c slightly down,0.8
            }
            // else: CA3_PC a/b → keep base_w = w_0; 
        }

        weight = base_w;  // don't need to count repeat
       
       //maxWt = 2.0f;
       //delay  = 1.0f; // fixed delay
        
        // ##############################################################
        // ## Delay: directly from HDF5 soma coordinates (in mm) — safe
        // ##############################################################
        
        // Check missing offset
        auto getCoords = [&](const std::string& g, int gid)->std::pair<float,float> {
             static int nan_dbg = 0;                // only report a few times to avoid spam
             auto it = map_IDoffset.find(g);
             if (it == map_IDoffset.end()) {
                 if (nan_dbg < 20) {
                     std::cout << "[COORDS] MISSING OFFSET for group=" << g << " (gid=" << gid << ")" << std::endl;
                     nan_dbg++;
                 }
                 return {NAN, NAN};
             }

         int local_id = gid - it->second;

         // 'Out of Bound, OOB' check
         auto safe = [&](const std::vector<float>& xs, const std::vector<float>& ys) {
             if (local_id >= 0 && local_id < (int)xs.size() && local_id < (int)ys.size())
                 return std::make_pair(xs[local_id], ys[local_id]);
             if (nan_dbg < 20) {
                 std::cout << "[COORDS] OOB for group=" << g
                           << " gid=" << gid << " offset=" << it->second
                           << " local_id=" << local_id
                           << " xs.size()=" << xs.size()
                           << " ys.size()=" << ys.size() << std::endl;
                 nan_dbg++;
             }
             return std::make_pair(NAN, NAN);
         };

         if (g == "EC_MEC") return safe(locs_x_MEC, locs_y_MEC);
         else if (g == "EC_LEC") return safe(locs_x_LEC, locs_y_LEC);
         else if (g == "DG_GC") return safe(locs_x_DGGC, locs_y_DGGC);
         else if (g == "CA3_PC") return safe(locs_x_CA3PC, locs_y_CA3PC);
         else if (g == "CA3_AAC") return safe(locs_x_CA3AAC, locs_y_CA3AAC);
         else if (g == "CA3_BC") return safe(locs_x_CA3BC, locs_y_CA3BC);
         else if (g == "CA3_BCCCK") return safe(locs_x_CA3BCCCK, locs_y_CA3BCCCK);
         else if (g == "CA3_BisC") return safe(locs_x_CA3BisC, locs_y_CA3BisC);
         else if (g == "CA3_MFA") return safe(locs_x_CA3MFA, locs_y_CA3MFA);
         else if (g == "CA3_OLM") return safe(locs_x_CA3OLM, locs_y_CA3OLM);
         else if (g == "CA3_TL") return safe(locs_x_CA3TL, locs_y_CA3TL);
  
         if (nan_dbg < 20) {
             std::cout << "[COORDS] UNKNOWN GROUP=" << g << " (gid=" << gid << ")" << std::endl;
             nan_dbg++;
         }
         return {NAN, NAN};
       };

        auto preXY  = getCoords(name_src,  ID_pre);// use global ID to calculate distance
        auto postXY = getCoords(name_dest, ID_post);// use global ID to calculate distance

        float x_pre_mm  = preXY.first,  y_pre_mm  = preXY.second;
        float x_post_mm = postXY.first, y_post_mm = postXY.second;
        
        float velocity = 0.13f;  // default velocity for INs

        if (name_src == "EC_MEC") {velocity = 0.32f;} // MEC_SC(layer 2) velocity
        else if (name_src == "EC_LEC") {velocity = 1.36f;} // LEC_SC(layer 2) velocity
        else if (name_src == "DG_GC") {velocity = 0.27f;} // DG_GC mossy fiber velocity
        else if (name_src == "CA3_PC") {velocity = 0.39f;}// CA3_PC associational velocity
        
        float dx=0.0f, dy=0.0f, dist_mm=0.0f;
        if (std::isfinite(x_pre_mm) && std::isfinite(y_pre_mm) &&
            std::isfinite(x_post_mm) && std::isfinite(y_post_mm)) {
            dx = x_pre_mm - x_post_mm;
            dy = y_pre_mm - y_post_mm;
            dist_mm = std::sqrt(dx*dx + dy*dy);
            delay = dist_mm / velocity;
        } else {
            delay = 1.0f;
        }
        
        // -------------------------------
        // Extra jitter for REPEAT fanout:
        // if this pre→post pair appears >1 times in fanout, add random (0,1] ms
        // -------------------------------
        {
            int repeats = std::count(fanout.begin(), fanout.end(), ID_post);
            if (repeats > 1) {
                // thread-local RNG for OpenMP safety
                static thread_local std::mt19937 rng(std::random_device{}());
                std::uniform_real_distribution<float> U01(0.0f, 1.0f); // [0,1)
                float jitter_ms = 1.0f - U01(rng); // (0,1]
                delay += jitter_ms;
            }
        }

         //  Debug: print only first 10 valid connections

        static int conn_count = 0;
        if (conn_count < 10) {
            std::cout << "Conn " << (conn_count+1)
                      << " | src=" << name_src << " GID_pre=" << ID_pre
                      << " | dst=" << name_dest << " GID_post=" << ID_post
                      << " | pre=(" << x_pre_mm << "," << y_pre_mm << ")"
                      << " post=("<< x_post_mm << "," << y_post_mm << ")"
                      << " | dist_mm=" << dist_mm
                      << " | velocity=" << velocity
                      << " | delay_ms=" << delay
                 << std::endl;
            conn_count++;
           }
        }
};

//-------------------------------------------------------------------------------------------
//Defined these flags outside outside 'class', such that 'objectiveFunction' to record firing rate and objective values 
//-------------------------------------------------------------------------------------------

struct NMEvalRecord {
    std::vector<double> params;

    double total = std::numeric_limits<double>::infinity();

    std::vector<double> means;
    std::vector<double> frErrors;

    double corrMeanAbs = 0.0;
    double corrError   = 0.0;

    double thetaRatio  = 0.0;
    double thetaError  = 0.0;

    double betaRatio   = 0.0;
    double betaError   = 0.0;

    double gammaRatio  = 0.0;
    double gammaError  = 0.0;
};

static std::vector<NMEvalRecord> g_nmEvalCache;

static void truncateLogFile(const std::string& filename) {
    std::ofstream out(filename, std::ios::trunc);
}

// ============================================================================
// NM logging filename configuration
// Change only these three variables when switching region / scale / condition.
// ============================================================================

static const std::string NM_LOG_REGION = "CA3";       // "DG", "CA3", or "CA1"
static const int         NM_LOG_SCALE  = 10;        // 10 or 500
static const std::string NM_LOG_TAG    = ""; // Use "" if no extra condition tag is needed.


static std::string nmLogSuffix() {
    return NM_LOG_TAG.empty() ? "" : "_" + NM_LOG_TAG;
}

static std::string nmScaleLabel() {
    return "scale" + std::to_string(NM_LOG_SCALE);
}

static std::string nmOutputFile() {
    return "nelder_mead_output(" + NM_LOG_REGION + "," + nmScaleLabel() + ")" + nmLogSuffix() + ".txt";
}

static std::string nmFRFile() {
    return NM_LOG_REGION + "_FR_and_Error(" + nmScaleLabel() + ")" + nmLogSuffix() + ".txt";
}

static std::string nmCorrFile() {
    return NM_LOG_REGION + "_Corr_and_Error(" + nmScaleLabel() + ")" + nmLogSuffix() + ".txt";
}

static std::string nmBetaFile() {
    return NM_LOG_REGION + "_betaR_and_Error(" + nmScaleLabel() + ")" + nmLogSuffix() + ".txt";
}

static std::string nmGammaFile() {
    return NM_LOG_REGION + "_gammaR_and_Error(" + nmScaleLabel() + ")" + nmLogSuffix() + ".txt";
}

void resetNMBestSoFarCache() {
    g_nmEvalCache.clear();

    truncateLogFile(nmOutputFile());
    truncateLogFile(nmFRFile());
    truncateLogFile(nmCorrFile());
    truncateLogFile(nmBetaFile());
    truncateLogFile(nmGammaFile());
}

static void cacheNMEvaluation(
    const std::vector<double>& params,
    double total,
    const std::vector<double>& means,
    const std::vector<double>& frErrors,
    double corrMeanAbs,
    double corrError,
    double thetaRatio,
    double thetaError,
    double betaRatio,
    double betaError,
    double gammaRatio,
    double gammaError)
{
    NMEvalRecord rec;
    rec.params      = params;
    rec.total       = total;
    rec.means       = means;
    rec.frErrors    = frErrors;
    rec.corrMeanAbs = corrMeanAbs;
    rec.corrError   = corrError;
    rec.thetaRatio  = thetaRatio;
    rec.thetaError  = thetaError;
    rec.betaRatio   = betaRatio;
    rec.betaError   = betaError;
    rec.gammaRatio  = gammaRatio;
    rec.gammaError  = gammaError;

    g_nmEvalCache.push_back(std::move(rec));
}

static double maxAbsParamDiff(
    const std::vector<double>& a,
    const std::vector<double>& b)
{
    if (a.size() != b.size()) {
        return std::numeric_limits<double>::infinity();
    }

    double maxDiff = 0.0;
    for (size_t i = 0; i < a.size(); ++i) {
        maxDiff = std::max(maxDiff, std::abs(a[i] - b[i]));
    }
    return maxDiff;
}

static const NMEvalRecord* findCachedNMEvaluation(
    const std::vector<double>& params,
    double total)
{
    constexpr double kParamTol = 1e-8;
    constexpr double kTotalAbsTol = 1e-7;

    const NMEvalRecord* bestParamMatch = nullptr;
    double bestTotalDiff = std::numeric_limits<double>::infinity();

    for (const auto& rec : g_nmEvalCache) {
        const double paramDiff = maxAbsParamDiff(rec.params, params);
        if (paramDiff > kParamTol) {
            continue;
        }

        const double totalDiff = std::abs(rec.total - total);
        if (totalDiff < bestTotalDiff) {
            bestTotalDiff = totalDiff;
            bestParamMatch = &rec;
        }
    }

    if (bestParamMatch != nullptr) {
        const double totalTol = std::max(kTotalAbsTol, 1e-9 * std::max(1.0, std::abs(total)));
        if (bestTotalDiff > totalTol) {
            std::cerr << "[WARN] Found matching NM params, but cached total differs from NM runningBest: "
                      << "cached=" << bestParamMatch->total
                      << ", runningBest=" << total
                      << ", diff=" << bestTotalDiff << std::endl;
        }
    }

    return bestParamMatch;
}

static void appendNMBestSoFarTrajectory(
    int iteration,
    const std::vector<double>& params,
    double bestTotal,
    const std::string& filename)
{
    std::ofstream out(filename, std::ios::app);
    if (!out.is_open()) {
        std::cerr << "Unable to open file: " << filename << std::endl;
        return;
    }

    //out << std::setprecision(17);// without this line, C++ defaults to about 6 significant digits, should be enough
    
    out << iteration << ", " << bestTotal;
    for (double p : params) {
        out << ", " << p;
    }
    out << "\n";
}

//---------------------------------------------------
// log initial n+1 vertices
//---------------------------------------------------
void logNMInitialVertexFromCpp(
    int iteration,
    const std::vector<double>& params,
    double total)
{
    const NMEvalRecord* rec = findCachedNMEvaluation(params, total);
    if (rec == nullptr) {
        std::cerr << "[ERROR] Cannot log NM initial vertex at iteration "
                  << iteration
                  << ": no cached evaluation matches this initial vertex."
                  << std::endl;
        return;
    }

    appendNMBestSoFarTrajectory(
        iteration,
        params,
        total,
        nmOutputFile()
    );

    logFRAndError(iteration, rec->means, rec->frErrors, nmFRFile());
    logFRAndError(iteration, std::vector<double>{rec->corrMeanAbs}, std::vector<double>{rec->corrError}, nmCorrFile());
    logFRAndError(iteration, std::vector<double>{rec->betaRatio}, std::vector<double>{rec->betaError}, nmBetaFile());
    logFRAndError(iteration, std::vector<double>{rec->gammaRatio}, std::vector<double>{rec->gammaError}, nmGammaFile());

    const double frMeanError =
        rec->frErrors.empty()
            ? std::numeric_limits<double>::quiet_NaN()
            : std::accumulate(rec->frErrors.begin(), rec->frErrors.end(), 0.0)
                  / static_cast<double>(rec->frErrors.size());

    const double oscError = rec->betaError + rec->gammaError;

    std::cout << "\n[NM INIT LOG] Iteration " << iteration
              << " initial vertex total error = " << total
              //<< " = 4*FRmean(" << frMeanError << ")"
              << " = FRmean(" << frMeanError << ")"
              << " + Corr(" << rec->corrError << ")"
              << " + Osc(" << oscError << ")"
              << " [Beta(" << rec->betaError
              << ") + Gamma(" << rec->gammaError << ")]"
              << std::endl;
}

//---------------------------------------------------
// log best-so-far solution after iteration 2
//---------------------------------------------------
void logNMBestSoFarFromCpp(
    int iteration,
    const std::vector<double>& params,
    double bestTotal)
{
    const NMEvalRecord* rec = findCachedNMEvaluation(params, bestTotal);
    if (rec == nullptr) {
        std::cerr << "[ERROR] Cannot log NM best-so-far at iteration "
                  << iteration
                  << ": no cached evaluation matches the selected NM best point."
                  << std::endl;
        return;
    }

    appendNMBestSoFarTrajectory(iteration,params,bestTotal,nmOutputFile());

    logFRAndError(iteration, rec->means, rec->frErrors, nmFRFile());
    logFRAndError(iteration, std::vector<double>{rec->corrMeanAbs}, std::vector<double>{rec->corrError}, nmCorrFile());
    logFRAndError(iteration, std::vector<double>{rec->betaRatio}, std::vector<double>{rec->betaError}, nmBetaFile());
    //logFRAndError(iteration, std::vector<double>{rec->gammaRatio}, std::vector<double>{rec->gammaError}, nmGammaFile());

    const double frMeanError =
        rec->frErrors.empty()
            ? std::numeric_limits<double>::quiet_NaN()
            : std::accumulate(rec->frErrors.begin(), rec->frErrors.end(), 0.0)
                  / static_cast<double>(rec->frErrors.size());

    //const double oscError = rec->betaError + rec->gammaError;
    const double oscError = rec->betaError;

    std::cout << "\n[NM BEST LOG] Iteration " << iteration
              << " Current Best total error = " << bestTotal
              //<< " = 4*FRmean(" << frMeanError << ")"
              << " = FRmean(" << frMeanError << ")"
              << " + Corr(" << rec->corrError << ")"
              << " + Osc(" << oscError << ")"
              << " [Beta(" << rec->betaError
              //<< ") + Gamma(" << rec->gammaError << ")]"
              << std::endl;
}

// Custom class for Nelder-Mead optimization
class TuneParametersNM { 
public:
    TuneParametersNM() : sim("CA3_NMopt", GPU_MODE, USER, numGPUs, seed),
    sgfLEC("results/spk_EC_LEC.dat"), // use corresponding LEC from DG simulation, either both 1/10, 1/100 or 1/500
    sgfMEC("results/spk_EC_MEC.dat"), // use corresponding MEC from DG simulation, either both 1/10, 1/100 or 1/500
    sgfDGGC("results/spk_DG_GC.dat")  // use corresponding GC from DG simulation , either both 1/10, 1/100 or 1/500
    //sgfDGGC("results/spk_DG_GC_correct_NMSE.dat")  

    {  
        setupNetwork();
    }

    ~TuneParametersNM() {
        // Cleanup if necessary
    }
    
    void measureFRs(const std::vector<double>& params, bool publishEI = true, bool reset = true);// declare 'measure firing rate' function
    
    // DEBUG //
    double getLastCalculatedMSE() const { return lastCalculatedMSE; }
    double getLastTotalError()    const { return lastTotalError; }
   // DEBUG END//

    void setupNetwork() {
        
    // Obtain CA3 SNN number from H5 file
    #include "../getCA3number.h"
	
    // instantiate neuron types
	int EC_LEC = sim.createSpikeGeneratorGroup("EC_LEC", num_EC_LEC, EXCITATORY_NEURON);
	int EC_MEC = sim.createSpikeGeneratorGroup("EC_MEC", num_EC_MEC, EXCITATORY_NEURON);
	int DG_GC = sim.createSpikeGeneratorGroup("DG_GC", num_DG_GC, EXCITATORY_NEURON);
		
	int CA3_PC = sim.createGroup("CA3_PC", num_CA3_PC, EXCITATORY_NEURON);
	int CA3_AAC = sim.createGroup("CA3_AAC", num_CA3_AAC, INHIBITORY_NEURON);
	int CA3_BC = sim.createGroup("CA3_BC", num_CA3_BC, INHIBITORY_NEURON);
    int CA3_BCCCK = sim.createGroup("CA3_BCCCK", num_CA3_BCCCK, INHIBITORY_NEURON);
    int CA3_BisC = sim.createGroup("CA3_BisC", num_CA3_BisC, INHIBITORY_NEURON);
    int CA3_MFA = sim.createGroup("CA3_MFA", num_CA3_MFA, INHIBITORY_NEURON);
	int CA3_OLM = sim.createGroup("CA3_OLM", num_CA3_OLM, INHIBITORY_NEURON);
	int CA3_TL = sim.createGroup("CA3_TL", num_CA3_TL, INHIBITORY_NEURON);
	
	sim.setSpikeGenerator(EC_LEC, &sgfLEC);   // fixed LEC.dat spikes
    sim.setSpikeGenerator(EC_MEC, &sgfMEC);   // fixed MEC.dat spikes
    sim.setSpikeGenerator(DG_GC, &sgfDGGC);   // fixed DGGC.dat spikes
    
    std::cout << "Number of EC_MEC: " << num_EC_MEC << std::endl;//always 66000
	std::cout << "Number of EC_LEC: " << num_EC_LEC << std::endl;
	std::cout << "Number of DG_GC: " << num_DG_GC << std::endl;
	std::cout << "Number of CA3_PC: " << num_CA3_PC << std::endl;
	std::cout << "Number of CA3_AAC: " << num_CA3_AAC << std::endl;
	std::cout << "Number of CA3_BC: " << num_CA3_BC << std::endl;
    std::cout << "Number of CA3_BCCCK: " << num_CA3_BCCCK << std::endl;
    std::cout << "Number of CA3_Bistratified: " << num_CA3_BisC << std::endl;
    std::cout << "Number of CA3_OLM: " << num_CA3_OLM << std::endl;  
    std::cout << "Number of CA3_TL: "<< num_CA3_TL << std::endl;
    std::cout << "Number of CA3_MFA: " << num_CA3_MFA << std::endl;
    
    //-----------------------------------------------------------------------------------------------------
	// Set conductance in group level (use the one has largest num AvgPresynapse to replace)
	//-----------------------------------------------------------------------------------------------------
	
	//sim.setConductances(true);// COBA, CARLsim default tao must be greater than 1, and tao_slow > tao_fast
	
    sim.setConductances(CA3_PC, 28.91, 0, 42.08, 7.23, 0, 148.95); //wfa:type3, ok(CA3PC-CA3PC)
	//sim.setConductances(CA3_PC, 40.937, 0, 68.245, 21.46, 0, 214.436); //sfa:PCc,ok(CA3PC-CA3PC),TSWB.SLN

    sim.setConductances(CA3_AAC, 7.62, 0, 29.78, 25.57, 0, 233.33); //modify,ok(CA3PC-CA3AAC) 

    sim.setConductances(CA3_BC, 10.06, 0, 35.3, 33.3, 0, 268.89); //ok(CA3PC-CA3BC)
    
    sim.setConductances(CA3_BCCCK, 1.0, 0, 14.83, 28.49, 0, 246.76); //ok(CA3PC-CA3BCCCK,but can't constraint CA3PC-CA3BCCCK)

    sim.setConductances(CA3_BisC, 3.85, 0, 21.28, 1.0, 0, 120.3); //modify,ok(CA3PC-CA3BisC)
    
    sim.setConductances(CA3_MFA, 1.0, 0, 14.83, 26.516, 0, 237.675); //ok(CA3PC-CA3MFA, but can't constraint CA3PC-CA3MFA)

    sim.setConductances(CA3_OLM, 44.62, 0, 113.4, 55.42, 0, 370.65); //ok(CA3PC-CA3OLM)
   
    sim.setConductances(CA3_TL, 16.879, 0, 50.717, 1.0, 0, 120.3); //modified CA1TL(type2),ok(CA3PC-CA3TL)\
    
    
    //sim.setConductances(CA3_PC, 29.3, 0, 34.082, 7.347, 0, 149.498); //wfa:type1, ok(EC-CA3PC)
	//sim.setConductances(CA3_PC, 94.97, 0, 227.21, 7.347, 0, 149.498); //wfa:type1, ok(DGGC-CA3PC)
	//sim.setConductances(CA3_PC, 24.058, 0, 31.065, 7.347, 0, 149.498); //wfa:type1, ok(CA3PC-CA3PC)
	
	
	//sim.setConductances(CA3_PC, 71.677, 0, 116.18, 42.718, 0, 312.203); //burst:type4, ok(EC-CA3PC)
    //sim.setConductances(CA3_PC, 3900.0, 0, 7922.0, 42.718, 0, 312.203);  //burst:type4, ok(DGGC-CA3PC)
	//sim.setConductances(CA3_PC, 61.585, 0, 107.46, 42.718, 0, 312.203);  //burst:type4, ok(CA3PC-CA3PC)
	
	//sim.setConductances(CA3_PC, 36.188, 0, 42.08, 7.23, 0, 148.95); //wfa:type3, ok(EC-CA3PC)
    //sim.setConductances(CA3_PC, 293.88, 0, 676.74, 7.23, 0, 148.95); //wfa:type3, ok(DGGC-CA3PC)
	//sim.setConductances(CA3_PC, 28.91, 0, 42.08, 7.23, 0, 148.95); //wfa:type3, ok(CA3PC-CA3PC)
	
	//sim.setConductances(CA3_PC, 27.03, 0, 32.36, 4.7, 0, 137.4); //wfa,type2, ok(EC-CA3PC)
    //sim.setConductances(CA3_PC, 124.43, 0, 293.78, 4.7, 0, 137.4); //wfa,type2, ok(DGGC-CA3PC)
	//sim.setConductances(CA3_PC, 21.48, 0, 29.03, 4.7, 0, 137.4); //wfa,type2, ok(CA3PC-CA3PC)
	
    //sim.setConductances(CA3_PC, 68.624, 0, 127.81, 52.603, 0, 357.672); //type6
	
	//-----------------------------------------------------------------------------------------------------
    // set-up network parameters(C,k,Vr,Vt,a,b,Vpeak,Vmin,d)
    //-----------------------------------------------------------------------------------------------------
    //sim.setNeuronParameters(CA3_PC, 30.0, 0.0, 1.61, 0.0, -60.49, 0.0, -33.22, 0.0, 0.019, 0.0, 11.16, 0.0, 37.51, 0.0, -39.75, 0.0, 26.0, 0.0);//burst: type5 PSWB bursting
	//sim.setNeuronParameters(CA3_PC, 244.0, 0.0, 3.01, 0.0, -62.29, 0.0, -47.29, 0.0, 0.002, 0.0, 19.36, 0.0, 17.43, 0.0, -47.37, 0.0, 104.0, 0.0);//sfa:CA3_PCc, modify vt=-47.29, TSWB.SLN
    sim.setNeuronParameters(CA3_PC, 382.0, 0.0, 0.98, 0.0, -58.63, 0.0, -42.74, 0.0, 0.008, 0.0, 12.49, 0.0, 38.55, 0.0, -34.52, 0.0, 138.0, 0.0);//wfa: type3,ASP
    
    //sim.setNeuronParameters(CA3_PC, 87.0, 0.0, 2.5, 0.0, -60.52, 0.0, -40.38, 0.0, 0.019, 0.0, 23.05, 0.0, 37.06, 0.0, -53.63, 0.0, 61.0, 0.0);//burst:modify type4 TSWB.SLN (a,vr,vt)	
    //sim.setNeuronParameters(CA3_PC, 297.0, 0.0, 0.54, 0.0, -60.53, 0.0, -39.23, 0.0, 0.004, 0.0, 5.21, 0.0, 38.02, 0.0, -36.52, 0.0, 48.0, 0.0);//wfa: type2 ASP, modify Vt=-39.23
        
	sim.setNeuronParameters(CA3_BC, 45.0, 0.0, 1.0, 0.0, -57.51, 0.0, -23.38, 0.0, 0.004, 0.0, 9.26, 0.0, 18.45, 0.0, -47.56, 0.0, -6.0, 0.0);
	
	sim.setNeuronParameters(CA3_AAC, 165.0, 0.0, 3.96, 0.0, -57.1, 0.0, -44.5, 0.0, 0.005, 0.0, 8.68, 0.0, 27.8, 0.0, -73.97, 0.0, 15.0, 0.0);// modify Vt from -51.72 to -44.5
	
	sim.setNeuronParameters(CA3_BCCCK, 135.0, 0.0, 0.58, 0.0, -59.0, 0.0, -39.4, 0.0, 0.006, 0.0, -1.24, 0.0, 18.27, 0.0, -42.77, 0.0, 54.0, 0.0);// CA3 BCCCK
	
	sim.setNeuronParameters(CA3_BisC, 112.0, 0.0, 1.2, 0.0, -64.67, 0.0, -47.67, 0.0, 0.008,0.0, 16.4, 0.0, 3.83, 0.0, -50.2, 0.0, 19.0, 0.0);// CA3 BisC, use modified CA1 BisC(type1),Vth,Vpeak and patterns correct
	
	sim.setNeuronParameters(CA3_MFA, 185.0, 0.0, 0.55, 0.0, -59.41, 0.0, -36.59, 0.0, 0.003, 0.0, 3.69, 0.0, 9.99, 0.0, -43.55, 0.0, 5.0, 0.0);
	//sim.setNeuronParameters(CA3_MFA, 209.0, 0.0, 1.38, 0.0, -57.08, 0.0, -39.1, 0.0, 0.008, 0.0, 12.93, 0.0, 16.31, 0.0, -40.68, 0.0, 0.0, 0.0);//MFA_ORDEN
	
	sim.setNeuronParameters(CA3_OLM, 65.0, 0.0, 0.51, 0.0, -60.04, 0.0, -30.87, 0.0, 0.01, 0.0, 2.39, 0.0, 19.77, 0.0, -52.81, 0.0, 6.0, 0.0);
	
	sim.setNeuronParameters(CA3_TL, 205.0, 0.0, 0.52, 0.0, -64.64, 0.0, -52.64, 0.0, 0.002, 0.0, 1.24, 0.0, 0.17, 0.0, -60.62, 0.0, -19.0, 0.0);//modfified CA1 TL(type2) vth=-52.64, b=1.24
	//CA3 TL parameters are wrong
	
	// generate connection
    #include "../loadConnectivityCA3_opt_div.h"
    
    // Set userconn after loading the connectivity
    sim.setUserConnectivity(map_bigcon);

    sim.setIntegrationMethod(RUNGE_KUTTA4, 10);
    
    sim.setupNetwork();
    	
    // set Poisson generators
    /*
    PoissonRate* const poissRate_EC_MEC = new PoissonRate(num_EC_MEC);
    poissRate_EC_MEC->setRates(2.1f);  // Set firing rate
    sim.setSpikeRate(EC_MEC, poissRate_EC_MEC);  

    PoissonRate* const poissRate_EC_LEC = new PoissonRate(num_EC_LEC);
    poissRate_EC_LEC->setRates(2.1f);  // Set firing rate
    sim.setSpikeRate(EC_LEC, poissRate_EC_LEC);  
    
    PoissonRate* const poissRate_DG_GC = new PoissonRate(num_DG_GC);
    poissRate_DG_GC->setRates(0.66f);  // Set firing rate
    sim.setSpikeRate(DG_GC, poissRate_DG_GC);
    */
   
    spikeMonMEC = sim.setSpikeMonitor(EC_MEC, "NULL");
    spikeMonLEC = sim.setSpikeMonitor(EC_LEC,"NULL");
	spikeMonGC = sim.setSpikeMonitor(DG_GC, "NULL");
	
    spikeMonCA3PC = sim.setSpikeMonitor(CA3_PC, "NULL");
    spikeMonCA3AAC = sim.setSpikeMonitor(CA3_AAC,"NULL");
	spikeMonCA3BC = sim.setSpikeMonitor(CA3_BC, "NULL");
	spikeMonCA3BCCCK = sim.setSpikeMonitor(CA3_BCCCK, "NULL");
	spikeMonCA3BisC = sim.setSpikeMonitor(CA3_BisC, "NULL");
	spikeMonCA3MFA = sim.setSpikeMonitor(CA3_MFA,"NULL");
	spikeMonCA3OLM = sim.setSpikeMonitor(CA3_OLM, "NULL");
	spikeMonCA3TL = sim.setSpikeMonitor(CA3_TL,"NULL");
	
   }

    //-----------------------------------------------------------------
    // Setup Network END
    //-----------------------------------------------------------------
    
    
    // ---------------------------------------------------------------------
    // Load real data of PSD
    // --------------------------------------------------------------------
    std::vector<double> targetPSD; 

    void loadTargetPSD(const std::string& filename) {
        targetPSD.clear();
        std::ifstream file(filename);
        if (!file.is_open()) {
            std::cerr << "[ERROR] Could not open target PSD file: " << filename << std::endl;
            return;
        }
        double val;
        while (file >> val) targetPSD.push_back(val);
        std::cout << "[INIT] Loaded target PSD with " << targetPSD.size() << " bins." << std::endl;
    }

    
    //-----------------------------------------------------------------
    // ObjectiveFunction
    //-----------------------------------------------------------------
    
    double objectiveFunction(const std::vector<double>& params, 
                             bool output = true, 
                             std::vector<std::string>* logPtr = nullptr
                             ) {
       
       static int iterationCount = 0;
       iterationCount++;
      
       measureFRs(params, /*publishEI=*/true, /*reset=*/true);// measure mean firing rate
        
       // Use per-neuron loss
       double perCA3PC = perNeuronPercentError(CA3PCFRs, targetMeanCA3PC);
       double perCA3AAC = perNeuronPercentError(CA3AACFRs, targetMeanCA3AAC);
       double perCA3BC = perNeuronPercentError(CA3BCFRs, targetMeanCA3BC);
       double perCA3BCCCK = perNeuronPercentError(CA3BCCCKFRs, targetMeanCA3BCCCK);
       double perCA3BisC = perNeuronPercentError(CA3BisCFRs, targetMeanCA3BisC);
       double perCA3MFA = perNeuronPercentError(CA3MFAFRs, targetMeanCA3MFA);
       double perCA3OLM = perNeuronPercentError(CA3OLMFRs, targetMeanCA3OLM);
       double perCA3TL = perNeuronPercentError(CA3TLFRs, targetMeanCA3TL);
       
       // -----------------------------------------------------------------------
       // Add y-axis slice correlation to the objective 
       // -----------------------------------------------------------------------
       
       //const int N_SLICES = 20;   // 20 slices
       
       int T0_MS = 0, T1_MS = 0;

       // Get the spike times for CA3PC
       const auto spikes2D = spikeMonCA3PC->getSpikeVector2D();
       
       // DEBUG
       if (false) {  // change to true to debug once
         int printed = 0;
        for (int n = 0; n < (int)spikes2D.size() && printed < 5; ++n) {
             for (int t : spikes2D[n]) {
                 std::cout << "[CHK] t=" << t
                          << " nid=" << n
                           << " y=" << locs_y_DGGC[n]
                           << " window=[" << T0_MS << "," << T1_MS << ")\n";
                 if (++printed >= 5) break;
             }
         }
     }
     //DEBUG END

       // Determine whether timestamps are relative (0–recordLen) or absolute
       bool isRelative = false;
       for (int n = 0; n < (int)spikes2D.size(); ++n) {
           if (!spikes2D[n].empty()) {
               int last_t = spikes2D[n].back();
               if (last_t <= spikeMonCA3PC->getRecordingTotalTime()) isRelative = true;
               break;
           }
       }

       // If relative → times are 0–10000 ms for a 10 s recording
       if (isRelative) {
           int recLen = spikeMonCA3PC->getRecordingTotalTime();
           T1_MS = recLen;
           T0_MS = std::max(0, recLen - 10000);   // last 5 s: 
       }
       // If absolute → times increase with sim time (e.g., 110000–120000)
       else {
           T1_MS = spikeMonCA3PC->getRecordingStopTime();
           T0_MS = std::max<long>(spikeMonCA3PC->getRecordingLastStartTime(), T1_MS - 10000); // last 5 s: 
       }
      
       int T1_sec = T1_MS / 1000; int T0_sec = T0_MS / 1000;//only for output

       // ---------------------------
      // Corr + Rhythm (theta & gamma)
      // ---------------------------
     
      const std::vector<int> noSelection;  // empty => placeholder that replace 'cashed' that is downsampled

      // ---- (1) Correlation -----
      //double corrMeanAbs = dv_slice_corr_meanabs_zerolag(spikeMonCA3PC, locs_y_CA3PC, cached, N_SLICES, BIN_MS, T0_MS, T1_MS); old, sequentially slice
      
      int nShuffle = 5; // shuffle 3 times and get average should be enough
      //double corrMeanAbs = dv_slice_corr_meanabs_zerolag_rand(spikeMonCA3PC, locs_y_CA3PC, cached, N_SLICES, BIN_MS, T0_MS, T1_MS, nShuffle);
      double corrMeanAbs = dv_slice_corr_meanabs_zerolag_rand(spikeMonCA3PC, locs_y_CA3PC, noSelection, N_SLICES, BIN_MS, T0_MS, T1_MS, nShuffle);// no downsampling of CA3PC, correct

      // Ensure maximal corr = 1
      if (!std::isfinite(corrMeanAbs)) corrMeanAbs = 1.0;
      corrMeanAbs = std::max(0.0, std::min(1.0, corrMeanAbs));
      
      // ---------------
      // Lcorr
      // ---------------
      double CorrError = 100.0 * std::abs(corrMeanAbs - targetCA3PCcorr) / targetCA3PCcorr;// percentage error
      //double CorrError = 100.0 * (1.0 - corrMeanAbs);// minimize Corr
      //double CorrError = 100.0 * corrMeanAbs;// maximize Corr

      // ---- (2) Osc -----
      // build global pop time series for PSD (x_global + fs), then theta/gamma ratios ----
      std::vector<double> x_global;
      double fs = 1000.0 / (double)BIN_MS;

      // Build continuous time series
      // Summing all neurons then calculate PSD for the single summed signal, did not do average
      //build_global_pop_timeseries(spikeMonCA3PC, locs_y_CA3PC, cached, N_SLICES, BIN_MS, T0_MS, T1_MS,x_global, fs);
      build_global_pop_timeseries(spikeMonCA3PC, locs_y_CA3PC, noSelection, N_SLICES, BIN_MS, T0_MS, T1_MS,x_global, fs);

      double thetaRatio = RhythmRatio(x_global, fs, THETA_F1, THETA_F2, REF_F1, REF_F2);
      double betaRatio = RhythmRatio(x_global, fs, BETA_F1, BETA_F2, REF_F1, REF_F2);
      double gammaRatio = RhythmRatio(x_global, fs, GAMMA_F1, GAMMA_F2, REF_F1, REF_F2);
      double TwoHzRatio = RhythmRatio(x_global, fs, LOW_F1, LOW_F2, REF_F1, REF_F2);

      // harden ratios + make two loss terms
      double ThetaError = 100.0;
      double BetaError = 100.0;
      double GammaError = 100.0;
      double TwoHzError = 100.0;
      double OscError = 100.0;

      // Percentage error
      if (std::isfinite(thetaRatio)) {
          thetaRatio = std::max(0.0, std::min(1.0, thetaRatio));
          ThetaError = 100.0 * std::abs(thetaRatio - targetCA3PCTheta) / targetCA3PCTheta; //percentage error
      }
      
      if (std::isfinite(betaRatio)) {
          betaRatio = std::max(0.0, std::min(1.0, betaRatio));
          BetaError = 100.0 * std::abs(betaRatio - targetCA3PCBeta) / targetCA3PCBeta; //percentage error
      }

      if (std::isfinite(gammaRatio)) {
          gammaRatio = std::max(0.0, std::min(1.0, gammaRatio));
          GammaError = 100.0 * std::abs(gammaRatio - targetCA3PCGamma) / targetCA3PCGamma;//percentage error
      }
      
      if (std::isfinite(TwoHzRatio)) {
          TwoHzRatio = std::max(0.0, std::min(1.0, TwoHzRatio));
          TwoHzError = 100.0 * std::abs(TwoHzRatio - targetCA3PCTwoHz) / targetCA3PCTwoHz;//percentage error
      }
      
      
      //OscError = ThetaError + GammaError + TwoHzNoiseError; //combined theta gamma
      //OscError = 5 * GammaError + TwoHzError; //Only gamma
      
      //OscError = ThetaError; //Only theta
      OscError = BetaError + GammaError; 
      
      // -------------------------------------------------------------------------
      // Use weighted MSE as target Oscillation
      // -------------------------------------------------------------------------
      
      // Compute Normalized PSD (Simulated data)
      std::vector<double> simPSD;
      computeNormalizedPSD(x_global, fs, simPSD, 1024);

      // Calculate Weighted MSE against Target
      double calculatedMSE = psdWeightedNMSE(simPSD, targetPSD, fs, 1024);
      //OscError = calculatedMSE * 100.0;

      // ---- logging ----
      if (output) {
          std::cout << "CA3PC corr=" << corrMeanAbs
                    << " window=[" << T0_sec << "," << T1_sec << ")s, "
                    //<< "MSE=" << calculatedMSE
                    << ", betaRatio=" << betaRatio
                    << ", gammaRatio=" << gammaRatio
                    << std::endl;
      }

       
       // include penalty
       double perCA3PC_pen = calculatePenalty(meanCA3PC, lowerCA3PC, upperCA3PC, perCA3PC);
       double perCA3AAC_pen = calculatePenalty(meanCA3AAC, lowerCA3AAC, upperCA3AAC, perCA3AAC);
       double perCA3BC_pen = calculatePenalty(meanCA3BC, lowerCA3BC, upperCA3BC, perCA3BC);
       double perCA3BCCCK_pen = calculatePenalty(meanCA3BCCCK, lowerCA3BCCCK, upperCA3BCCCK, perCA3BCCCK);
       double perCA3BisC_pen = calculatePenalty(meanCA3BisC, lowerCA3BisC, upperCA3BisC, perCA3BisC);
       double perCA3MFA_pen = calculatePenalty(meanCA3MFA, lowerCA3MFA, upperCA3MFA, perCA3MFA);
       double perCA3OLM_pen = calculatePenalty(meanCA3OLM, lowerCA3OLM, upperCA3OLM, perCA3OLM);
       double perCA3TL_pen = calculatePenalty(meanCA3TL, lowerCA3TL, upperCA3TL, perCA3TL);
       
       std::vector<double> allErrors = { perCA3PC_pen, perCA3BC_pen, perCA3AAC_pen, perCA3BCCCK_pen, 
          perCA3BisC_pen, perCA3MFA_pen, perCA3OLM_pen, perCA3TL_pen
       };
       
       std::vector<double> allMeans = {meanCA3PC, meanCA3BC, meanCA3AAC, meanCA3BCCCK, meanCA3BisC, meanCA3MFA, meanCA3OLM, meanCA3TL}; 
      
       double FRError = std::accumulate(allErrors.begin(), allErrors.end(), 0.0) / static_cast<double>(allErrors.size());

       double totalError = 4*FRError + CorrError + OscError;//4FR
                           
       //--------------------------
       // Update
       //--------------------------
      
        cacheNMEvaluation(
           params,
           totalError,
           allMeans,
           allErrors,
           corrMeanAbs,
           CorrError,
           thetaRatio,
           ThetaError,
           betaRatio,
           BetaError,
           gammaRatio,
           GammaError
        );
        
        // rewind MEC, LEC and DGGC generator so the same spikes replay next iteration
        sgfMEC.rewind(static_cast<int>(sim.getSimTime()));
        sgfLEC.rewind(static_cast<int>(sim.getSimTime()));
        sgfDGGC.rewind(static_cast<int>(sim.getSimTime()));
        
       // DEBUG //
       lastCalculatedMSE = calculatedMSE;
       lastTotalError    = totalError;
       // DEBUG END //

       return totalError;
       
    }
    
    //-----------------------------------------------------------------
    // ObjectiveFunction END
    //-----------------------------------------------------------------
    
   //-----------------------------------------------------------------
   // Helper function to scale Wt
   //-----------------------------------------------------------------
       
    void scaleWeights(const std::vector<double>& scaledParams) {
    if (baselineWeights.empty()) {
        baselineWeights.resize(CA3ConnectionNames.size());
        for (size_t k = 0; k < CA3ConnectionNames.size(); ++k) {
            baselineWeights[k] = baselineWts[CA3ConnectionNames[k]];
        }
    }
    for (size_t i = 0; i < CA3ConnectionNames.size(); ++i) {
        const double currAbs   = baselineWeights[i];
        const double targetAbs = baselineWts[CA3ConnectionNames[i]] * scaledParams[i];
        const double ratio = (currAbs == 0.0) ? 0.0 : (targetAbs / currAbs);
        sim.scaleWeights(connectionIDs[CA3ConnectionNames[i]], ratio, true);
        baselineWeights[i] = targetAbs;
    }
}
 
  private:
    CARLsim sim;
    bool initialPhaseCompleted = false;  // Flag to track if initial phase has been run
    std::map<std::string, int> connectionIDs;//std::map<std::string,int> connectionID - connectionID["s"] = 4; {s,4}
    
    // Add spike generator from file
    SpikeGeneratorFromFile sgfMEC;
    SpikeGeneratorFromFile sgfLEC;
    SpikeGeneratorFromFile sgfDGGC; 
     
    // Create nullptr for SpikeMonitor objects
    SpikeMonitor* spikeMonMEC = nullptr;
    SpikeMonitor* spikeMonLEC = nullptr;
    SpikeMonitor* spikeMonGC = nullptr;
    SpikeMonitor* spikeMonCA3PC = nullptr;
    SpikeMonitor* spikeMonCA3BC = nullptr;
    SpikeMonitor* spikeMonCA3AAC = nullptr;
    SpikeMonitor* spikeMonCA3BCCCK = nullptr;
    SpikeMonitor* spikeMonCA3BisC = nullptr;
    SpikeMonitor* spikeMonCA3OLM = nullptr;
    SpikeMonitor* spikeMonCA3TL = nullptr;
    SpikeMonitor* spikeMonCA3MFA = nullptr;
    
    // last measurement (vectors + means) — accessible by objectiveFunction
    std::vector<float> CA3PCFRs, CA3BCFRs, CA3AACFRs, CA3BCCCKFRs, CA3BisCFRs, CA3MFAFRs, CA3OLMFRs, CA3TLFRs;
    double meanCA3PC = 0.0, meanCA3BC = 0.0, meanCA3AAC = 0.0, meanCA3BCCCK = 0.0,
       meanCA3BisC = 0.0, meanCA3MFA = 0.0, meanCA3OLM = 0.0, meanCA3TL = 0.0;
       
       // DEBUG //
    double lastCalculatedMSE = std::numeric_limits<double>::quiet_NaN();
    double lastTotalError    = std::numeric_limits<double>::quiet_NaN();
    // DEBUG END //
    
    int numGPUs = 1;  // Patch Killian
    std::vector<double> baselineWeights; // <-- new member
    
    // Helper function for per-neuron loss
     double perNeuronPercentError(const std::vector<float>& rates, double targetHz) {
      if (rates.empty() || targetHz <= 0.0) return 0.0;
      double acc = 0.0;
      for (float x : rates) {
          acc += std::abs((double)x - targetHz) / targetHz * 100.0;// apply 100 percentage error within each neuron
      }
      return acc / (double)rates.size(); // mean % error across neurons
  }
     
   // Helper function to calculate penalties
    double calculatePenalty(double mean, double lowerBound, double upperBound, double percentError, double penalty_weight = 5.0){
        if (mean >= lowerBound && mean <= upperBound) {
          //return percentError
          return percentError * 0; // make error as 0 within the bound 
        }                        

         //return percentError * (1.0 + penalty_weight); // apply penalty
         return percentError; // regular percentError
    }
    
    double calculateMeanFiringRates(const std::vector<float>& firingRates) {
       if (firingRates.empty()) return 0.0;   // <- prevent 0/0 => NaN
       double sum = std::accumulate(firingRates.begin(), firingRates.end(), 0.0);
       return sum / (double)firingRates.size();
  }
    

static bool isSelectedNeuron(const std::vector<int>& selected, int neuronId) {
    return std::binary_search(selected.begin(), selected.end(), neuronId);
}



// Pearson Correlation Coefficient (zero lag)
static double pearsonCorrZeroLag(const std::vector<float>& a, const std::vector<float>& b) {
    const int L = (int)a.size();
    if ((int)b.size() != L || L <= 2) return std::numeric_limits<double>::quiet_NaN();

    double ma = 0.0, mb = 0.0;
    for (int i = 0; i < L; i++) { ma += a[i]; mb += b[i]; }
    ma /= (double)L; mb /= (double)L;

    double num = 0.0, da = 0.0, db = 0.0;
    for (int i = 0; i < L; i++) {
        const double xa = (double)a[i] - ma;
        const double xb = (double)b[i] - mb;
        num += xa * xb;
        da  += xa * xa;
        db  += xb * xb;
    }
    const double den = std::sqrt(da * db);
    if (den <= 0.0) return std::numeric_limits<double>::quiet_NaN();
    return num / den;
}

// -----------------------------------------------
// NO Shuffle 
// Calculate correlation coefficient from spike patterns
// N sequential slice
// -----------------------------------------------
static double dv_slice_corr_meanabs_zerolag(
    SpikeMonitor* mon,
    const std::vector<float>& dv_mm,
    const std::vector<int>& selectedNeuronIds,
    int N_slices,
    int bin_ms,
    int T0_ms,
    int T1_ms)
{
    if (!mon || dv_mm.empty() || T1_ms <= T0_ms || bin_ms <= 0) return 1.0;

    const int nbins = (int)std::ceil((T1_ms - T0_ms) / (double)bin_ms);
    if (nbins <= 2) return 1.0;

    // build X (slice x timebin)
    std::vector<std::vector<float>> X(N_slices, std::vector<float>(nbins, 0.0f));

    const double yMin = DV_YMIN_MM;
    const double yMax = DV_YMAX_MM;
    const double dy   = (yMax - yMin) / (double)N_slices;

    const auto spikes2D = mon->getSpikeVector2D();

    for (int nid = 0; nid < (int)spikes2D.size(); nid++) {
        if (nid >= (int)dv_mm.size()) break;
        if (!selectedNeuronIds.empty() && !isSelectedNeuron(selectedNeuronIds, nid)) continue;

        const double y = (double)dv_mm[nid];
        if (y < yMin || y >= yMax) continue;

        int s = (int)((y - yMin) / dy);
        if (s < 0) s = 0;
        if (s >= N_slices) s = N_slices - 1;

        const auto& times = spikes2D[nid];
        for (int t_ms : times) {
            if (t_ms < T0_ms || t_ms >= T1_ms) continue;
            int b = (t_ms - T0_ms) / bin_ms;
            if (b >= 0 && b < nbins) X[s][b] += 1.0f;
        }
    }

    // mean abs corr across all slice pairs (same as your meanAbsZeroLagCorrFromX behavior)
    if (N_slices < 2) return 1.0;

    double sum = 0.0;
    int cnt = 0;
    for (int i = 0; i < N_slices; i++) {
        for (int j = i + 1; j < N_slices; j++) {
            double r = pearsonCorrZeroLag(X[i], X[j]);
            if (!std::isnan(r)) { sum += std::abs(r); cnt++; }
        }
    }
    if (cnt == 0) return 1.0;
    return sum / (double)cnt;
}

// -----------------------------------------------
// Shuffle before N sequentially slice
// Only pick “active” neurons (those with ≥1 spike in the window,
// shuffle, split into K sequential groups, bin spikes, then average 
// mean(|r|) across all group pairs, then average across shuffles
// -----------------------------------------------
static double dv_slice_corr_meanabs_zerolag_rand(
    SpikeMonitor* mon,
    const std::vector<float>& dv_mm,
    const std::vector<int>& selectedNeuronIds,
    int K,                 // number of slices
    int bin_ms,
    int T0_ms,
    int T1_ms,
    int nShuffle)          // number of shuffles (like MATLAB nShuffle)
{
    if (!mon || dv_mm.empty() || T1_ms <= T0_ms || bin_ms <= 0) return 1.0;
    if (nShuffle <= 0) return 1.0;

    const int nbins = (int)std::ceil((T1_ms - T0_ms) / (double)bin_ms);
    if (nbins <= 2) return 1.0;

    const double yMin = DV_YMIN_MM;
    const double yMax = DV_YMAX_MM;

    const auto spikes2D = mon->getSpikeVector2D();

    // ------------------------------------------------------------
    // IMPORTANT: Match MATLAB random_loc_groups input behavior:
    // MATLAB spkY/spkT come from spikes in window => only neurons
    // that fired at least once in [T0,T1) appear in unique(spkY).
    //
    // So here we build the eligible "location IDs" as neuron IDs
    // that are:
    //   - in DV range
    //   - selected (if selectedNeuronIds not empty)
    //   - have >= 1 spike in window
    // And we precompute their spike-bin indices for speed.
    // ------------------------------------------------------------
    std::vector<int> activeNids;
    activeNids.reserve(spikes2D.size());

    std::unordered_map<int, std::vector<int>> binsByNid;
    binsByNid.reserve(spikes2D.size());

    for (int nid = 0; nid < (int)spikes2D.size(); nid++) {
        if (nid >= (int)dv_mm.size()) break;
        if (!selectedNeuronIds.empty() && !isSelectedNeuron(selectedNeuronIds, nid)) continue;

        const double y = (double)dv_mm[nid];
        if (y < yMin || y >= yMax) continue;

        const auto& times = spikes2D[nid];

        // collect bins for spikes in window
        std::vector<int> bins;
        bins.reserve(64);

        for (int t_ms : times) {
            if (t_ms < T0_ms || t_ms >= T1_ms) continue;
            int b = (t_ms - T0_ms) / bin_ms;
            if (b >= 0 && b < nbins) bins.push_back(b);
        }

        // Only keep neuron with spike>1
        if (!bins.empty()) {
            activeNids.push_back(nid);
            binsByNid.emplace(nid, std::move(bins));
        }
        
        
        /*
        // Keep all neurons including 'silent neuron' with spike=0
        activeNids.push_back(nid);
        binsByNid.emplace(nid, std::move(bins));
        */
        
    }

    const int M = (int)activeNids.size();
    if (M < 2) return 1.0;

    // K cannot exceed M (neurons number >= slice number)
    if (K <= 1) return 1.0;
    K = std::min(K, M);

    // For each shuffle seed ss=1..nShuffle: shuffle activeNids, split into K groups
    auto computeOneShuffle = [&](int seed) -> double {
        std::vector<int> perm = activeNids;
        std::mt19937 rng((uint32_t)seed);               // MATLAB: rng(seed)
        std::shuffle(perm.begin(), perm.end(), rng);    // MATLAB: perm = ids(randperm(M))

        const int base  = M / K;
        const int extra = M % K;

        // build X[K][nbins]
        std::vector<std::vector<float>> X(K, std::vector<float>(nbins, 0.0f));

        int idx = 0;
        for (int g = 0; g < K; g++) {
            const int ng = base + ((g < extra) ? 1 : 0);
            if (ng <= 0) continue;

            for (int t = 0; t < ng; t++) {
                const int nid = perm[idx++];
                auto it = binsByNid.find(nid);
                if (it == binsByNid.end()) continue;
                const auto& bins = it->second;
                for (int b : bins) {
                    // each spike contributes +1 to that time bin
                    X[g][b] += 1.0f;
                }
            }
        }

        // mean abs corr across all group pairs
        double sum = 0.0;
        int cnt = 0;
        for (int i = 0; i < K; i++) {
            for (int j = i + 1; j < K; j++) {
                double r = pearsonCorrZeroLag(X[i], X[j]);
                if (std::isfinite(r)) { sum += std::abs(r); cnt++; }
            }
        }

        if (cnt == 0) return std::numeric_limits<double>::quiet_NaN();
        return sum / (double)cnt;
    };

    // Average across shuffles (MATLAB uses ss=1..nShuffle)
    double acc = 0.0;
    int nOK = 0;
    for (int ss = 1; ss <= nShuffle; ss++) {
        double mr = computeOneShuffle(ss);
        if (std::isfinite(mr)) { acc += mr; nOK++; }
    }

    if (nOK == 0) return 1.0;
    return acc / (double)nOK;
}


// For PSD calculation: Build slice population counts per bin, then sum across slices.
// [x_global, fs] = build_global_pop_timeseries(spkT, spkY, edgesY, binMS)
static void build_global_pop_timeseries(
    SpikeMonitor* mon,
    const std::vector<float>& dv_mm,
    const std::vector<int>& selectedNeuronIds,
    int N_slices,
    int bin_ms,
    int T0_ms,
    int T1_ms,
    std::vector<double>& x_global,
    double& fs_hz)
{
    x_global.clear();
    fs_hz = 1000.0 / (double)bin_ms;

    if (!mon || dv_mm.empty() || T1_ms <= T0_ms || bin_ms <= 0) return;

    const int nbins = (int)std::ceil((T1_ms - T0_ms) / (double)bin_ms);
    if (nbins <= 2) return;

    // build X , then sum across slices
    std::vector<std::vector<float>> X(N_slices, std::vector<float>(nbins, 0.0f));

    const double yMin = DV_YMIN_MM;
    const double yMax = DV_YMAX_MM;
    const double dy   = (yMax - yMin) / (double)N_slices; 

    const auto spikes2D = mon->getSpikeVector2D();

    for (int nid = 0; nid < (int)spikes2D.size(); nid++) {
        if (nid >= (int)dv_mm.size()) break;
        if (!selectedNeuronIds.empty() && !isSelectedNeuron(selectedNeuronIds, nid)) continue;

        const double y = (double)dv_mm[nid];
        if (y < yMin || y >= yMax) continue;

        int s = (int)((y - yMin) / dy);
        if (s < 0) s = 0;
        if (s >= N_slices) s = N_slices - 1;

        const auto& times = spikes2D[nid];
        for (int t_ms : times) {
            if (t_ms < T0_ms || t_ms >= T1_ms) continue;
            int b = (t_ms - T0_ms) / bin_ms;
            if (b >= 0 && b < nbins) X[s][b] += 1.0f;
        }
    }

    x_global.assign(nbins, 0.0);
    for (int b = 0; b < nbins; b++) {
        double sum = 0.0;
        for (int s = 0; s < N_slices; s++) sum += (double)X[s][b];
        x_global[b] = sum;
    }
}


// Simple FFT (Cooley-Tukey) for Welch ----
static void fft(std::vector<std::complex<double>>& a) {
    const int n = (int)a.size();
    for (int i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i], a[j]);
    }
    for (int len = 2; len <= n; len <<= 1) {
        double ang = -2.0 * M_PI / (double)len;
        std::complex<double> wlen(std::cos(ang), std::sin(ang));
        for (int i = 0; i < n; i += len) {
            std::complex<double> w(1.0, 0.0);
            for (int j = 0; j < len / 2; j++) {
                std::complex<double> u = a[i + j];
                std::complex<double> v = a[i + j + len / 2] * w;
                a[i + j] = u + v;
                a[i + j + len / 2] = u - v;
                w *= wlen;
            }
        }
    }
}

static std::vector<double> hannWindow(int n) {
    std::vector<double> w(n);
    if (n <= 1) { if (n == 1) w[0] = 1.0; return w; }
    for (int i = 0; i < n; i++) w[i] = 0.5 * (1.0 - std::cos(2.0 * M_PI * i / (double)(n - 1)));
    return w;
}

// Calculate bandpower ratio from Welch one-sided PSD
// Did not normalize PSD such that area = 1, but doesn't matter for ratio
static double RhythmRatio(const std::vector<double>& x, double fs_hz,
                         double target_f1_hz, double target_f2_hz,
                         double ref_f1_hz,    double ref_f2_hz) {
    if ((int)x.size() < 8 || fs_hz <= 0) return std::numeric_limits<double>::quiet_NaN();

    // detrend mean
    std::vector<double> xs = x;
    double m = 0.0;
    for (double v : xs) m += v;
    m /= (double)xs.size();
    for (double& v : xs) v -= m;

    const int n = (int)xs.size();
    const int nperseg = std::min(std::max(64, n / 4), n);
    const int noverlap = nperseg / 2;
    const int step = nperseg - noverlap;

    int nfft = 1024; // python real data code use 1024; previously I use 256, need consistent with python
    while (nfft < nperseg) nfft <<= 1;

    const auto w = hannWindow(nperseg);
    double wpower = 0.0;
    for (double wi : w) wpower += wi * wi;

    const int kmax = nfft / 2; // one-sided bins [0..Nyquist]
    std::vector<double> P(kmax + 1, 0.0);
    int nsegs = 0;

    for (int start = 0; start + nperseg <= n; start += step) {
        std::vector<std::complex<double>> buf(nfft, 0.0);
        for (int i = 0; i < nperseg; i++) buf[i] = std::complex<double>(xs[start + i] * w[i], 0.0);

        fft(buf);

        // periodogram scaling similar to MATLAB: (|X|^2) / (fs * sum(w.^2))
        for (int k = 0; k <= kmax; k++) {
            double mag2 = std::norm(buf[k]);
            double pk = mag2 / (fs_hz * wpower);
            P[k] += pk;
        }
        nsegs++;
    }

    if (nsegs == 0) return std::numeric_limits<double>::quiet_NaN();

    for (double& v : P) v /= (double)nsegs;

    // one-sided correction (double non-DC, non-Nyquist bins)
    for (int k = 1; k < kmax; k++) P[k] *= 2.0;
       
   
    // ---------------------------------------
    // Replace 'trapz' function in MATLAB:
    // ---------------------------------------
    // Define 'integrateBand' function by linear interpolation to estimate values at the exact frequency boundaries
    // The C++ results will be slightly more "precise" but may differ from MATLAB by a tiny fraction (usually < 1%).
    auto integrateBand = [&](double f1, double f2) {
        double acc = 0.0;
        for (int k = 0; k < kmax; k++) {
            double fk  = (fs_hz * k) / (double)nfft;
            double fk1 = (fs_hz * (k + 1)) / (double)nfft;
            if (fk1 < f1 || fk > f2) continue;
            double a = std::max(fk, f1);
            double b = std::min(fk1, f2);
            if (b <= a) continue;
            double pk  = P[k];
            double pk1 = P[k + 1];
            double Pa = pk  + (a - fk)  * (pk1 - pk) / (fk1 - fk);
            double Pb = pk  + (b - fk)  * (pk1 - pk) / (fk1 - fk);
            acc += 0.5 * (Pa + Pb) * (b - a);
        }
        return acc;
    };
    
    // Normalize area to 1 (integrating from 0 to Nyquist)
    const double nyq = fs_hz / 2.0;
    double totalArea = integrateBand(0.0, nyq); 
    if (totalArea > 0.0) {
       for (double& v : P) v /= totalArea;
    }
    
    // Final integration for Ratio
    const double ref1 = std::max(ref_f1_hz, 0.0); 
    const double ref2 = std::min(ref_f2_hz, nyq); 
    const double th1  = std::max(target_f1_hz, 0.0);
    const double th2  = std::min(target_f2_hz, nyq);

    if (ref2 <= ref1 || th2 <= th1) return std::numeric_limits<double>::quiet_NaN();

    double Pref   = integrateBand(ref1, ref2);
    double Ptheta = integrateBand(th1, th2);
    if (Pref <= 0.0) return std::numeric_limits<double>::quiet_NaN();
    return Ptheta / Pref;
}
    // --------------------------------------------------------
    // Compute normalized PSD (area=1) using Welch method
    // --------------------------------------------------------
   static void computeNormalizedPSD(const std::vector<double>& x, double fs_hz, 
                                    std::vector<double>& P_out, int forced_nfft = 1024) 
   {
    if (x.size() < 8 || fs_hz <= 0) return;

    // 1. Prepare P_out size (1024/2 + 1 = 513)
    int kmax = forced_nfft / 2;
    P_out.assign(kmax + 1, 0.0);

    // 2. Detrending (Mean removal) - Python's Welch does this implicitly if detrend='constant'
    std::vector<double> xs = x;
    double m = 0.0;
    for (double v : xs) m += v;
    m /= (double)xs.size();
    for (double& v : xs) v -= m;

    const int n = (int)xs.size();

    // MATCH PYTHON: nperseg = int(3 * fs)
    // For 10ms bins (fs=100), this is 300 samples.
    //int nperseg = (int)(3.0 * fs_hz); 
    //if (nperseg > n) nperseg = n;
    //int nperseg = n;   // only one segment
    int nperseg = std::min(std::max(64, n / 4), n); // more appropriate for Welch method

    
    const int noverlap = nperseg / 2;
    const int step = nperseg - noverlap;

    // Windowing preparation
    const auto w = hannWindow(nperseg);
    double wpower = 0.0;
    for (double wi : w) wpower += wi * wi;

    int nsegs = 0;

    // Welch Loop
    for (int start = 0; start + nperseg <= n; start += step) {
        // Force buffer to 1024
        std::vector<std::complex<double>> buf(forced_nfft, 0.0);
        for (int i = 0; i < nperseg; i++) {
            buf[i] = std::complex<double>(xs[start + i] * w[i], 0.0);
        }

        fft(buf);

        for (int k = 0; k <= kmax; k++) {
            double mag2 = std::norm(buf[k]);
            // Scaling: (|X|^2) / (fs * sum(w^2))
            P_out[k] += mag2 / (fs_hz * wpower);
        }
        nsegs++;
    }

    if (nsegs > 0) {
        for (double& v : P_out) v /= (double)nsegs;
    } else { return; }

    // 3. One-sided correction: double all bins except DC and Nyquist
    for (int k = 1; k < kmax; k++) P_out[k] *= 2.0;

    // 4. Normalize Area to 1 (Match Python's np.trapz)
    auto integrate = [&](const std::vector<double>& spec) {
        double acc = 0.0;
        double df = fs_hz / (double)forced_nfft;
        for (int k = 0; k < (int)spec.size() - 1; k++) {
            acc += 0.5 * (spec[k] + spec[k+1]) * df;
        }
        return acc;
    };

    double totalArea = integrate(P_out);
    if (totalArea > 0.0) {
        for (double& v : P_out) v /= totalArea;
    }
}

    // ---------------------------------------------------------
    // Compute weighted normalized MSE in log-frequency grid
    // ---------------------------------------------------------
    double psdWeightedNMSE(const std::vector<double>& simPSD,
                      const std::vector<double>& targetPSD,
                      double fs_hz, int nfft) {

    if (simPSD.size() != targetPSD.size() || simPSD.empty()) {
        std::cerr << "[ERROR] PSD Length Mismatch! Check nfft." << std::endl;
        return 1e6;
    }

    const double eps = 1e-12;

    // -----------------------------
    // Original linear frequency grid
    // -----------------------------
    const int kmax = nfft / 2;
    const double df = fs_hz / (double)nfft;

    std::vector<double> f_lin(kmax + 1, 0.0);
    for (int k = 0; k <= kmax; ++k) {
        f_lin[k] = k * df;
    }

    // -----------------------------
    // Helper: linear interpolation
    // -----------------------------
    auto interp1Linear = [](const std::vector<double>& x,
                            const std::vector<double>& y,
                            double xq) -> double {
        if (x.empty() || y.empty() || x.size() != y.size()) return 0.0;

        if (xq <= x.front()) return y.front();
        if (xq >= x.back())  return y.back();

        auto it = std::lower_bound(x.begin(), x.end(), xq);
        int i1 = (int)(it - x.begin());
        int i0 = i1 - 1;

        double x0 = x[i0], x1 = x[i1];
        double y0 = y[i0], y1 = y[i1];

        if (x1 <= x0) return y0;

        double t = (xq - x0) / (x1 - x0);
        return y0 + t * (y1 - y0);
    };

    // -----------------------------
    // Log-spaced frequency grid
    // Avoid f=0 because log-space cannot include zero
    // -----------------------------
    const double fmin = std::max(0.001, df); //set a smallest positive usable freq to exclude 0; in both Python real data visualization and this optimization, fs=100Hz (0.01 bin_size), nfft=1024, so df=100/1024 = 0.097, so PSD only show up around 0.1Hz
    const double fmax = std::min(REF_F2, fs_hz / 2.0);
    const int nLogPts = 200; // 200 interpolation points, can adjust later

    if (fmax <= fmin) {
        std::cerr << "[ERROR] Invalid log-frequency range." << std::endl;
        return 1e6;
    }

    double logf_min = std::log10(fmin);
    double logf_max = std::log10(fmax);

    double numerator = 0.0;
    double denominator = 0.0;

    for (int i = 0; i < nLogPts; ++i) {
        double t = (nLogPts == 1) ? 0.0 : (double)i / (double)(nLogPts - 1);
        double freq = std::pow(10.0, logf_min + t * (logf_max - logf_min));

        // interpolate PSD values from original linear grid
        double simVal    = interp1Linear(f_lin, simPSD, freq);
        double targetVal = interp1Linear(f_lin, targetPSD, freq);

        // -----------------------------
        // Piecewise weights by frequency band
        // -----------------------------
        double weight = WEIGHT_DEFAULT;

        if (freq >= LOW_F1 && freq <= LOW_F2) {
            weight = WEIGHT_LOW_FREQ;
        }
        else if (freq >= THETA_F1 && freq <= THETA_F2) {
            weight = WEIGHT_THETA;
        }
        else if (freq >= GAMMA_F1 && freq <= GAMMA_F2) {
            weight = WEIGHT_GAMMA;
        }

        // -----------------------------
        // Proper weighted NMSE
        // -----------------------------
        double diff = simVal - targetVal;
        numerator   += weight * diff * diff;
        //denominator += weight * targetVal * targetVal;//incorrect
        denominator += targetVal * targetVal;
    }

    if (!std::isfinite(denominator) || denominator <= eps) {
        std::cerr << "[ERROR] NMSE denominator is invalid." << std::endl;
        return 1e6;
    }

    double nmse = numerator / (denominator + eps);
    return nmse;   // multiply by 100 outside if you want percentage error
}

    
 };

// Define 'measure firing rate' function
   void TuneParametersNM::measureFRs(const std::vector<double>& params, bool publishEI, bool reset) {
    
    // Apply candidate params
    scaleWeights(params); // Scale Weight

    // Run transient
    sim.runNetwork(5,0);//15 sec

    // Start recording
    spikeMonCA3PC->startRecording();
    spikeMonCA3BC->startRecording();
    spikeMonCA3AAC->startRecording();
    spikeMonCA3BCCCK->startRecording();
    spikeMonCA3BisC->startRecording();
    spikeMonCA3MFA->startRecording();
    spikeMonCA3OLM->startRecording();
    spikeMonCA3TL->startRecording();

    // Measurement period
    sim.runNetwork(10,0);

    // Stop
    spikeMonCA3PC->stopRecording();
    spikeMonCA3BC->stopRecording();
    spikeMonCA3AAC->stopRecording();
    spikeMonCA3BCCCK->stopRecording();
    spikeMonCA3BisC->stopRecording();
    spikeMonCA3MFA->stopRecording();
    spikeMonCA3OLM->stopRecording();
    spikeMonCA3TL->stopRecording();
    
    CA3PCFRs    = spikeMonCA3PC->getAllFiringRates();
    CA3BCFRs    = spikeMonCA3BC->getAllFiringRates();
    CA3AACFRs   = spikeMonCA3AAC->getAllFiringRates();
    CA3BCCCKFRs = spikeMonCA3BCCCK->getAllFiringRates();
    CA3BisCFRs = spikeMonCA3BisC->getAllFiringRates();
    CA3MFAFRs  = spikeMonCA3MFA->getAllFiringRates();
    CA3OLMFRs  = spikeMonCA3OLM->getAllFiringRates();
    CA3TLFRs   = spikeMonCA3TL->getAllFiringRates();

    // Compute means

    meanCA3PC    = calculateMeanFiringRates(CA3PCFRs);
    meanCA3BC    = calculateMeanFiringRates(CA3BCFRs);
    meanCA3AAC   = calculateMeanFiringRates(CA3AACFRs);
    meanCA3BCCCK = calculateMeanFiringRates(CA3BCCCKFRs);
    meanCA3BisC = calculateMeanFiringRates(CA3BisCFRs);
    meanCA3MFA  = calculateMeanFiringRates(CA3MFAFRs);
    meanCA3OLM  = calculateMeanFiringRates(CA3OLMFRs);
    meanCA3TL   = calculateMeanFiringRates(CA3TLFRs);


    bool lowActivity = (meanCA3PC <= 0.03f); // Threshold of 0.03Hz

    if (publishEI) {
        if (lowActivity) {
            // ONLY update CA3_PC's firing rate in the EI logic
            // This ensures subsequent weight adjustments only target CA3PC connections
            opt::ProgressiveEI::UpdateFiringRate("CA3_PC", meanCA3PC);
            
            // To "don't do other interneurons", we can either NOT update them,
            // or update them with their target values so the optimizer thinks they are fine.
            // Option: Skip others so their weights remain unchanged.
            std::cout << "Low CA3PC activity detected (" << meanCA3PC 
                      << "Hz). Modifying ONLY CA3_PC connections." << std::endl;
        } else {
        opt::ProgressiveEI::UpdateFiringRate("CA3_PC",    meanCA3PC);
        opt::ProgressiveEI::UpdateFiringRate("CA3_BC",    meanCA3BC);
        opt::ProgressiveEI::UpdateFiringRate("CA3_AAC",   meanCA3AAC);
        opt::ProgressiveEI::UpdateFiringRate("CA3_BCCCK", meanCA3BCCCK);
        opt::ProgressiveEI::UpdateFiringRate("CA3_BisC", meanCA3BisC);
        opt::ProgressiveEI::UpdateFiringRate("CA3_MFA",  meanCA3MFA);
        opt::ProgressiveEI::UpdateFiringRate("CA3_OLM",  meanCA3OLM);
        opt::ProgressiveEI::UpdateFiringRate("CA3_TL",   meanCA3TL);
     }
    }

    // Reset weights if requested (important to avoid compounding)
    //if (reset) resetWeights(params);

    // Optional print
    std::cout << "[measureFRs] CA3PC="    << meanCA3PC
              << " CA3AAC="   << meanCA3AAC
              << " CA3BC="    << meanCA3BC
              << " CA3BCCCK=" << meanCA3BCCCK
              << " CA3BisC=" << meanCA3BisC
              << " CA3MFA="  << meanCA3MFA
              << " CA3OLM="  << meanCA3OLM
              << " CA3TL="   << meanCA3TL
              << std::endl;
}
 

int main() {
 
	try {
	    
	    resetNMBestSoFarCache();
        
        std::cout << "Initializing CARLsim..." << std::endl;
        
        TuneParametersNM experiment;
        
        experiment.loadTargetPSD(TARGET_PSD_PATH + "/" + TARGET_PSD_FILE); // call load function
        
        std::cout << "CARLsim initialized successfully." << std::endl;//ok
        
        // Generation target: Total vertices desired (62 vertices for a 61-parameter system).
        int numVertices = 62;
        
        // The externally defined inputVertices must already be defined in InitializeSimplexCA1.h.
        extern std::vector<std::vector<double>> inputVertices;
        if (inputVertices.empty()) {
            std::cerr << "Error: inputVertices is empty. Ensure it is defined and initialized." << std::endl;
            return 1;
        }
        
        // -------- Define lower and upper bounds, both **scaling factor -------- // 
        
        const std::vector<double>& initGuess = inputVertices[0];
        size_t numParams = initGuess.size(); 
        
        
        // DEBUG //
        std::cout << "\n===== Repeatability check on same params =====\n";

        double f1 = experiment.objectiveFunction(initGuess, false);
        double mse1 = experiment.getLastCalculatedMSE();
        double tot1 = experiment.getLastTotalError();

        double f2 = experiment.objectiveFunction(initGuess, false);
        double mse2 = experiment.getLastCalculatedMSE();
        double tot2 = experiment.getLastTotalError();

        std::cout << "Call 1: totalError = " << tot1
          << ", calculatedMSE = " << mse1 << std::endl;

        std::cout << "Call 2: totalError = " << tot2
          << ", calculatedMSE = " << mse2 << std::endl;

        std::cout << "Returned values: f1 = " << f1
          << ", f2 = " << f2 << std::endl;

        std::cout << "Difference: dTotal = " << std::abs(tot2 - tot1)
          << ", dMSE = " << std::abs(mse2 - mse1) << std::endl;

        std::cout << "===== End repeatability check =====\n\n";

        // DEBUG END //
        
        
        // ----------------------------------------------------------
        // Defined lower and upper bounds (scaling factor) for each variable
        // ----------------------------------------------------------
        
        double lowerScale = 0.009f;
        double upperScale = 15.0f;//2.0
        
        // Upper EC/GC/PC - PC is calculated based on seperated AMPA:NMDA gain (1:0.268; 1:0.97; 1:1.633) and 40.937ms, 68.435ms decay time
        
        // --------------------------- EC_LEC as PRE --------------------------- (indices 0..2)
        double lowerLEC_CA3PC  = lowerScale * initGuess[0];  double upperLEC_CA3PC  = 7.0 / 0.23; // 7.3 reach AP (type3), use 7.0
        double lowerLEC_CA3AAC = lowerScale * initGuess[1];  double upperLEC_CA3AAC = 3.3 / 0.211;   // 3.4 reach AP;
        double lowerLEC_CA3BC  = lowerScale * initGuess[2];  double upperLEC_CA3BC  = 3.0 / 0.102; // 3.1 reach AP;


        // --------------------------- EC_MEC as PRE --------------------------- (indices 3..5)
        double lowerMEC_CA3PC  = lowerScale * initGuess[3];  double upperMEC_CA3PC  = 7.0 / 0.23; // 7.3 reach AP (type3), use 7.0
        double lowerMEC_CA3AAC = lowerScale * initGuess[4];  double upperMEC_CA3AAC = 3.3 / 0.211;   // 3.4 reach AP;
        double lowerMEC_CA3BC  = lowerScale * initGuess[5];  double upperMEC_CA3BC  = 3.0 / 0.102; // 3.1 reach AP;


        // --------------------------- DG_GC as PRE ---------------------------- (indices 6..10)
        double lowerDGGC_CA3PC    = lowerScale * initGuess[6];   double upperDGGC_CA3PC    = 5.0 / 1.05;  // 5.5 reach AP (type3), use 5.0
        double lowerDGGC_CA3AAC   = lowerScale * initGuess[7];   double upperDGGC_CA3AAC   = 3.3 / 0.41; // 3.4 reach AP;
        double lowerDGGC_CA3BC    = lowerScale * initGuess[8];   double upperDGGC_CA3BC    = 3.0 / 0.1405; // 3.1 reach AP;
        double lowerDGGC_CA3BCCCK = lowerScale * initGuess[9];   double upperDGGC_CA3BCCCK = 4.7 / 0.1315; // 4.8 reach AP;
        double lowerDGGC_CA3BisC  = lowerScale * initGuess[10];   double upperDGGC_CA3BisC  = 3.9 / 0.103; // 4.0 reach AP;
        double lowerDGGC_CA3MFA   = lowerScale * initGuess[11];  double upperDGGC_CA3MFA   = 5.9 / 0.1877; // 6.0 reach AP;


        // --------------------------- CA3_PC as PRE --------------------------- (indices 11..18)
        //correct: double lowerCA3PC_CA3PC    = 0.00005 / 0.00035;          double upperCA3PC_CA3PC    = 0.0005 / 0.00035;
        double lowerCA3PC_CA3PC    = 1/200;          double upperCA3PC_CA3PC    = 0.246 / 0.0492; // CA3PC-CA3PC; 0.246*(0.1%-100%), initial guess=0.246/5=0.0492
        double lowerCA3PC_CA3AAC   = lowerScale * initGuess[13]; double upperCA3PC_CA3AAC   = 3.3 / 0.28; // 3.4 reach AP;
        double lowerCA3PC_CA3BC    = lowerScale * initGuess[14]; double upperCA3PC_CA3BC    = 3.0 / 0.118; // 3.1 reach AP;
        double lowerCA3PC_CA3BCCCK = lowerScale * initGuess[15]; double upperCA3PC_CA3BCCCK = 4.7 / 0.364; // 4.8 reach AP;
        double lowerCA3PC_CA3BisC  = lowerScale * initGuess[16]; double upperCA3PC_CA3BisC  = 3.9 / 0.145; // 4.0 reach AP;
        double lowerCA3PC_CA3MFA   = lowerScale * initGuess[17]; double upperCA3PC_CA3MFA   = 5.9 / 0.529;  // 6.0 reach AP;
        double lowerCA3PC_CA3OLM   = lowerScale * initGuess[18]; double upperCA3PC_CA3OLM   = 1.7 / 0.112; // 1.8 reach AP;
        double lowerCA3PC_CA3TL    = lowerScale * initGuess[19]; double upperCA3PC_CA3TL    = 1.5 / 0.0268; // 1.6 reach AP;


        // --------------------------- CA3_AAC as PRE -------------------------- (index 19)
        double lowerCA3AAC_CA3PC = lowerScale * initGuess[20];  double upperCA3AAC_CA3PC = upperScale * initGuess[20];


        // --------------------------- CA3_BC as PRE --------------------------- (indices 20..24)
        double lowerCA3BC_CA3PC    = lowerScale * initGuess[21]; double upperCA3BC_CA3PC    = upperScale * initGuess[21];
        double lowerCA3BC_CA3BC    = lowerScale * initGuess[22]; double upperCA3BC_CA3BC    = upperScale * initGuess[22];
        double lowerCA3BC_CA3BCCCK = lowerScale * initGuess[23]; double upperCA3BC_CA3BCCCK = upperScale * initGuess[23];
        double lowerCA3BC_CA3BisC  = lowerScale * initGuess[24]; double upperCA3BC_CA3BisC  = upperScale * initGuess[24];
        double lowerCA3BC_CA3MFA   = lowerScale * initGuess[25]; double upperCA3BC_CA3MFA   = upperScale * initGuess[25];


        // --------------------------- CA3_BCCCK as PRE ------------------------ (indices 25..30)
        double lowerCA3BCCCK_CA3PC    = lowerScale * initGuess[26]; double upperCA3BCCCK_CA3PC    = upperScale * initGuess[26];
        double lowerCA3BCCCK_CA3AAC   = lowerScale * initGuess[27]; double upperCA3BCCCK_CA3AAC   = upperScale * initGuess[27];
        double lowerCA3BCCCK_CA3BC    = lowerScale * initGuess[28]; double upperCA3BCCCK_CA3BC    = upperScale * initGuess[28];
        double lowerCA3BCCCK_CA3BCCCK = lowerScale * initGuess[29]; double upperCA3BCCCK_CA3BCCCK = upperScale * initGuess[29];
        double lowerCA3BCCCK_CA3BisC  = lowerScale * initGuess[30]; double upperCA3BCCCK_CA3BisC  = upperScale * initGuess[30];
        double lowerCA3BCCCK_CA3MFA   = lowerScale * initGuess[31]; double upperCA3BCCCK_CA3MFA   = upperScale * initGuess[31];

        // --------------------------- CA3_BisC as PRE ------------------------- (indices 31..38)
        double lowerCA3BisC_CA3PC    = lowerScale * initGuess[32]; double upperCA3BisC_CA3PC    = upperScale * initGuess[32];// 1.5*init
        double lowerCA3BisC_CA3AAC   = lowerScale * initGuess[33]; double upperCA3BisC_CA3AAC   = upperScale * initGuess[33];
        double lowerCA3BisC_CA3BC    = lowerScale * initGuess[34]; double upperCA3BisC_CA3BC    = upperScale * initGuess[34];
        double lowerCA3BisC_CA3BCCCK = lowerScale * initGuess[35]; double upperCA3BisC_CA3BCCCK = upperScale * initGuess[35];
        double lowerCA3BisC_CA3BisC  = lowerScale * initGuess[36]; double upperCA3BisC_CA3BisC  = upperScale * initGuess[36];
        double lowerCA3BisC_CA3MFA   = lowerScale * initGuess[37]; double upperCA3BisC_CA3MFA   = upperScale * initGuess[37];
        double lowerCA3BisC_CA3OLM   = lowerScale * initGuess[38]; double upperCA3BisC_CA3OLM   = upperScale * initGuess[38];
        double lowerCA3BisC_CA3TL    = lowerScale * initGuess[39]; double upperCA3BisC_CA3TL    = upperScale * initGuess[39];


        // --------------------------- CA3_MFA as PRE -------------------------- (indices 39..43)
        double lowerCA3MFA_CA3PC    = lowerScale * initGuess[40]; double upperCA3MFA_CA3PC    = upperScale * initGuess[40];
        double lowerCA3MFA_CA3BC    = lowerScale * initGuess[41]; double upperCA3MFA_CA3BC    = upperScale * initGuess[41];
        double lowerCA3MFA_CA3BCCCK = lowerScale * initGuess[42]; double upperCA3MFA_CA3BCCCK = upperScale * initGuess[42];
        double lowerCA3MFA_CA3BisC  = lowerScale * initGuess[43]; double upperCA3MFA_CA3BisC  = upperScale * initGuess[43];
        double lowerCA3MFA_CA3MFA   = lowerScale * initGuess[44]; double upperCA3MFA_CA3MFA   = upperScale * initGuess[44];


        // --------------------------- CA3_OLM as PRE -------------------------- (indices 44..51)
        double lowerCA3OLM_CA3PC    = lowerScale * initGuess[45]; double upperCA3OLM_CA3PC    = upperScale * initGuess[45];
        double lowerCA3OLM_CA3AAC   = lowerScale * initGuess[46]; double upperCA3OLM_CA3AAC   = upperScale * initGuess[46];
        double lowerCA3OLM_CA3BC    = lowerScale * initGuess[47]; double upperCA3OLM_CA3BC    = upperScale * initGuess[47];
        double lowerCA3OLM_CA3BCCCK = lowerScale * initGuess[48]; double upperCA3OLM_CA3BCCCK = upperScale * initGuess[48];
        double lowerCA3OLM_CA3BisC  = lowerScale * initGuess[49]; double upperCA3OLM_CA3BisC  = upperScale * initGuess[49];
        double lowerCA3OLM_CA3MFA   = lowerScale * initGuess[50]; double upperCA3OLM_CA3MFA   = upperScale * initGuess[50];
        double lowerCA3OLM_CA3OLM   = lowerScale * initGuess[51]; double upperCA3OLM_CA3OLM   = upperScale * initGuess[51];
        double lowerCA3OLM_CA3TL    = lowerScale * initGuess[52]; double upperCA3OLM_CA3TL    = upperScale * initGuess[52];


        // --------------------------- CA3_TL as PRE --------------------------- (indices 52..59)
        double lowerCA3TL_CA3PC    = lowerScale * initGuess[53]; double upperCA3TL_CA3PC    = upperScale * initGuess[53];// 1.5*init
        double lowerCA3TL_CA3AAC   = lowerScale * initGuess[54]; double upperCA3TL_CA3AAC   = upperScale * initGuess[54];
        double lowerCA3TL_CA3BC    = lowerScale * initGuess[55]; double upperCA3TL_CA3BC    = upperScale * initGuess[55];
        double lowerCA3TL_CA3BCCCK = lowerScale * initGuess[56]; double upperCA3TL_CA3BCCCK = upperScale * initGuess[56];
        double lowerCA3TL_CA3BisC  = lowerScale * initGuess[57]; double upperCA3TL_CA3BisC  = upperScale * initGuess[57];
        double lowerCA3TL_CA3MFA   = lowerScale * initGuess[58]; double upperCA3TL_CA3MFA   = upperScale * initGuess[58];
        double lowerCA3TL_CA3OLM   = lowerScale * initGuess[59]; double upperCA3TL_CA3OLM   = upperScale * initGuess[59];
        double lowerCA3TL_CA3TL    = lowerScale * initGuess[60]; double upperCA3TL_CA3TL    = upperScale * initGuess[60];
              
        // ============================================================================
        // Pack lower bounds and upper bounds with the same order
        // ============================================================================

        std::vector<double> lowerBounds = {
            // EC_LEC (0..2)
            lowerLEC_CA3PC, lowerLEC_CA3AAC, lowerLEC_CA3BC,
            // EC_MEC (3..5)
            lowerMEC_CA3PC, lowerMEC_CA3AAC, lowerMEC_CA3BC,
            // DG_GC (6..11)
            lowerDGGC_CA3PC, lowerDGGC_CA3AAC, lowerDGGC_CA3BC, lowerDGGC_CA3BCCCK, lowerDGGC_CA3BisC, lowerDGGC_CA3MFA,
            // CA3_PC (12..19)
            lowerCA3PC_CA3PC, lowerCA3PC_CA3AAC, lowerCA3PC_CA3BC, lowerCA3PC_CA3BCCCK, lowerCA3PC_CA3BisC, lowerCA3PC_CA3MFA, lowerCA3PC_CA3OLM, lowerCA3PC_CA3TL,
            // CA3_AAC (20)
            lowerCA3AAC_CA3PC,
            // CA3_BC (21..25)
            lowerCA3BC_CA3PC, lowerCA3BC_CA3BC, lowerCA3BC_CA3BCCCK, lowerCA3BC_CA3BisC, lowerCA3BC_CA3MFA,
            // CA3_BCCCK (26..31)
            lowerCA3BCCCK_CA3PC, lowerCA3BCCCK_CA3AAC, lowerCA3BCCCK_CA3BC, lowerCA3BCCCK_CA3BCCCK, lowerCA3BCCCK_CA3BisC, lowerCA3BCCCK_CA3MFA,
            // CA3_BisC (32..39)
            lowerCA3BisC_CA3PC, lowerCA3BisC_CA3AAC, lowerCA3BisC_CA3BC, lowerCA3BisC_CA3BCCCK, lowerCA3BisC_CA3BisC, lowerCA3BisC_CA3MFA, lowerCA3BisC_CA3OLM, lowerCA3BisC_CA3TL,
            // CA3_MFA (40..44)
            lowerCA3MFA_CA3PC, lowerCA3MFA_CA3BC, lowerCA3MFA_CA3BCCCK, lowerCA3MFA_CA3BisC, lowerCA3MFA_CA3MFA,
            // CA3_OLM (45..52)
            lowerCA3OLM_CA3PC, lowerCA3OLM_CA3AAC, lowerCA3OLM_CA3BC, lowerCA3OLM_CA3BCCCK, lowerCA3OLM_CA3BisC, lowerCA3OLM_CA3MFA, lowerCA3OLM_CA3OLM, lowerCA3OLM_CA3TL,
            // CA3_TL (53..60)
            lowerCA3TL_CA3PC, lowerCA3TL_CA3AAC, lowerCA3TL_CA3BC, lowerCA3TL_CA3BCCCK, lowerCA3TL_CA3BisC, lowerCA3TL_CA3MFA, lowerCA3TL_CA3OLM, lowerCA3TL_CA3TL
        };

        std::vector<double> upperBounds = {
            // EC_LEC (0..2)
            upperLEC_CA3PC, upperLEC_CA3AAC, upperLEC_CA3BC,
            // EC_MEC (3..5)
            upperMEC_CA3PC, upperMEC_CA3AAC, upperMEC_CA3BC,
            // DG_GC (6..11)
            upperDGGC_CA3PC, upperDGGC_CA3AAC, upperDGGC_CA3BC, upperDGGC_CA3BCCCK, upperDGGC_CA3BisC, upperDGGC_CA3MFA,
            // CA3_PC (12..19)
            upperCA3PC_CA3PC, upperCA3PC_CA3AAC, upperCA3PC_CA3BC, upperCA3PC_CA3BCCCK, upperCA3PC_CA3BisC, upperCA3PC_CA3MFA, upperCA3PC_CA3OLM, upperCA3PC_CA3TL,
            // CA3_AAC (20)
            upperCA3AAC_CA3PC,
            // CA3_BC (21..25)
            upperCA3BC_CA3PC, upperCA3BC_CA3BC, upperCA3BC_CA3BCCCK, upperCA3BC_CA3BisC, upperCA3BC_CA3MFA,
            // CA3_BCCCK (26..31)
            upperCA3BCCCK_CA3PC, upperCA3BCCCK_CA3AAC, upperCA3BCCCK_CA3BC, upperCA3BCCCK_CA3BCCCK, upperCA3BCCCK_CA3BisC, upperCA3BCCCK_CA3MFA,
            // CA3_BisC (32..39)
            upperCA3BisC_CA3PC, upperCA3BisC_CA3AAC, upperCA3BisC_CA3BC, upperCA3BisC_CA3BCCCK, upperCA3BisC_CA3BisC, upperCA3BisC_CA3MFA, upperCA3BisC_CA3OLM, upperCA3BisC_CA3TL,
            // CA3_MFA (40..44)
            upperCA3MFA_CA3PC, upperCA3MFA_CA3BC, upperCA3MFA_CA3BCCCK, upperCA3MFA_CA3BisC, upperCA3MFA_CA3MFA,
            // CA3_OLM (45..52)
            upperCA3OLM_CA3PC, upperCA3OLM_CA3AAC, upperCA3OLM_CA3BC, upperCA3OLM_CA3BCCCK, upperCA3OLM_CA3BisC, upperCA3OLM_CA3MFA, upperCA3OLM_CA3OLM, upperCA3OLM_CA3TL,
            // CA3_TL (53..60)
            upperCA3TL_CA3PC, upperCA3TL_CA3AAC, upperCA3TL_CA3BC, upperCA3TL_CA3BCCCK, upperCA3TL_CA3BisC, upperCA3TL_CA3MFA, upperCA3TL_CA3OLM, upperCA3TL_CA3TL
        };
        
        resetNMBestSoFarCache();
        
        std::vector<std::vector<std::vector<double>>> allSimplexes;
        // add
        std::vector<std::vector<double>>  allInitVals; 
        // ####################################################
        // ** EI Initialization
        // ####################################################
        
        // Defined the selected vertex for EI
        opt::ProgressiveEI::SelectReferenceVertex(inputVertices[0]); // use the second one [1] or first one [0]
        
        // Indicate exc and inh connections (**should be the same order as 'CA3ConnectionNames' instead of weight matrix!)
        opt::ProgressiveEI::RegisterNeuronType("CA3_PC",    lowerCA3PC,    upperCA3PC,    {0,1,2,3},     {4,5,6,7,8,9,10});
        opt::ProgressiveEI::RegisterNeuronType("CA3_AAC",   lowerCA3AAC,   upperCA3AAC,   {11,12,13,14}, {15,16,17,18});
        opt::ProgressiveEI::RegisterNeuronType("CA3_BC",    lowerCA3BC,    upperCA3BC,    {19,20,21,22}, {23,24,25,26,27,28});
        opt::ProgressiveEI::RegisterNeuronType("CA3_BCCCK", lowerCA3BCCCK, upperCA3BCCCK, {29,30},       {31,32,33,34,35,36});
        opt::ProgressiveEI::RegisterNeuronType("CA3_BisC",  lowerCA3BisC, upperCA3BisC,   {37,38},       {39,40,41,42,43,44});
        opt::ProgressiveEI::RegisterNeuronType("CA3_MFA",   lowerCA3MFA,  upperCA3MFA,    {45,46},       {47,48,49,50,51,52});
        opt::ProgressiveEI::RegisterNeuronType("CA3_OLM",   lowerCA3OLM,  upperCA3OLM,    {53},          {54,55,56});
        opt::ProgressiveEI::RegisterNeuronType("CA3_TL",    lowerCA3TL,   upperCA3TL,     {57},          {58,59,60});

        
        const std::vector<double>& x0 = inputVertices[0];
        std::cout << "Running baseline objective at x0 (with FR log as NM iter 1)..." << std::endl;
        double baselineErr = experiment.objectiveFunction(x0, false);
        logNMInitialVertexFromCpp(1, x0, baselineErr);
        
        std::cout << "Baseline complete. Error = " << baselineErr << std::endl;
      
      // -------------------------------------------------------------
      // Progressive Gradient based shifted simplex generation
      // -------------------------------------------------------------
       std::cout << "Generating initial simplex (EI-shift, progressive)..." << std::endl;

       double shiftDelta;// could be large, test
      
      
       auto init_evaluator = [&experiment](const std::vector<double>& p, bool) -> double {
            return experiment.objectiveFunction(p, false);
      };

      // Start simplex and values with x0 baseline (already computed above)
      std::vector<std::vector<double>> progressiveSimplex;
      progressiveSimplex.reserve(numVertices);
      progressiveSimplex.push_back(inputVertices[0]); // x0

      std::vector<double> initObjValues;
      initObjValues.reserve(numVertices);
      initObjValues.push_back(baselineErr);// f(x0) computed once

      for (int v = 1; v < numVertices; ++v) {
          std::vector<std::vector<double>> stepVerts;
          std::vector<double> stepVals;

          generateVertices_GDshift(
              init_evaluator,
              progressiveSimplex,        // current simplex
              static_cast<int>(progressiveSimplex.size()) + 1, // extend by 1
              seed + v,
              lowerBounds, upperBounds,
              stepVerts, stepVals//,
              //shiftDelta
          );

          // Append exactly the newly-added vertex and its f-value
          progressiveSimplex.push_back(stepVerts.back());
          initObjValues.push_back(stepVals.back());
          logNMInitialVertexFromCpp(1, progressiveSimplex.back(), initObjValues.back());
      }
 
      // Hand to NM: 1:1 alignment, so NM will NOT re-evaluate
      allSimplexes.push_back(progressiveSimplex);
      allInitVals.push_back(initObjValues);

      saveVerticesToCSV(progressiveSimplex, "initialSimplexCA3_Gradient_Shift.csv");// write down the initial simplex as .csv file
      std::cout << "Initial simplex generated successfully (Gradient-Shift)." << std::endl;
        
        // ####################################################
        // ** Gradient iniialization END
        // ####################################################


        // ####################################################
        // ** Old Initialization - random
        // ####################################################
/*
        std::cout << "Generating initial simplex..." << std::endl;
        
        auto initialSimplex = generateVertices(inputVertices, numVertices, seed, lowerBounds, upperBounds);
        
        allSimplexes.push_back(initialSimplex);
        
        std::cout << "Initial simplex generated successfully." << std::endl;
        
        // Save the simplex to CSV.
        saveVerticesToCSV(initialSimplex, "initialSimplexDG_uniform.csv");// method1
        //saveVerticesToCSV(initialSimplex, "initialSimplexDG_uniform_3.0x,noMC.csv");// method2
        
        std::cout << "CSV file saved successfully." << std::endl;
   */     
        // ####################################################
        // ** Old Initialization END - random
        // ####################################################
        
        // -------------------------------
        // Start optimization
        // -------------------------------
        double bestObjective = std::numeric_limits<double>::infinity();
        std::vector<double> bestSolution;

        std::cout << "Starting SINGLE-thread Nelder-Mead optimization..." << std::endl;

        auto func = [&experiment](const std::vector<double>& params, bool output) {
            return experiment.objectiveFunction(params, output);
        };

        // Use the first simplex you already created (Gradient-shift progressive)
        if (allSimplexes.empty() || allInitVals.empty()) {
            std::cerr << "Error: initial simplex or init values missing." << std::endl;
            return 1;
        }

        // IMPORTANT: pass &allInitVals[0] so NM won't re-evaluate those vertices
        auto optimizedParams = nelderMead(
            func,
            allSimplexes[0],
            lowerBounds,
            upperBounds,
            tolerance,
            maxIterations,
            &allInitVals[0]
        );

        bestObjective = func(optimizedParams, false);
        bestSolution  = optimizedParams;
       
       } // int main end {

    catch (const std::exception& e) {
        std::cerr << "Exception occurred: " << e.what() << std::endl;
        return 1;
    }
    
    std::cout << "Program completed successfully." << std::endl;
    return 0;
}
