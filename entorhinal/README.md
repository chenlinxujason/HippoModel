# Entorhinal inputs

## Medial entorhinal cortex (MEC) spike train input

Use the [MEC generator](../README.md#generate-mec-spike-trains) to simulate the trajectory and generate grid cell spike trains for layers II and III. See [Connectivity and spike files](../README.md#connectivity-and-spike-files) for the DG, CA3 and CA1 inputs.

## Generate LEC Poisson spike trains

The [model](https://pmc.ncbi.nlm.nih.gov/articles/PMC13738966/) uses a homogeneous Poisson process for each lateral entorhinal cortex (LEC) neuron. Each neuron has a fixed mean firing rate, independent of the trajectory. For DG, follow the [TOML example](../README.md#lec-poisson-input) to set this rate without editing C++.

| LEC input | Neurons at the study scale | How HippoModel uses the spikes |
| --- | ---: | --- |
| Layer II (`EC_LEC`) | 46,000 | DG generates spikes or reads a recording. CA3 replays the layer II spike file from DG Run. |
| Layer III (`EC_LEC3`) | 119,000 | CA1 reads a separate recording from `[inputs.CA1.EC_LEC3].file`. |

[CARLsim6 Tutorial 7](https://uci-carl.github.io/CARLsim6/tut7_pti.html) shows how to create a spike generator group. [Tutorial 9](https://uci-carl.github.io/CARLsim6/tut9_dastdp.html) shows how to assign a Poisson rate. The following C++ example assumes an existing CARLsim instance named `sim` and a neuron count `numLEC` from the connectivity HDF5.

```cpp
const int lec = sim.createSpikeGeneratorGroup("EC_LEC", numLEC, EXCITATORY_NEURON);
// Define the postsynaptic groups and their connections to the LEC input here.
sim.setupNetwork();

PoissonRate rates(numLEC);
rates.setRates(2.1f);  // Hz per neuron
sim.setSpikeRate(lec, &rates);
sim.setSpikeMonitor(lec, "results/spk_EC_LEC.dat");
sim.runNetwork(40, 0);
```

Create `results/` before running and keep `rates` alive throughout the simulation. The example records 40 seconds. Choose a duration that covers the downstream simulation or optimization interval. For a layer III recording, use `EC_LEC3`, the matching layer III neuron count and a distinct filename such as `results/spk_EC_LEC3.dat`.

HippoModel already creates the layer II group in [DGModelSetup.cpp](../network/src/region/DG/DGModelSetup.cpp) and assigns its rate in [DGNetworkBuilder.cpp](../network/src/network/DGNetworkBuilder.cpp). The current CA3 and CA1 configurations require `file` for LEC inputs. To replay the same random spike times across evaluations, use a saved recording.

## Reference recordings

The original spike recordings are external data. A new Poisson realization can have the same mean rate and different spike times. The [Run and Optimize configurations](../network/config/) resolve relative paths from the directory where you launch the program. Use the following names when placing files or symbolic links in `HippoModel/network/inputs/`.

| Step 1 path | Original recording | Neurons | Bytes | Last spike (ms) |
| --- | --- | ---: | ---: | ---: |
| `inputs/LEC2.dat` | `spk_EC_LEC_1200sec.dat` | 46,000 | 927,360,932 | 1,199,999 |
| `inputs/MEC2.dat` | `MEC_66000cells_1200.0sec…MCscale5.dat` | 66,000 | 1,347,598,788 | 1,199,990 |
| `inputs/MEC3.dat` | `MEC_128000cells_1200.0sec…MCscale5.dat` | 128,000 | 2,613,682,900 | 1,199,995 |
| `inputs/LEC3.dat` | `spk_EC_LEC3.dat` | 119,000 expected | — | — |

The reference set lacks the original layer III LEC recording for CA1. The [candidate below](#related-workstation-files) has the expected neuron count, but its provenance is unconfirmed.

With the corresponding monitors enabled, DG Run records layer II EC activity to `results/spk_EC_LEC.dat` and `results/spk_EC_MEC.dat` for CA3. Keep the original recordings in `inputs/` because a new DG run overwrites these output files. The asterisk in the original MEC3 filename is literal. Quote the filename when creating a symbolic link.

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
