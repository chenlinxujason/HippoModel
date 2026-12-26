# Medial entorhinal cortex (MEC) spike train input

Use the [MEC generator](../README.md#generate-mec-spike-trains) to simulate the trajectory and generate grid cell spike trains for layers II and III. Supply lateral entorhinal cortex (LEC) spike trains separately. See [Connectivity and spike files](../README.md#connectivity-and-spike-files) for the DG, CA3 and CA1 inputs.

## Reference recordings

The recordings are external data. The [Run and Optimize configurations](../network/config/) resolve relative paths from the directory where you launch the program. Use the following names when placing files or symbolic links in `HippoModel/network/inputs/`.

| Step 1 path | Original recording | Neurons | Bytes | Last spike (ms) |
| --- | --- | ---: | ---: | ---: |
| `inputs/LEC2.dat` | `spk_EC_LEC_1200sec.dat` | 46,000 | 927,360,932 | 1,199,999 |
| `inputs/MEC2.dat` | `MEC_66000cells_1200.0sec…MCscale5.dat` | 66,000 | 1,347,598,788 | 1,199,990 |
| `inputs/MEC3.dat` | `MEC_128000cells_1200.0sec…MCscale5.dat` | 128,000 | 2,613,682,900 | 1,199,995 |
| `inputs/LEC3.dat` | `spk_EC_LEC3.dat` | 119,000 expected | — | — |

CA1 requires a separate layer III LEC recording. The reference set lacks that file. The [candidate below](#related-workstation-files) has the expected neuron count, but its provenance is unconfirmed.

DG Run records layer II EC activity to `results/spk_EC_LEC.dat` and `results/spk_EC_MEC.dat` for CA3. Keep the original recordings in `inputs/` because a new DG run overwrites these output files. The asterisk in the original MEC3 filename is literal. Quote the filename when creating a symbolic link.

## Related workstation files

On the USC Neural Modeling and Interface Lab workstation, the following **candidate** inputs are in a sibling project. These paths are relative to `HippoModel/network/` on that workstation.

| Path from `HippoModel/network/` | Local check |
| --- | --- |
| `../../largescalemodel/connectivity/CA1EC_scale2_DGMC_scale5_data_divergence_scale10.h5` | 120,000 DG granule cells and 25,000 CA3 pyramidal cells |
| `../../largescalemodel/results/spk_EC_LEC.dat` | 46,000 cells, last spike at 39,999 ms |
| `../../largescalemodel/results/spk_EC_LEC3.dat` | 119,000 cells, last spike at 39,999 ms |

The LEC counts match the corresponding 1/10 HDF5 ID ranges. Counts and duration alone do not establish dataset provenance. Confirm the files with the data authors before using them as publication inputs.

## Recording format

The input format used here has a 20-byte header (signature, version and three grid dimensions), followed by pairs of 32-bit integers (time in ms, zero-based neuron ID). The programs compare the header count to the HDF5 group size. The coverage check scans timestamps and rejects incomplete events and out-of-range IDs. This does not prove that a file represents the intended experiment.

For publication, archive the original inputs, their generation parameters, attribution and redistribution terms with a persistent identifier. The [grid-cell scripts](test_GridCell_adjustmean.py) have not been verified to regenerate these exact files. Record the generator revision, trajectory, random seeds, cell selection, layer and firing-rate settings separately for each input. The synthetic DG generator is included in [the small example](../network/example_networks/README.md).
