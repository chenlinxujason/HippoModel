#pragma once

#include "hippomodel/config/RuntimeConfig.h"

#include <filesystem>
#include <stdexcept>
#include <string>
#include <system_error>

namespace hippomodel {

// Use the same resolved scale as the optimization logger and dataset metadata.
inline std::filesystem::path trainingOutputDirectory(const RuntimeConfig& cfg) {
    if (cfg.network_scale_denominator <= 0) {
        throw std::runtime_error("Training output requires a positive resolved network scale.");
    }
    if (cfg.selected_region.empty() || cfg.paths.output_dir.empty()) {
        throw std::runtime_error("Training output requires a selected region and output_dir.");
    }
    return std::filesystem::path(cfg.paths.output_dir) /
           (cfg.selected_region + "_training_scale" +
            std::to_string(cfg.network_scale_denominator));
}

namespace training_output_detail {

inline std::runtime_error existingDirectoryError(
    const RuntimeConfig& cfg, const std::filesystem::path& directory) {
    return std::runtime_error(
        "Training output path already exists: " + directory.string() +
        ". Choose a different [paths." + cfg.selected_region +
        "].output_dir for this run. Existing training files will not be overwritten.");
}

}  // namespace training_output_detail

// Preflight before resetting optimization logs or building the expensive network.
// Inspect the path itself so a dangling symbolic link also counts as occupied.
inline void requireNewTrainingOutputDirectory(const RuntimeConfig& cfg) {
    const auto directory = trainingOutputDirectory(cfg);
    std::error_code error;
    const auto status = std::filesystem::symlink_status(directory, error);
    if (error && error != std::errc::no_such_file_or_directory) {
        throw std::filesystem::filesystem_error(
            "Unable to inspect training output path", directory, error);
    }
    if (std::filesystem::exists(status)) {
        throw training_output_detail::existingDirectoryError(cfg, directory);
    }
}

// One atomic creation attempt prevents the CSV writer from reusing an existing
// directory, including one created after the workflow's earlier preflight.
inline std::filesystem::path createTrainingOutputDirectory(const RuntimeConfig& cfg) {
    const auto directory = trainingOutputDirectory(cfg);
    std::filesystem::create_directories(directory.parent_path());
    std::error_code error;
    if (!std::filesystem::create_directory(directory, error)) {
        if (!error || error == std::errc::file_exists) {
            throw training_output_detail::existingDirectoryError(cfg, directory);
        }
        throw std::filesystem::filesystem_error(
            "Unable to create training output directory", directory, error);
    }
    return directory;
}

}  // namespace hippomodel
