#pragma once

#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unistd.h>

namespace hippomodel::unittest {

// Project root, set by unittest/CMakeLists.txt.
inline std::filesystem::path sourceDir() { return HIPPOMODEL_SOURCE_DIR; }

// A new, empty directory under the system temp directory (one per call).
inline std::filesystem::path makeTempDir(const std::string& tag) {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    auto dir = std::filesystem::temp_directory_path() /
               ("hippomodel_unittest_" + tag + "_" + std::to_string(::getpid()) + "_" + std::to_string(stamp));
    std::filesystem::create_directories(dir);
    return dir;
}

inline std::string readText(const std::filesystem::path& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Cannot read " + path.string());
    std::stringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

inline void writeText(const std::filesystem::path& path, const std::string& text) {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("Cannot write " + path.string());
    out << text;
}

inline void replaceAll(std::string& text, const std::string& from, const std::string& to) {
    for (size_t pos = text.find(from); pos != std::string::npos; pos = text.find(from, pos + to.size()))
        text.replace(pos, from.size(), to);
}

// The example configuration (example_networks/DG_small/config/example_DG_<kind>.toml) with
// its relative paths made absolute: generated data in data_dir, outputs in run_dir.
inline std::filesystem::path writeExampleConfig(const std::string& kind,
                                                const std::filesystem::path& data_dir,
                                                const std::filesystem::path& run_dir) {
    const auto example = sourceDir() / "example_networks" / "DG_small";
    std::string text = readText(example / "config" / ("example_DG_" + kind + ".toml"));
    replaceAll(text, "@RUN_DIR@", run_dir.string());
    replaceAll(text, "\"data/", "\"" + data_dir.string() + "/");
    replaceAll(text, "\"data_static/", "\"" + (example / "data_static").string() + "/");
    const auto path = run_dir / ("example_DG_" + kind + ".toml");
    std::filesystem::create_directories(run_dir);
    writeText(path, text);
    return path;
}

}  // namespace hippomodel::unittest
