#include "hippomodel/io/InputCoverage.h"

#include <algorithm>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <vector>

namespace hippomodel {

namespace {

int readCount(std::ifstream& in, const std::string& path) {
    static_assert(sizeof(int) == 4 && sizeof(float) == 4, "CARLsim requires 32-bit spike fields");
    if (!in) throw std::runtime_error("Cannot open input spike file: " + path);
    // EC generators use different signatures but share the grid and event layout.
    in.seekg(sizeof(int) + sizeof(float));
    int grid[3];
    if (!in.read(reinterpret_cast<char*>(grid), sizeof(grid)))
        throw std::runtime_error("Incomplete spike header: " + path);
    int count = 1;
    for (int n : grid) {
        if (n <= 0 || n > std::numeric_limits<int>::max() / count)
            throw std::runtime_error("Invalid neuron grid in spike header: " + path);
        count *= n;
    }
    return count;
}

}  // namespace

int spikeNeuronCount(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return readCount(in, path);
}

int lastSpikeTimeMs(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    const int count = readCount(in, path);
    int lastMs = -1;
    std::vector<int> buffer(2 * 65536);
    while (in) {
        in.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size() * sizeof(int)));
        const size_t pairs = static_cast<size_t>(in.gcount()) / (2 * sizeof(int));
        if (in.bad() || in.gcount() % (2 * sizeof(int)) != 0)
            throw std::runtime_error("Unreadable or partial spike record: " + path);
        for (size_t i = 0; i < pairs; ++i) {
            const int id = buffer[2 * i + 1];
            if (id < 0 || id >= count)
                throw std::runtime_error("Spike neuron ID " + std::to_string(id) +
                                         " outside header population in " + path);
            lastMs = std::max(lastMs, buffer[2 * i]);
        }
    }
    return lastMs;
}

void requireInputCoverage(const RuntimeConfig& cfg) {
    const int runS = cfg.evaluation_time.run_time_s;
    const int measureS = cfg.evaluation_time.measure_time_s;
    const long long neededMs = 1000LL * (static_cast<long long>(runS) + measureS);  // Compare file timestamps and evaluation length in milliseconds.
    for (const auto& source : cfg.inputs.sources) {
        if (source.second.poisson_rate_hz) continue;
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
