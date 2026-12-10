#pragma once

#include <cstdint>
#include <string>

namespace hippomodel::examples {

// Writes the small synthetic DG example data (connectivity HDF5, EC input spike files and
// candidates_x0.csv) into output_dir. Returns 0 on success; throws on error.
int makeExampleDGData(const std::string& output_dir, std::uint32_t seed);

}  // namespace hippomodel::examples
