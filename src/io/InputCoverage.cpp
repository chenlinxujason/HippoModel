#include "hippomodel/io/InputCoverage.h"

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace hippomodel {

int lastSpikeTimeMs(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Cannot open input spike file: " + path);
    in.seekg(4 * sizeof(int) + sizeof(float));   // header: signature, version, grid x/y/z
    int lastMs = -1;
    std::vector<int> buffer(2 * 65536);
    while (in) {
        in.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size() * sizeof(int)));
        const size_t pairs = static_cast<size_t>(in.gcount()) / (2 * sizeof(int));
        for (size_t i = 0; i < pairs; ++i) lastMs = std::max(lastMs, buffer[2 * i]);
    }
    return lastMs;
}

void requireInputCoverage(const RuntimeConfig& cfg) {
    const int runS = cfg.evaluation_time.run_time_s;
    const int measureS = cfg.evaluation_time.measure_time_s;
    const long long neededMs = 1000LL * (static_cast<long long>(runS) + measureS);  // Compare file timestamps and evaluation length in milliseconds.
    for (const auto& source : cfg.inputs.sources) {
        const int lastMs = lastSpikeTimeMs(source.second.file);
        if (static_cast<long long>(lastMs) < neededMs - 1000) {
            throw std::runtime_error("Input " + source.first + " (" + source.second.file + "): last spike at " +
                                     std::to_string(lastMs) + " ms, but one evaluation needs input up to " +
                                     std::to_string(neededMs) + " ms (Run_Time " + std::to_string(runS) +
                                     " s + Measure_Time " + std::to_string(measureS) +
                                     " s). Provide a longer input spike file or shorter times in [loss." +
                                     cfg.selected_region + "].");
        }
    }
}

}  // namespace hippomodel
