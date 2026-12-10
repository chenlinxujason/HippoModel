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
//#include "../Nelder_Mead_Opt_GD.h"//include EI operation, and do reparameterization, record 'label' to identify excitatory and inhibitory connections
//#include "../Nelder_Mead_Opt_Standard.h"//no EI operation, and do reparameterization, record 'label' to identify excitatory and inhibitory connections

//#include "../Nelder_Mead_Opt_QG.h"//Include Nelder_Mead function with QG

#include "../generateVerticesCA1.h" // include function that generate vertices with both log uniform (random and +/-30%) and EI-shifted

#include <cassert>  // Include this for capturing error message
#include <random> // Include this to generate random initial guess values

namespace hippomodel {
    std::map<std::string, float> initial_scaling_factors;
}

// File name
//const std::string FILE_NAME = "connectivity/CA1EC_scale2_DGMC_scale5_data_divergence_scale10.h5";//scale 10
const std::string FILE_NAME = "connectivity/CA1_ECscale2_data_divergence_scale500.h5";//scale 500

// Global variable to access connectivity
std::map<std::string, std::map<std::string, std::map<int, std::vector<int>>>> map_bigcon;
std::map<std::string, int> map_IDoffset;
std::map<std::string, std::map<std::string, float>> map_weight;
std::map<int, std::vector<int>> bigcon;

// Global variable for CA1PC and neuroGroupTypes
std::map<int, int> neuronGroupTypes;
//std::vector<float> locs_y_CA1PC;

// Global variable - seperate CA3PC as a, b and c (ab looks fine, only need c)
//std::vector<int> IDs_ab;  
std::vector<int> IDs_a; 
std::vector<int> IDs_b; 
std::vector<int> IDs_c;

// Defined the target value and acceptable ranges 
// targeted values are the mean value from all reported mean firing rate (freely moving rats)
// upper and lower bounds are minimum and maximal values from all literatures. Can found from 'Synaptic variable check - Firing rate'
const float targetMeanCA1PC = 2.6f; //1.7 or 1.9; but we could make it larger:try 2.6
const float targetMeanCA1AAC = 7.85f; //
const float targetMeanCA1BC = 18.1f; //
const float targetMeanCA1BCCCK = 25.24f; //
const float targetMeanCA1BisC = 30.42f;// average across (56.7+20.9+18.7+23.6+32.2)
const float targetMeanCA1OLM = 17.3f; //
const float targetMeanCA1TL = 19.0f; //
const float targetMeanCA1NG = 8.0f; // 8.0 theta 

double upperCA1PC = 3.59f; double lowerCA1PC = 2.5f;//2.5-3.59
double upperCA1AAC = 8.8f; double lowerCA1AAC = 6.9f;
double upperCA1BC = 26.35f; double lowerCA1BC = 10.07f;//10.07
double upperCA1BCCCK = 35.18f; double lowerCA1BCCCK = 15.3f; //upperCA1BCCCK = 35.18f; double lowerCA1BCCCK = 15.3f; could increase upper to be > 36.72 for hybrid
double upperCA1BisC = 55.0f; double lowerCA1BisC = 18.7f;//18.7 - 56.7(too large)
double upperCA1NG = 30.44f; double lowerCA1NG = 1.0f; // 
double upperCA1OLM = 22.3f; double lowerCA1OLM = 15.3f;
double upperCA1TL = 30.0f; double lowerCA1TL = 7.0f;

const float targetCA1PCcorr = 0.2f;// MAKE UP 0.2

const float targetCA1PCTheta = 0.3f;// MAKE UP
const float targetCA1PCGamma = 0.3f;// MAKE UP

const float targetCA1PCTwoHz = 0.2f;// 0 two-hz

// ============================================================================
// Correlation + Oscillation (PSD) settings 
// ============================================================================
static constexpr double DV_YMIN_MM         = 0.0;
static constexpr double DV_YMAX_MM         = 10.0;
static constexpr int    N_SLICES           = 20;   // 20 slices 
static constexpr int    BIN_MS             = 5;     // 5ms bin size = 200Hz, Nyquist = 100Hz, so we can capture up to 100Hz
//static constexpr int    DOWNSAMPLE_RATIO   = 10;    // downsample 100 times of the principal neuron

// --- Real Data PSD Configuration ---
static const std::string TARGET_PSD_PATH = "/home/song/CARLsim/projects/largescalemodel/Real Data Visualization"; // change it to your file location
static const std::string TARGET_PSD_FILE = "target_CA3PC_PSD_log.txt";// // need recompute! wrong!


// Oscillation band (Hz)
static constexpr double THETA_F1 = 4.0;//try 6
static constexpr double THETA_F2 = 8.0;
//8-12 alhpa; 12-20 beta; 20+ gamma

static constexpr double GAMMA_F1 = 25.0;//try 25
static constexpr double GAMMA_F2 = 55.0;//try 55

static constexpr double REF_F1   = 1.0;
static constexpr double REF_F2   = 60.0;

static constexpr double LOW_F1 = 1.0;
static constexpr double LOW_F2 = 2.0;

// Weighting factors for MSE
static constexpr double WEIGHT_LOW_FREQ = 1.0; // Focus on 1-2 Hz
static constexpr double WEIGHT_THETA    = 1.0; // Focus on 7-10 Hz
static constexpr double WEIGHT_GAMMA    = 1.0; // Focus on 22-35 Hz
static constexpr double WEIGHT_DEFAULT  = 1.0;  // Rest of the spectrum


/*
// Defined the baseline as synaptic weights
float baselineWts[] = {
    // EC_LEC3 (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_NG}
    0.9f, 0.8f, 0.37f, 0.9f, 0.55f,

    // EC_MEC3 (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_NG}
    0.9f, 0.8f, 0.37f, 0.9f, 0.55f,

    // CA3_PC (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_BisC, CA1_OLM, CA1_TL}
    0.255f, 2.72f, 1.42f, 4.52f, 3.89f, 1.27f, 0.647f,

    // CA1_PC (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_BisC, CA1_OLM, CA1_TL}
    1.63f, 7.75f, 2.84f, 12.7f, 5.23f, 1.27f, 0.49f,

    // CA1_AAC (PRE) -> {CA1_PC}
    3.17f,

    // CA1_BC (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_BisC}
    10.72f, 1.8f, 0.947f, 1.88f, 3.47f,

    // CA1_BCCCK (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_BisC}
    10.72f, 1.8f, 0.947f, 1.88f, 3.47f,

    // CA1_BisC (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_BisC, CA1_OLM, CA1_TL}
    1.367f, 1.8f, 1.29f, 1.88f, 0.62f, 1.0f, 0.104f, //1.747f, 0.964f, 0.102f

    // CA1_NG (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_NG}
    4.215f, 1.8f, 0.947f, 1.88f, 3.7f, // 3.65

    // CA1_OLM (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_NG}
    10.72f, 1.8f, 0.947f, 1.88f, 3.7f,

    // CA1_TL (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_BisC, CA1_OLM, CA1_TL}
    0.365f, 1.8f, 1.29f, 1.88f, 0.62f, 0.69f, 0.86f  // 0.102
};
*/

std::map<std::string, float> baselineWts = {
    // EC_LEC3 (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_NG}
    {"LEC3_CA1PC",    0.9f},
    {"LEC3_CA1AAC",   0.8f},
    {"LEC3_CA1BC",    0.37f},
    {"LEC3_CA1BCCCK", 0.9f},
    {"LEC3_CA1NG",    0.55f},
    // EC_MEC3 (PRE) -> same 5
    {"MEC3_CA1PC",    0.9f},
    {"MEC3_CA1AAC",   0.8f},
    {"MEC3_CA1BC",    0.37f},
    {"MEC3_CA1BCCCK", 0.9f},
    {"MEC3_CA1NG",    0.55f},
    // CA3_PC (PRE) -> {PC, AAC, BC, BCCCK, BisC, OLM, TL}
    {"CA3PC_CA1PC",    0.255f},
    {"CA3PC_CA1AAC",   2.72f},
    {"CA3PC_CA1BC",    1.42f},
    {"CA3PC_CA1BCCCK", 4.52f},
    {"CA3PC_CA1BisC",  3.89f},
    {"CA3PC_CA1OLM",   1.27f},
    {"CA3PC_CA1TL",    0.647f},
    // CA1_PC (PRE) -> same 7
    {"CA1PC_CA1PC",    1.63f},
    {"CA1PC_CA1AAC",   7.75f},
    {"CA1PC_CA1BC",    2.84f},
    {"CA1PC_CA1BCCCK", 12.7f},
    {"CA1PC_CA1BisC",  5.23f},
    {"CA1PC_CA1OLM",   1.27f},
    {"CA1PC_CA1TL",    0.49f},
    // CA1_AAC (PRE) -> {CA1_PC}
    {"CA1AAC_CA1PC",   3.17f},
    // CA1_BC (PRE) -> {PC, AAC, BC, BCCCK, BisC}
    {"CA1BC_CA1PC",    10.72f},
    {"CA1BC_CA1AAC",   1.8f},
    {"CA1BC_CA1BC",    0.947f},
    {"CA1BC_CA1BCCCK", 1.88f},
    {"CA1BC_CA1BisC",  3.47f},
    // CA1_BCCCK (PRE) -> same 5
    {"CA1BCCCK_CA1PC",    10.72f},
    {"CA1BCCCK_CA1AAC",   1.8f},
    {"CA1BCCCK_CA1BC",    0.947f},
    {"CA1BCCCK_CA1BCCCK", 1.88f},
    {"CA1BCCCK_CA1BisC",  3.47f},
    // CA1_BisC (PRE) -> {PC, AAC, BC, BCCCK, BisC, OLM, TL}
    {"CA1BisC_CA1PC",    1.367f},
    {"CA1BisC_CA1AAC",   1.8f},
    {"CA1BisC_CA1BC",    1.29f},
    {"CA1BisC_CA1BCCCK", 1.88f},
    {"CA1BisC_CA1BisC",  0.62f},
    {"CA1BisC_CA1OLM",   1.0f},
    {"CA1BisC_CA1TL",    0.104f},
    // CA1_NG (PRE) -> {PC, AAC, BC, BCCCK, NG}
    {"CA1NG_CA1PC",    4.215f},
    {"CA1NG_CA1AAC",   1.8f},
    {"CA1NG_CA1BC",    0.947f},
    {"CA1NG_CA1BCCCK", 1.88f},
    {"CA1NG_CA1NG",    3.7f},
    // CA1_OLM (PRE) -> {PC, AAC, BC, BCCCK, NG}
    {"CA1OLM_CA1PC",    10.72f},
    {"CA1OLM_CA1AAC",   1.8f},
    {"CA1OLM_CA1BC",    0.947f},
    {"CA1OLM_CA1BCCCK", 1.88f},
    {"CA1OLM_CA1NG",    3.7f},
    // CA1_TL (PRE) -> {PC, AAC, BC, BCCCK, BisC, OLM, TL}
    {"CA1TL_CA1PC",    0.365f},
    {"CA1TL_CA1AAC",   1.8f},
    {"CA1TL_CA1BC",    1.29f},
    {"CA1TL_CA1BCCCK", 1.88f},
    {"CA1TL_CA1BisC",  0.62f},
    {"CA1TL_CA1OLM",   0.69f},
    {"CA1TL_CA1TL",    0.86f},
};


/*
float baselineWts[] = {
    // EC_LEC3 (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_NG}
    0.1f, 0.7f, 0.6f, 1.37f, 1.609f,

    // EC_MEC3 (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_NG}
    0.1f, 0.3f, 0.6f, 1.37f, 1.609f,

    // CA3_PC (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_BisC, CA1_OLM, CA1_TL}
    0.08f, 0.9f, 0.719f, 1.022f, 0.37f, 0.9f, 0.08f,

    // CA1_PC (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_BisC, CA1_OLM, CA1_TL}
    0.09f, 0.6f, 0.8f, 0.8f, 0.37f, 0.9f, 0.08f,

    // CA1_AAC (PRE) -> {CA1_PC}
    0.0822f,

    // CA1_BC (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_BisC}
    0.0818f, 0.768f, 0.928f, 0.85f, 0.69f,

    // CA1_BCCCK (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_BisC}
    0.0818f, 0.768f, 0.928f, 0.85f, 0.69f,

    // CA1_BisC (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_BisC, CA1_OLM, CA1_TL}
    0.0965f, 0.0768f, 0.1f, 0.85f, 0.001f, 0.0964f, 0.08f, //1.747f, 0.964f, 0.102f

    // CA1_NG (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_NG}
    0.0365f, 0.768f, 0.15f, 0.25f, 0.003f, // 3.65

    // CA1_OLM (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_NG}
    6.018f, 0.768f, 0.228f, 0.25f, 1.65f,

    // CA1_TL (PRE) -> {CA1_PC, CA1_AAC, CA1_BC, CA1_BCCCK, CA1_BisC, CA1_OLM, CA1_TL}
    0.0365f, 0.768f, 0.236f, 0.85f, 0.069f, 0.4f, 0.001f  // 0.102
};

*/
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
std::vector<float> locs_x_MEC3,    locs_y_MEC3;
std::vector<float> locs_x_LEC3,    locs_y_LEC3;
std::vector<float> locs_x_CA3PC,   locs_y_CA3PC;
std::vector<float> locs_x_CA1PC,   locs_y_CA1PC;
std::vector<float> locs_x_CA1BC,   locs_y_CA1BC;
std::vector<float> locs_x_CA1AAC,  locs_y_CA1AAC;
std::vector<float> locs_x_CA1BCCCK,locs_y_CA1BCCCK;
std::vector<float> locs_x_CA1BisC,locs_y_CA1BisC;
std::vector<float> locs_x_CA1NG, locs_y_CA1NG;
std::vector<float> locs_x_CA1OLM, locs_y_CA1OLM;
std::vector<float> locs_x_CA1TL,  locs_y_CA1TL;

class MyConnection : public ConnectionGenerator {
public:
    MyConnection() {}
    ~MyConnection() {}

    void connect(CARLsim* sim, int srcGrp, int i, int destGrp, int j,
                 float& weight, float& maxWt, float& delay, bool& connected) override {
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
        
        // Adjust synaptic weight based on y-coordinate for CA1 PCs
        if (name_dest == "CA1_PC" || name_src == "CA3_PC") {
            int srcGrpType = neuronGroupTypes[srcGrp];
            float y_max = 10.0f; // dorsal ventral maximal length = 10;

            //float y_coord = locs_y_CA1PC[j - map_IDoffset["CA1_PC"]]; // Adjust index based on offset, wrong
            float y_coord = locs_y_CA1PC[j];// 

            float k = 0;// -0.014*w0; 0
            base_w = w_0 + k * y_coord;
           } 
            else {
            base_w = w_0;
           }

        weight = base_w;// don't need to count repeat
       
        // maxWt = 2.0f;
        // delay  = 1.0f; // fixed delay
        
        // ##############################################################
        // ## Delay: directly from HDF5 soma coordinates (in mm) — safe
        // ##############################################################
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

         if (g == "EC_MEC3") return safe(locs_x_MEC3, locs_y_MEC3);
         else if (g == "EC_LEC3") return safe(locs_x_LEC3, locs_y_LEC3);
         else if (g == "CA3_PC") return safe(locs_x_CA3PC, locs_y_CA3PC);
         else if (g == "CA1_PC") return safe(locs_x_CA1PC, locs_y_CA1PC);
         else if (g == "CA1_AAC") return safe(locs_x_CA1AAC, locs_y_CA1AAC);
         else if (g == "CA1_BC") return safe(locs_x_CA1BC, locs_y_CA1BC);
         else if (g == "CA1_BCCCK") return safe(locs_x_CA1BCCCK, locs_y_CA1BCCCK);
         else if (g == "CA1_BisC") return safe(locs_x_CA1BisC, locs_y_CA1BisC);
         else if (g == "CA1_NG") return safe(locs_x_CA1NG, locs_y_CA1NG);
         else if (g == "CA1_OLM") return safe(locs_x_CA1OLM, locs_y_CA1OLM);
         else if (g == "CA1_TL") return safe(locs_x_CA1TL, locs_y_CA1TL);
  
         if (nan_dbg < 20) {
             std::cout << "[COORDS] UNKNOWN GROUP=" << g << " (gid=" << gid << ")" << std::endl;
             nan_dbg++;
         }
         return {NAN, NAN};
       };

        auto preXY  = getCoords(name_src,  ID_pre);
        auto postXY = getCoords(name_dest, ID_post);

        float x_pre_mm  = preXY.first,  y_pre_mm  = preXY.second;
        float x_post_mm = postXY.first, y_post_mm = postXY.second;

        //float velocity = 0.50f;// old
        
        float velocity = 0.13f;  // default velocity for INs
        if (name_src == "EC_MEC3") {velocity = 0.32f;} // MEC_PC(layer 3) velocity
        else if (name_src == "EC_LEC3") {velocity = 1.36f;} // LEC_PC(layer 3) velocity
        else if (name_src == "CA3_PC") {velocity = 0.25f;}  // CA3 PC Schaffer collateral velocity
        else if (name_src == "CA1_PC") {velocity = 0.34f;} //CA1 PC local 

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

static const std::string NM_LOG_REGION = "CA1";       // "DG", "CA3", or "CA1"
static const int         NM_LOG_SCALE  = 500;        // 10 or 500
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
    TuneParametersNM() : sim("CA1_NMopt_benchmark", GPU_MODE, USER, numGPUs, seed)//,   
    //sgfLEC3("results/spk_EC_LEC3.dat"),
    //sgfMEC3("results/spk_EC_MEC3.dat"),
    //sgfCA3("results/spk_CA3_PC.dat")//sgfCA3("results/spk_CA3_PC_correct_0.9Hz.dat")
    {  // Initialize CARLsim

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
   
   
    //-----------------------------------------------------------------
    // Setup Network
    //-----------------------------------------------------------------
    void setupNetwork() {
        
    // Obtain CA1 SNN number from H5 file
    #include "../getCA1number.h"

	// Loading CA3_PC activity from file
	int EC_LEC3 = sim.createSpikeGeneratorGroup("EC_LEC3", num_EC_LEC3, EXCITATORY_NEURON);
	int EC_MEC3 = sim.createSpikeGeneratorGroup("EC_MEC3", num_EC_MEC3, EXCITATORY_NEURON);
	int CA3_PC = sim.createSpikeGeneratorGroup("CA3_PC", num_CA3_PC, EXCITATORY_NEURON);
	
    // CA1 cells as izikevich
	int CA1_PC = sim.createGroup("CA1_PC", num_CA1_PC, EXCITATORY_NEURON);
	int CA1_AAC = sim.createGroup("CA1_AAC", num_CA1_AAC, INHIBITORY_NEURON);
	int CA1_BC = sim.createGroup("CA1_BC", num_CA1_BC, INHIBITORY_NEURON);
	int CA1_BCCCK = sim.createGroup("CA1_BCCCK", num_CA1_BCCCK, INHIBITORY_NEURON);
	int CA1_BisC = sim.createGroup("CA1_BisC", num_CA1_BisC, INHIBITORY_NEURON);
	int CA1_NG = sim.createGroup("CA1_NG", num_CA1_NG, INHIBITORY_NEURON);
	int CA1_OLM = sim.createGroup("CA1_OLM", num_CA1_OLM, INHIBITORY_NEURON);
	int CA1_TL = sim.createGroup("CA1_TL", num_CA1_TL, INHIBITORY_NEURON);
	
	//sim.setSpikeGenerator(CA3_PC, &sgfCA3);   // fixed CA3.dat spikes
	//sim.setSpikeGenerator(EC_LEC3, &sgfLEC3);   // fixed LEC3.dat spikes
	//sim.setSpikeGenerator(EC_MEC3, &sgfMEC3);   // fixed MEC3.dat spikes
	
	std::cout << "Number of CA3_PC: " << num_CA3_PC << std::endl;
	std::cout << "Number of CA1_PC: " << num_CA1_PC << std::endl;
	std::cout << "Number of CA1_AAC: " << num_CA1_AAC << std::endl;
	std::cout << "Number of CA1_BC: " << num_CA1_BC << std::endl;
	std::cout << "Number of CA1_BCCCK: " << num_CA1_BCCCK << std::endl;
	std::cout << "Number of CA1_BisC: " << num_CA1_BisC << std::endl;
	std::cout << "Number of CA1_NG: " << num_CA1_NG << std::endl;
	std::cout << "Number of CA1_OLM: " << num_CA1_OLM << std::endl;
	std::cout << "Number of CA1_TL: " << num_CA1_TL << std::endl;
	
   //sim.setConductances(true);// COBA
	//sim.setConductances(CA1_PC, 36.68, 0, 95.47, 1.6, 0, 123.08); //ok(CA3PC-CA1PC,CA1BC-CA1PC,type1)
	sim.setConductances(CA1_PC, 3.978, 0, 21.56, 1.6, 0, 123.08); //ok(CA3PC-CA1PC,CA1BC-CA1PC,type1)
	//sim.setConductances(CA1_PC, 3.978, 0, 21.56, 40.317, 0, 301.158); //ok(CA3PC-CA1PC,CA1BC-CA1PC,type1)
	
    sim.setConductances(CA1_AAC, 1.36, 0, 15.65, 15.55, 0, 187.23); //ok(CA3PC-CA1AAC, CA1BC-CA1AAC)

    sim.setConductances(CA1_BC, 1.0, 0, 14.83, 29.4, 0, 250.92);//ok(CA3PC-CA1BC, CA1BisC-CA1BC)

    sim.setConductances(CA1_BCCCK, 1.0, 0, 14.83, 16.6, 0, 192.04);//ok(CA3PC-CA1BCCCK, CA1BC-CA1BCCCK),type2 (modify,correct EPSP shape)

    //sim.setConductances(CA1_BisC, 1.1, 0, 15.06, 33.69, 0, 270.67); //modify,ok(CA1PC-CA3BisC)type1
    sim.setConductances(CA1_BisC, 2.26, 0, 17.67, 32.65, 0, 265.9); //ok(CA3PC-CA1BisC,CA1BisC-CA1BisC)type2
    
    sim.setConductances(CA1_NG, 25.61, 0, 70.44, 3.0, 0, 129.5); //ok(EC-CA1NG,-CA1NG)

    sim.setConductances(CA1_OLM, 4.45, 0, 22.64, 31.6, 0, 261.06); //ok(CA3/CA1PC-CA1OLM, CA1BisC-CA1OLM),modify CA1 OLM
   
    sim.setConductances(CA1_TL, 1.0, 0, 14.83, 17.566, 0, 196.5); //ok(CA3/CA1PC-CA1TL,CA1BC-CA1TL),type1 modify
   
    
    // To be continuted ... //
    //sim.setConductances(CA1_Ivy, 8.3, 0, 48.26, 16.1, 0, 417.5); //
    //sim.setConductances(CA1_Sch, 8.3, 0, 48.26, 16.1, 0, 417.5); //
	

	// set-up network parameters(C,k,Vr,Vt,a,b,Vpeak,Vmin,d)
	sim.setNeuronParameters(CA1_PC, 334.0, 0.0, 1.56, 0.0, -65.77, 0.0, -53.22, 0.0, 0.001, 0.0, 4.0, 0.0, 25.46, 0.0, -60.22, 0.0, 15.0, 0.0);//modified type1, a=0.001,b=4,d=15,vr=-65.77
	//sim.setNeuronParameters(CA1_PC, 334.0, 0.0, 1.56, 0.0, -69.36, 0.0, -53.22, 0.0, 0.001, 0.0, -17.25, 0.0, 25.46, 0.0, -60.22, 0.0, 16.0, 0.0);//modified type1, a=0.001,b=-17.25,d=16
	
    sim.setNeuronParameters(CA1_AAC, 287.0, 0.0, 4.0, 0.0, -65.16, 0.0, -49.04, 0.0, 0.013, 0.0, -4.02, 0.0, 15.13, 0.0, -55.48, 0.0, 38.0, 0.0);// CA1 AAC, type2 ASP, modify vpeak from -0.61 to 15.13 to fix its action potential as its original vpeak<0
	
	sim.setNeuronParameters(CA1_BC, 114.0, 0.0, 1.19, 0.0, -57.63, 0.0, -35.53, 0.0, 0.005, 0.0, 0.22, 0.0, 21.72, 0.0, -48.7, 0.0, 2.0, 0.0);

	sim.setNeuronParameters(CA1_BCCCK, 477.0, 0.0, 2.0, 0.0, -63.1, 0.0, -40.6, 0.0, 0.04, 0.0, -12.2, 0.0, 27.12, 0.0, -56.15, 0.0, 460.0, 0.0);// CA1 BCCCK, type2, modify k,a,Vr so that IPSP shape correct and pattern also correct
	//sim.setNeuronParameters(CA1_BCCCK, 477.0, 0.0, 2.48, 0.0, -63.1, 0.0, -51.93, 0.0, 0.016, 0.0, -12.2, 0.0, 27.12, 0.0, -56.15, 0.0, 460.0, 0.0);// CA1 BCCCK, type2, incorrect IPSP shape
	//sim.setNeuronParameters(CA1_BCCCK, 59.0, 0.0, 1.06, 0.0, -63.18, 0.0, -38.18, 0.0, 0.023, 0.0, -26.87, 0.0, 27.44, 0.0, -53.32, 0.0, 294.0, 0.0);// CA1 BCCCK, type1 incorrect EPSP shape
	
	sim.setNeuronParameters(CA1_BisC, 208.0, 0.0, 3.06, 0.0, -64.94, 0.0, -44.58, 0.0, 0.026, 0.0, 7.36, 0.0, 6.92, 0.0, -51.09, 0.0, 4, 0.0); //CA1 Bistratified type2 modift AP amplitude (avg 51.5)
	//sim.setNeuronParameters(CA1_BisC, 112.0, 0.0, 1.2, 0.0, -64.67, 0.0, -47.67, 0.0, 0.008,0.0, 16.4, 0.0, 3.83, 0.0, -50.2, 0.0, 19.0, 0.0);// modified CA1 BisC(type1),Vth,Vpeak and patterns correct

    sim.setNeuronParameters(CA1_NG, 254.0, 0.0, 2.36, 0.0, -63.33, 0.0, -47.62, 0.0, 0.0075, 0.0, 9.2, 0.0, 10.7, 0.0, -50.78, 0.0, 80, 0.0); //modified CA1 Neurogliaform to avoid undershoot: decrease b to 9.2, then decrease a = 0.0075, increase d = 80
	
	//sim.setNeuronParameters(CA1_OLM, 65.0, 0.0, 0.51, 0.0, -60.04, 0.0, -30.87, 0.0, 0.01, 0.0, 2.39, 0.0, 19.77, 0.0, -52.81, 0.0, 6.0, 0.0);//use CA3 OLM parameters
	//sim.setNeuronParameters(CA1_OLM, 73.0, 0.0, 4.47, 0.0, -60, 0.0, -56.41, 0.0, 0.069, 0.0, 74.3, 0.0, 7.99, 0.0, -58.16, 0.0, 299, 0.0); //CA1 OLM,wrong
	sim.setNeuronParameters(CA1_OLM, 103.0, 0.0, 2.1, 0.0, -60, 0.0, -46.0, 0.0, 0.001, 0.0, 42.0, 0.0, 7.99, 0.0, -58.16, 0.0, 14, 0.0); //modify CA1 OLM
	
	//sim.setNeuronParameters(CA1_TL, 38.0, 0.0, 0.16, 0.0, -60.94, 0.0, -46.19, 0.0, 0.004, 0.0, 2.72, 0.0, -0.92, 0.0, -55.34, 0.0, -3, 0.0);//CA1 Trilaminar, subtype1
    sim.setNeuronParameters(CA1_TL, 45.0, 0.0, 0.16, 0.0, -60.94, 0.0, -46.19, 0.0, 0.001, 0.0, 1, 0.0, -0.92, 0.0, -55.34, 0.0, 3, 0.0);//CA1 Trilaminar, subtype1 modify: decrease a to 0.001 to avoid rebound, and increase C to 45, increase d to 1 to avoid cell become too excitable
	
	
	// Connect neuron groups
    #include "../loadConnectivityCA1_opt_div.h"
    
    // Set userconn after loading the connectivity
    sim.setUserConnectivity(map_bigcon);

    sim.setIntegrationMethod(RUNGE_KUTTA4, 10);
    
    sim.setupNetwork();
    	
    // set Poisson generators
    
    PoissonRate* const poissRate_EC_MEC3 = new PoissonRate(num_EC_MEC3);
    poissRate_EC_MEC3->setRates(2.1f);  // Set firing rate
    sim.setSpikeRate(EC_MEC3, poissRate_EC_MEC3);  

    PoissonRate* const poissRate_EC_LEC3 = new PoissonRate(num_EC_LEC3);
    poissRate_EC_LEC3->setRates(2.1f);  // Set firing rate
    sim.setSpikeRate(EC_LEC3, poissRate_EC_LEC3);  
    
    PoissonRate* const poissRate_CA3_PC = new PoissonRate(num_CA3_PC);
    poissRate_CA3_PC->setRates(0.88f);  // Set firing rate
    sim.setSpikeRate(CA3_PC, poissRate_CA3_PC);  
    
    
    spikeMonCA1PC = sim.setSpikeMonitor(CA1_PC, "NULL");
	spikeMonCA1BC = sim.setSpikeMonitor(CA1_BC, "NULL");
	spikeMonCA1AAC = sim.setSpikeMonitor(CA1_AAC,"NULL");
	spikeMonCA1BCCCK = sim.setSpikeMonitor(CA1_BCCCK, "NULL");
	spikeMonCA1BisC = sim.setSpikeMonitor(CA1_BisC, "NULL");
	spikeMonCA1OLM = sim.setSpikeMonitor(CA1_OLM, "NULL");
	spikeMonCA1TL = sim.setSpikeMonitor(CA1_TL,"NULL");
	spikeMonCA1NG = sim.setSpikeMonitor(CA1_NG,"NULL");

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
       double perCA1PC = perNeuronPercentError(CA1PCFRs, targetMeanCA1PC);
       double perCA1AAC = perNeuronPercentError(CA1AACFRs, targetMeanCA1AAC);
       double perCA1BC = perNeuronPercentError(CA1BCFRs, targetMeanCA1BC);
       double perCA1BCCCK = perNeuronPercentError(CA1BCCCKFRs, targetMeanCA1BCCCK);
       double perCA1BisC = perNeuronPercentError(CA1BisCFRs, targetMeanCA1BisC);
       double perCA1NG = perNeuronPercentError(CA1NGFRs, targetMeanCA1NG);
       double perCA1OLM = perNeuronPercentError(CA1OLMFRs, targetMeanCA1OLM);
       double perCA1TL = perNeuronPercentError(CA1TLFRs, targetMeanCA1TL);

       
       // -----------------------------------------------------------------------
       // Add y-axis slice correlation to the objective 
       // -----------------------------------------------------------------------
       
       //const int N_SLICES = 20;   // 20 slices
       //const int BIN_MS = 10;   // Default 1ms; adjust if needed; For ~2 Hz spiking, a much more stable choice is often 10ms
       
       int T0_MS = 0, T1_MS = 0;

       // Get the spike times for CA1PC
       const auto spikes2D = spikeMonCA1PC->getSpikeVector2D();
       
       // DEBUG
       if (false) {  // change to true to debug once
         int printed = 0;
        for (int n = 0; n < (int)spikes2D.size() && printed < 5; ++n) {
             for (int t : spikes2D[n]) {
                 std::cout << "[CHK] t=" << t
                          << " nid=" << n
                           << " y=" << locs_y_CA1PC[n]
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
               if (last_t <= spikeMonCA1PC->getRecordingTotalTime()) isRelative = true;
               break;
           }
       }

       // If relative → times are 0–10000 ms for a 10 s recording
       if (isRelative) {
           int recLen = spikeMonCA1PC->getRecordingTotalTime();
           T1_MS = recLen;
           T0_MS = std::max(0, recLen - 10000);   // last 1 s: recLen-1000; try 3sec, 3000
       }
       // If absolute → times increase with sim time (e.g., 110000–120000)
       else {
           T1_MS = spikeMonCA1PC->getRecordingStopTime();
           T0_MS = std::max<long>(spikeMonCA1PC->getRecordingLastStartTime(), T1_MS - 10000); 
       }
      
       int T1_sec = T1_MS / 1000; int T0_sec = T0_MS / 1000;//only for output

      // ---------------------------
      // Corr + Rhythm (theta & gamma)
      // ---------------------------
     
      const std::vector<int> noSelection;  // empty => placeholder that replace 'cashed' that is downsampled

      // ---- (1) Correlation -----
      //double corrMeanAbs = dv_slice_corr_meanabs_zerolag(spikeMonCA1PC, locs_y_CA1PC, cached, N_SLICES, BIN_MS, T0_MS, T1_MS); old, sequentially slice
      
      int nShuffle = 3; // shuffle 3 times and get average should be enough
      //double corrMeanAbs = dv_slice_corr_meanabs_zerolag_rand(spikeMonCA1PC, locs_y_CA1PC, cached, N_SLICES, BIN_MS, T0_MS, T1_MS, nShuffle);
      double corrMeanAbs = dv_slice_corr_meanabs_zerolag_rand(spikeMonCA1PC, locs_y_CA1PC, noSelection, N_SLICES, BIN_MS, T0_MS, T1_MS, nShuffle);// no downsampling of CA1PC, correct

      // Ensure maximal corr = 1
      if (!std::isfinite(corrMeanAbs)) corrMeanAbs = 1.0;
      corrMeanAbs = std::max(0.0, std::min(1.0, corrMeanAbs));
      
      // ---------------
      // Lcorr
      // ---------------
      double CorrError = 100.0 * std::abs(corrMeanAbs - targetCA1PCcorr) / targetCA1PCcorr;// percentage error
      //double CorrError = 100.0 * (1.0 - corrMeanAbs);// minimize Corr
      //double CorrError = 100.0 * corrMeanAbs;// maximize Corr

      // ---- (2) Osc -----
      // build global pop time series for PSD (x_global + fs), then theta/gamma ratios ----
      std::vector<double> x_global;
      double fs = 1000.0 / (double)BIN_MS;

      // Build continuous time series
      // Summing all neurons then calculate PSD for the single summed signal, did not do average
      //build_global_pop_timeseries(spikeMonCA1PC, locs_y_CA1PC, cached, N_SLICES, BIN_MS, T0_MS, T1_MS,x_global, fs);
      build_global_pop_timeseries(spikeMonCA1PC, locs_y_CA1PC, noSelection, N_SLICES, BIN_MS, T0_MS, T1_MS,x_global, fs);

      double thetaRatio = RhythmRatio(x_global, fs, THETA_F1, THETA_F2, REF_F1, REF_F2);
      double gammaRatio = RhythmRatio(x_global, fs, GAMMA_F1, GAMMA_F2, REF_F1, REF_F2);
      double TwoHzRatio = RhythmRatio(x_global, fs, LOW_F1, LOW_F2, REF_F1, REF_F2);

      // harden ratios + make two loss terms
      double ThetaError = 100.0;
      double GammaError = 100.0;
      double TwoHzError = 100.0;
      double OscError = 100.0;

      // Percentage error
      if (std::isfinite(thetaRatio)) {
          thetaRatio = std::max(0.0, std::min(1.0, thetaRatio));
          ThetaError = 100.0 * std::abs(thetaRatio - targetCA1PCTheta) / targetCA1PCTheta; //percentage error
      }

      if (std::isfinite(gammaRatio)) {
          gammaRatio = std::max(0.0, std::min(1.0, gammaRatio));
          GammaError = 100.0 * std::abs(gammaRatio - targetCA1PCGamma) / targetCA1PCGamma;//percentage error
      }
      
      if (std::isfinite(TwoHzRatio)) {
          TwoHzRatio = std::max(0.0, std::min(1.0, TwoHzRatio));
          TwoHzError = 100.0 * std::abs(TwoHzRatio - targetCA1PCTwoHz) / targetCA1PCTwoHz;//percentage error
      }
      
      
      //OscError = ThetaError + GammaError + TwoHzNoiseError; //combined theta gamma
      //OscError = ThetaError + TwoHzNoiseError; //Only theta
      //OscError = GammaError + TwoHzNoiseError; //Only gamma
      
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
          std::cout << "CA1PC corr=" << corrMeanAbs
                    << " window=[" << T0_sec << "," << T1_sec << ")s, "
                    //<< "MSE=" << calculatedMSE
                    << ", betaRatio=" << betaRatio
                    << ", gammaRatio=" << gammaRatio
                    << std::endl;
      }

       // include penalty
       double perCA1PC_pen = calculatePenalty(meanCA1PC, lowerCA1PC, upperCA1PC, perCA1PC);
       double perCA1AAC_pen = calculatePenalty(meanCA1AAC, lowerCA1AAC, upperCA1AAC, perCA1AAC);
       double perCA1BC_pen = calculatePenalty(meanCA1BC, lowerCA1BC, upperCA1BC, perCA1BC);
       double perCA1BCCCK_pen = calculatePenalty(meanCA1BCCCK, lowerCA1BCCCK, upperCA1BCCCK, perCA1BCCCK);
       double perCA1BisC_pen = calculatePenalty(meanCA1BisC, lowerCA1BisC, upperCA1BisC, perCA1BisC);
       double perCA1NG_pen = calculatePenalty(meanCA1NG, lowerCA1NG, upperCA1NG, perCA1NG);
       double perCA1OLM_pen = calculatePenalty(meanCA1OLM, lowerCA1OLM, upperCA1OLM, perCA1OLM);
       double perCA1TL_pen = calculatePenalty(meanCA1TL, lowerCA1TL, upperCA1TL, perCA1TL);
       
       std::vector<double> allErrors = { perCA1PC_pen, perCA1BC_pen, perCA1AAC_pen, perCA1BCCCK_pen, 
          perCA1BisC_pen, perCA1NG_pen, perCA1OLM_pen, perCA1TL_pen
       };
       
       std::vector<double> allMeans = {meanCA1PC, meanCA1BC, meanCA1AAC, meanCA1BCCCK, meanCA1BisC, meanCA1NG, meanCA1OLM, meanCA1TL}; 
      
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
        
        // rewind MEC3, LE3 and CA3PC generator so the same spikes replay next iteration
        //sgfMEC3.rewind(static_cast<int>(sim.getSimTime()));
        //sgfLEC3.rewind(static_cast<int>(sim.getSimTime()));
        //sgfCA3.rewind(static_cast<int>(sim.getSimTime()));
        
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
        baselineWeights.resize(CA1ConnectionNames.size());
        for (size_t k = 0; k < CA1ConnectionNames.size(); ++k) {
            baselineWeights[k] = baselineWts[CA1ConnectionNames[k]];
        }
    }
    for (size_t i = 0; i < CA1ConnectionNames.size(); ++i) {
        const double currAbs   = baselineWeights[i];
        const double targetAbs = baselineWts[CA1ConnectionNames[i]] * scaledParams[i];
        const double ratio = (currAbs == 0.0) ? 0.0 : (targetAbs / currAbs);
        sim.scaleWeights(connectionIDs[CA1ConnectionNames[i]], ratio, true);
        baselineWeights[i] = targetAbs;
    }
}
   
  private:
    CARLsim sim;
    bool initialPhaseCompleted = false;  // Flag to track if initial phase has been run
    std::map<std::string, int> connectionIDs;//std::map<std::string,int> connectionID - connectionID["s"] = 4; {s,4}
    
    //######################################
    // Add spike generator from file
    // should comment it out for Poisson
    //######################################
    
    //SpikeGeneratorFromFile sgfMEC3;
    //SpikeGeneratorFromFile sgfLEC3;
    //SpikeGeneratorFromFile sgfCA3; 
    
    // Create nullptr for SpikeMonitor objects
    SpikeMonitor* spikeMonCA1PC = nullptr;
    SpikeMonitor* spikeMonCA1BC = nullptr;
    SpikeMonitor* spikeMonCA1AAC = nullptr;
    SpikeMonitor* spikeMonCA1BCCCK = nullptr;
    SpikeMonitor* spikeMonCA1BisC = nullptr;
    SpikeMonitor* spikeMonCA1OLM = nullptr;
    SpikeMonitor* spikeMonCA1TL = nullptr;
    SpikeMonitor* spikeMonCA1NG = nullptr;
    
    // last measurement (vectors + means) — accessible by objectiveFunction
    std::vector<float> CA1PCFRs, CA1BCFRs, CA1AACFRs, CA1BCCCKFRs, CA1BisCFRs, CA1NGFRs, CA1OLMFRs, CA1TLFRs;
    double meanCA1PC = 0.0, meanCA1BC = 0.0, meanCA1AAC = 0.0, meanCA1BCCCK = 0.0,
       meanCA1BisC = 0.0, meanCA1NG = 0.0, meanCA1OLM = 0.0, meanCA1TL = 0.0;
    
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
    sim.runNetwork(15,0); // 5 sec for benchmark

    // Start recording
    spikeMonCA1PC->startRecording();
    spikeMonCA1BC->startRecording();
    spikeMonCA1AAC->startRecording();
    spikeMonCA1BCCCK->startRecording();
    spikeMonCA1BisC->startRecording();
    spikeMonCA1NG->startRecording();
    spikeMonCA1OLM->startRecording();
    spikeMonCA1TL->startRecording();

    // Measurement period
    sim.runNetwork(10,0);// 10 sec

    // Stop
    spikeMonCA1PC->stopRecording();
    spikeMonCA1BC->stopRecording();
    spikeMonCA1AAC->stopRecording();
    spikeMonCA1BCCCK->stopRecording();
    spikeMonCA1BisC->stopRecording();
    spikeMonCA1NG->stopRecording();
    spikeMonCA1OLM->stopRecording();
    spikeMonCA1TL->stopRecording();
    
    CA1PCFRs    = spikeMonCA1PC->getAllFiringRates();
    CA1BCFRs    = spikeMonCA1BC->getAllFiringRates();
    CA1AACFRs   = spikeMonCA1AAC->getAllFiringRates();
    CA1BCCCKFRs = spikeMonCA1BCCCK->getAllFiringRates();
    CA1BisCFRs = spikeMonCA1BisC->getAllFiringRates();
    CA1NGFRs  = spikeMonCA1NG->getAllFiringRates();
    CA1OLMFRs  = spikeMonCA1OLM->getAllFiringRates();
    CA1TLFRs   = spikeMonCA1TL->getAllFiringRates();

    // Compute means
    meanCA1PC    = calculateMeanFiringRates(CA1PCFRs);
    meanCA1BC    = calculateMeanFiringRates(CA1BCFRs);
    meanCA1AAC   = calculateMeanFiringRates(CA1AACFRs);
    meanCA1BCCCK = calculateMeanFiringRates(CA1BCCCKFRs);
    meanCA1BisC = calculateMeanFiringRates(CA1BisCFRs);
    meanCA1NG  = calculateMeanFiringRates(CA1NGFRs);
    meanCA1OLM  = calculateMeanFiringRates(CA1OLMFRs);
    meanCA1TL   = calculateMeanFiringRates(CA1TLFRs);


    bool lowActivity = (meanCA1PC <= 0.05f); // Threshold of 0.05Hz

    if (publishEI) {
        if (lowActivity) {
            // ONLY update CA1_PC's firing rate in the EI logic
            // This ensures subsequent weight adjustments only target CA1PC connections
            opt::ProgressiveEI::UpdateFiringRate("CA1_PC", meanCA1PC);
            
            // To "don't do other interneurons", we can either NOT update them,
            // or update them with their target values so the optimizer thinks they are fine.
            // Option: Skip others so their weights remain unchanged.
            std::cout << "[EI Logic] Low CA1PC activity detected (" << meanCA1PC 
                      << "Hz). Modifying ONLY CA1_PC connections." << std::endl;
        } else {
        opt::ProgressiveEI::UpdateFiringRate("CA1_PC",    meanCA1PC);
        opt::ProgressiveEI::UpdateFiringRate("CA1_BC",    meanCA1BC);
        opt::ProgressiveEI::UpdateFiringRate("CA1_AAC",   meanCA1AAC);
        opt::ProgressiveEI::UpdateFiringRate("CA1_BCCCK", meanCA1BCCCK);
        opt::ProgressiveEI::UpdateFiringRate("CA1_BisC", meanCA1BisC);
        opt::ProgressiveEI::UpdateFiringRate("CA1_NG",  meanCA1NG);
        opt::ProgressiveEI::UpdateFiringRate("CA1_OLM",  meanCA1OLM);
        opt::ProgressiveEI::UpdateFiringRate("CA1_TL",   meanCA1TL);
    }
 }
    // Reset weights if requested (important to avoid compounding)
   // if (reset) resetWeights(params);

    // Optional print
    std::cout << "[measureFRs] CA1PC="    << meanCA1PC
              << " CA1BC="    << meanCA1BC
              << " CA1AAC="   << meanCA1AAC
              << " CA1BCCCK=" << meanCA1BCCCK
              << " CA1BisC=" << meanCA1BisC
              << " CA1NG="  << meanCA1NG
              << " CA1OLM="  << meanCA1OLM
              << " CA1TL="   << meanCA1TL
              << std::endl;
}

/// Main function
int main() {
    try {
    
        resetNMBestSoFarCache();
        
        std::cout << "Initializing CARLsim..." << std::endl;
        
        TuneParametersNM experiment;
        
        experiment.loadTargetPSD(TARGET_PSD_PATH + "/" + TARGET_PSD_FILE); // call load function
        
        std::cout << "CARLsim initialized successfully." << std::endl;
        
        // Generation target: Total vertices desired (e.g., 60 vertices for a 59-parameter system).
        int numVertices = 60;
        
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
        
        // -------- Define lower and upper bounds -------- // 
        
        const std::vector<double>& initGuess = inputVertices[0];
        size_t numParams = initGuess.size(); 
        
        // Manually define lower and upper bounds for each parameter (PRE-based order).
  
        double lowerScale = 0.009f;
        double upperScale = 15.0f;//25
  
        // EC_LEC3 as PRE  (indices 0..4)
        double lowerLEC3PC   = lowerScale * initGuess[0];  double upperLEC3PC   = upperScale * initGuess[0];
        double lowerLEC3AAC  = lowerScale * initGuess[1];  double upperLEC3AAC  = upperScale * initGuess[1];
        double lowerLEC3BC   = lowerScale * initGuess[2];  double upperLEC3BC   = upperScale * initGuess[2];
        double lowerLEC3CCK  = lowerScale * initGuess[3];  double upperLEC3CCK  = upperScale * initGuess[3];  // BCCCK
        double lowerLEC3NG   = lowerScale * initGuess[4];  double upperLEC3NG   = upperScale * initGuess[4];

        // EC_MEC3 as PRE  (indices 5..9)
        double lowerMEC3PC   = lowerScale * initGuess[5];  double upperMEC3PC   = upperScale * initGuess[5];
        double lowerMEC3AAC  = lowerScale * initGuess[6];  double upperMEC3AAC  = upperScale * initGuess[6];
        double lowerMEC3BC   = lowerScale * initGuess[7];  double upperMEC3BC   = upperScale * initGuess[7];
        double lowerMEC3CCK  = lowerScale * initGuess[8];  double upperMEC3CCK  = upperScale * initGuess[8];  // BCCCK
        double lowerMEC3NG   = lowerScale * initGuess[9];  double upperMEC3NG   = upperScale * initGuess[9];
       
       // CA3_PC as PRE  (indices 10..16)
        double lowerCA3PC_PC  = lowerScale * initGuess[10]; double upperCA3PC_PC  = upperScale * initGuess[10];
        double lowerCA3PC_AAC = lowerScale * initGuess[11]; double upperCA3PC_AAC = upperScale * initGuess[11];
        double lowerCA3PC_BC  = lowerScale * initGuess[12]; double upperCA3PC_BC  = upperScale * initGuess[12];
        double lowerCA3PC_CCK = lowerScale * initGuess[13]; double upperCA3PC_CCK = upperScale * initGuess[13]; // BCCCK
        double lowerCA3PC_BisC= lowerScale * initGuess[14]; double upperCA3PC_BisC= upperScale * initGuess[14];
        double lowerCA3PC_OLM = lowerScale * initGuess[15]; double upperCA3PC_OLM = upperScale * initGuess[15];
        double lowerCA3PC_TL  = lowerScale * initGuess[16]; double upperCA3PC_TL  = upperScale * initGuess[16];

        // CA1_PC as PRE  (indices 17..23)
        double lowerCA1PC_PC  = lowerScale * initGuess[17]; double upperCA1PC_PC  = upperScale * initGuess[17];
        double lowerCA1PC_AAC = lowerScale * initGuess[18]; double upperCA1PC_AAC = upperScale * initGuess[18];
        double lowerCA1PC_BC  = lowerScale * initGuess[19]; double upperCA1PC_BC  = upperScale * initGuess[19];
        double lowerCA1PC_CCK = lowerScale * initGuess[20]; double upperCA1PC_CCK = upperScale * initGuess[20]; // BCCCK
        double lowerCA1PC_BisC= lowerScale * initGuess[21]; double upperCA1PC_BisC= upperScale * initGuess[21];
        double lowerCA1PC_OLM = lowerScale * initGuess[22]; double upperCA1PC_OLM = upperScale * initGuess[22];
        double lowerCA1PC_TL  = lowerScale * initGuess[23]; double upperCA1PC_TL  = upperScale * initGuess[23];

        // CA1_AAC as PRE  (index 24)
        double lowerCA1AAC_PC = lowerScale * initGuess[24]; double upperCA1AAC_PC = upperScale * initGuess[24];

        // CA1_BC as PRE  (indices 25..29)
        double lowerCA1BC_PC  = lowerScale * initGuess[25]; double upperCA1BC_PC  = upperScale * initGuess[25];
        double lowerCA1BC_AAC = lowerScale * initGuess[26]; double upperCA1BC_AAC = upperScale * initGuess[26];
        double lowerCA1BC_BC  = lowerScale * initGuess[27]; double upperCA1BC_BC  = upperScale * initGuess[27];
        double lowerCA1BC_CCK = lowerScale * initGuess[28]; double upperCA1BC_CCK = upperScale * initGuess[28]; // BCCCK
        double lowerCA1BC_BisC= lowerScale * initGuess[29]; double upperCA1BC_BisC= upperScale * initGuess[29];

        // CA1_BCCCK as PRE  (indices 30..34)
        double lowerCA1CCK_PC  = lowerScale * initGuess[30]; double upperCA1CCK_PC  = upperScale * initGuess[30];
        double lowerCA1CCK_AAC = lowerScale * initGuess[31]; double upperCA1CCK_AAC = upperScale * initGuess[31];
        double lowerCA1CCK_BC  = lowerScale * initGuess[32]; double upperCA1CCK_BC  = upperScale * initGuess[32];
        double lowerCA1CCK_CCK = lowerScale * initGuess[33]; double upperCA1CCK_CCK = upperScale * initGuess[33]; // BCCCK
        double lowerCA1CCK_BisC= lowerScale * initGuess[34]; double upperCA1CCK_BisC= upperScale * initGuess[34];

        // CA1_BisC as PRE  (indices 35..41)
        double lowerCA1BisC_PC   = lowerScale * initGuess[35]; double upperCA1BisC_PC  = 1.0 * initGuess[35];
        double lowerCA1BisC_AAC  = lowerScale * initGuess[36]; double upperCA1BisC_AAC  = upperScale * initGuess[36];
        double lowerCA1BisC_BC   = lowerScale * initGuess[37]; double upperCA1BisC_BC   = upperScale * initGuess[37];
        double lowerCA1BisC_CCK  = lowerScale * initGuess[38]; double upperCA1BisC_CCK  = upperScale * initGuess[38]; // BCCCK
        double lowerCA1BisC_BisC = lowerScale * initGuess[39]; double upperCA1BisC_BisC = 1.0 * initGuess[39];// CA1 BisC
        double lowerCA1BisC_OLM  = lowerScale * initGuess[40]; double upperCA1BisC_OLM  = upperScale * initGuess[40];
        double lowerCA1BisC_TL   = lowerScale * initGuess[41]; double upperCA1BisC_TL   = upperScale * initGuess[41];

        // CA1_NG as PRE  (indices 42..46)
        double lowerCA1NG_PC  = lowerScale * initGuess[42]; double upperCA1NG_PC  = upperScale * initGuess[42];
        double lowerCA1NG_AAC = lowerScale * initGuess[43]; double upperCA1NG_AAC = upperScale * initGuess[43];
        double lowerCA1NG_BC  = lowerScale * initGuess[44]; double upperCA1NG_BC  = upperScale * initGuess[44];
        double lowerCA1NG_CCK = lowerScale * initGuess[45]; double upperCA1NG_CCK = upperScale * initGuess[45]; // BCCCK
        double lowerCA1NG_NG  = lowerScale * initGuess[46]; double upperCA1NG_NG  = upperScale * initGuess[46];

        // CA1_OLM as PRE  (indices 47..51)
        double lowerCA1OLM_PC  = lowerScale * initGuess[47]; double upperCA1OLM_PC  = upperScale * initGuess[47];
        double lowerCA1OLM_AAC = lowerScale * initGuess[48]; double upperCA1OLM_AAC = upperScale * initGuess[48];
        double lowerCA1OLM_BC  = lowerScale * initGuess[49]; double upperCA1OLM_BC  = upperScale * initGuess[49];
        double lowerCA1OLM_CCK = lowerScale * initGuess[50]; double upperCA1OLM_CCK = upperScale * initGuess[50]; // BCCCK
        double lowerCA1OLM_NG  = lowerScale * initGuess[51]; double upperCA1OLM_NG  = upperScale * initGuess[51];

        // CA1_TL as PRE  (indices 52..58)
        double lowerCA1TL_PC   = lowerScale * initGuess[52]; double upperCA1TL_PC  = 1.0 * initGuess[52];
        double lowerCA1TL_AAC  = lowerScale * initGuess[53]; double upperCA1TL_AAC  = upperScale * initGuess[53];
        double lowerCA1TL_BC   = lowerScale * initGuess[54]; double upperCA1TL_BC   = upperScale * initGuess[54];
        double lowerCA1TL_CCK  = lowerScale * initGuess[55]; double upperCA1TL_CCK  = upperScale * initGuess[55]; // BCCCK
        double lowerCA1TL_BisC = lowerScale * initGuess[56]; double upperCA1TL_BisC = upperScale * initGuess[56];
        double lowerCA1TL_OLM  = lowerScale * initGuess[57]; double upperCA1TL_OLM  = upperScale * initGuess[57];
        double lowerCA1TL_TL   = lowerScale * initGuess[58]; double upperCA1TL_TL   = 1.0 * initGuess[58];

        // ============================================================================
        // Pack lower bounds and upper bounds with the same order
        // ============================================================================
        std::vector<double> lowerBounds = {
            // EC_LEC3
            lowerLEC3PC, lowerLEC3AAC, lowerLEC3BC, lowerLEC3CCK, lowerLEC3NG,
            // EC_MEC3
            lowerMEC3PC, lowerMEC3AAC, lowerMEC3BC, lowerMEC3CCK, lowerMEC3NG,
            // CA3_PC
            lowerCA3PC_PC, lowerCA3PC_AAC, lowerCA3PC_BC, lowerCA3PC_CCK, lowerCA3PC_BisC, lowerCA3PC_OLM, lowerCA3PC_TL,
            // CA1_PC
            lowerCA1PC_PC, lowerCA1PC_AAC, lowerCA1PC_BC, lowerCA1PC_CCK, lowerCA1PC_BisC, lowerCA1PC_OLM, lowerCA1PC_TL,
            // CA1_AAC
            lowerCA1AAC_PC,
            // CA1_BC
            lowerCA1BC_PC, lowerCA1BC_AAC, lowerCA1BC_BC, lowerCA1BC_CCK, lowerCA1BC_BisC,
            // CA1_BCCCK
            lowerCA1CCK_PC, lowerCA1CCK_AAC, lowerCA1CCK_BC, lowerCA1CCK_CCK, lowerCA1CCK_BisC,
            // CA1_BisC
            lowerCA1BisC_PC, lowerCA1BisC_AAC, lowerCA1BisC_BC, lowerCA1BisC_CCK, lowerCA1BisC_BisC, lowerCA1BisC_OLM, lowerCA1BisC_TL,
            // CA1_NG
            lowerCA1NG_PC, lowerCA1NG_AAC, lowerCA1NG_BC, lowerCA1NG_CCK, lowerCA1NG_NG,
            // CA1_OLM
            lowerCA1OLM_PC, lowerCA1OLM_AAC, lowerCA1OLM_BC, lowerCA1OLM_CCK, lowerCA1OLM_NG,
            // CA1_TL
            lowerCA1TL_PC, lowerCA1TL_AAC, lowerCA1TL_BC, lowerCA1TL_CCK, lowerCA1TL_BisC, lowerCA1TL_OLM, lowerCA1TL_TL
        };

        
        std::vector<double> upperBounds = {
            // EC_LEC3
            upperLEC3PC, upperLEC3AAC, upperLEC3BC, upperLEC3CCK, upperLEC3NG,
            // EC_MEC3
            upperMEC3PC, upperMEC3AAC, upperMEC3BC, upperMEC3CCK, upperMEC3NG,
            // CA3_PC
            upperCA3PC_PC, upperCA3PC_AAC, upperCA3PC_BC, upperCA3PC_CCK, upperCA3PC_BisC, upperCA3PC_OLM, upperCA3PC_TL,
            // CA1_PC
            upperCA1PC_PC, upperCA1PC_AAC, upperCA1PC_BC, upperCA1PC_CCK, upperCA1PC_BisC, upperCA1PC_OLM, upperCA1PC_TL,
            // CA1_AAC
            upperCA1AAC_PC,
            // CA1_BC
            upperCA1BC_PC, upperCA1BC_AAC, upperCA1BC_BC, upperCA1BC_CCK, upperCA1BC_BisC,
            // CA1_BCCCK
            upperCA1CCK_PC, upperCA1CCK_AAC, upperCA1CCK_BC, upperCA1CCK_CCK, upperCA1CCK_BisC,
            // CA1_BisC
            upperCA1BisC_PC, upperCA1BisC_AAC, upperCA1BisC_BC, upperCA1BisC_CCK, upperCA1BisC_BisC, upperCA1BisC_OLM, upperCA1BisC_TL,
            // CA1_NG
            upperCA1NG_PC, upperCA1NG_AAC, upperCA1NG_BC, upperCA1NG_CCK, upperCA1NG_NG,
            // CA1_OLM
            upperCA1OLM_PC, upperCA1OLM_AAC, upperCA1OLM_BC, upperCA1OLM_CCK, upperCA1OLM_NG,
            // CA1_TL
             upperCA1TL_PC, upperCA1TL_AAC, upperCA1TL_BC, upperCA1TL_CCK, upperCA1TL_BisC, upperCA1TL_OLM, upperCA1TL_TL
        };

        resetNMBestSoFarCache();
        
        std::vector<std::vector<std::vector<double>>> allSimplexes;
        // add
        std::vector<std::vector<double>>  allInitVals; 
        
        
        // ####################################################
        // ** Gradient Initialization
        // ####################################################
        
        // Defined the selected vertex for EI
        opt::ProgressiveEI::SelectReferenceVertex(inputVertices[0]); // use the second one [1] or first one [0]
        
       //**!!! Indicate exc and inh connections (should be the same order as 'CA1ConnectionNames' instead of weight matrix!)        
        opt::ProgressiveEI::RegisterNeuronType("CA1_PC",    lowerCA1PC,    upperCA1PC,    {0,1,2,3},     {4,5,6,7,8,9,10});
        opt::ProgressiveEI::RegisterNeuronType("CA1_AAC",   lowerCA1AAC,   upperCA1AAC,   {11,12,13,14}, {15,16,17,18,19,20});
        opt::ProgressiveEI::RegisterNeuronType("CA1_BC",    lowerCA1BC,    upperCA1BC,    {21,22,23,24}, {25,26,27,28,29,30});
        opt::ProgressiveEI::RegisterNeuronType("CA1_BCCCK", lowerCA1BCCCK, upperCA1BCCCK, {31,32,33,34}, {35,36,37,38,39,40});
        opt::ProgressiveEI::RegisterNeuronType("CA1_BisC",  lowerCA1BisC,  upperCA1BisC,  {41,42},       {43,44,45,46});
        opt::ProgressiveEI::RegisterNeuronType("CA1_NG",    lowerCA1NG,    upperCA1NG,    {47,48},       {49,50});
        opt::ProgressiveEI::RegisterNeuronType("CA1_OLM",   lowerCA1OLM,   upperCA1OLM,   {51,52},       {53,54});
        opt::ProgressiveEI::RegisterNeuronType("CA1_TL",    lowerCA1TL,    upperCA1TL,    {55,56},       {57,58});
        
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

      saveVerticesToCSV(progressiveSimplex, "initialSimplexCA1_Gradient_Shift.csv");// write down the initial simplex as .csv file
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
        saveVerticesToCSV(initialSimplex, "initialSimplexCA1_uniform.csv");// method1
        //saveVerticesToCSV(initialSimplex, "initialSimplexCA1_uniform_3.0x,noMC.csv");// method2
        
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
