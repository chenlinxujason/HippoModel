## Small dentate gyrus example

The example runs the full model’s DG executable, `hippomodel_optimize_DG`, linked to the same `hippomodel_core` library. It generates small synthetic inputs locally, measures baseline activity and runs a short Nelder–Mead optimization. Use it to check the workflow from connectivity generation to analysis of the training CSV. Biological calibration requires independent validation.

### Build and run

From the project root, run:

```bash
./example_networks/DG_small/run_example.sh
```

You need Bash, Python 3 for the final table, and the project build dependencies (CMake 3.22 or later, a C++17 compiler, Boost, HDF5, HighFive, OpenMP, zlib and CUDA-enabled userconn CARLsim). The example defaults to CPU simulation. Keep an NVIDIA GPU visible in either mode because CARLsim calls `cudaGetDeviceCount` at startup. The project rejects a `CARLSIM_NO_CUDA` build. [Project build instructions](../README.md#3-configure-and-build)

The build directory defaults to `build_examples/`. You can pass another directory as the script’s first argument. Your account must be able to write to the selected directory because the script configures it with `-DHIPPOMODEL_BUILD_EXAMPLES=ON` on every run. To run on the GPU with the default build directory, use the following command.

```bash
SIM_MODE=GPU ./example_networks/DG_small/run_example.sh
```

The script prepends `CARLSIM_LIB_DIR` to `LD_LIBRARY_PATH` so the executable loads the userconn library. The default directory is `/home/song/CARLsim/userconn/carlsim/lib`. If the loader reports an undefined `setUserConnectivity` symbol, set `CARLSIM_LIB_DIR` to the userconn library directory used at build time. The root CMake file also contains installation-specific compile and link paths.

### Inputs and run sequence

1. The script builds the optimizer and `hippomodel_make_example_DG_data`. The generator is controlled by `HIPPOMODEL_BUILD_EXAMPLES`, enabled by default.
2. With seed 42, the generator writes a fresh `DG_small/runs/<timestamp>_XXXX/data/` directory. The connectivity file `example_DG_scale5000.h5` uses the full-model layout. `IDranges/` stores group ID ranges, `Locs/HC` stores positions, and `Div/<pre>/<post>/<global pre id>` lists postsynaptic IDs. Each presynaptic neuron has a dataset for the pathway, including an empty list when it has no synapses. The filename supplies the scale for `network_scale = "auto"`.
3. The script expands the two templates in `DG_small/config/` with this run’s data paths, output directory and simulation mode. Both use the full model’s DG loss settings and the supplied full-model PSD target in `DG_small/data_static/target_DGGC_PSD_log_last5sec_singleSeg.txt`.
4. The simulation template uses `[dataset].weights_file` to evaluate the single row of `candidates_x0.csv`, with all 67 pathway factors set to 1.0 (`max_iterations = 1`). The optimization template sets `max_iterations = 3`. Initializing the simplex alone requires a baseline and 67 additional vertices, so three iterations involve many more than three evaluations.

The synthetic network has **1,384 cells**. It contains 240 granule cells, 10 mossy cells and two cells in each interneuron group (AAC, BC, BCCCK, HICAP, HIPP, MOPP and TML), plus 460 lateral and 660 medial entorhinal inputs. Most DG populations are about 1/5,000 of their full size. Ten mossy cells correspond to 1/2,500. With five, each would need about 56,000 outputs onto granule cells alone, close to CARLsim’s limit of 65,535 per neuron.

For each pathway and postsynaptic neuron, the generator draws a Poisson synapse count using the mean in-degree measured in the 1/1,000 DG file. Repeated partners count as separate synapses. Presynaptic sampling favors nearby cells along the septotemporal axis with Gaussian weights (standard deviation 1.5 mm). Positions are uniform along that axis (0–10 mm). DG x coordinates are uniform from −1.4 to 1.8 mm, and EC inputs lie at x = 0. The generator rejects a neuron exceeding 65,535 incoming or outgoing synapses. The reference dataset contained 1,526,036 synapses.

Each EC spike file contains 60 s of input in CARLsim format. Each evaluation uses the first 35 s (`Run_Time = 25` to settle and `Measure_Time = 10` to record in `[loss.DG]`), then rewinds both inputs. Each neuron has an independent spike draw per millisecond with probability given by its instantaneous rate divided by 1,000. The mean is 2 Hz with sinusoidal modulation at 8 Hz and depth 0.5. This approximates a theta-modulated Poisson process.

### Read the outputs

Under the run directory, `simulate/DG_training_scale5000/evaluations.csv` contains the all-ones candidate. The corresponding file under `optimize/` has one row per completed objective evaluation, including the weights, nine DG population rates in Hz, GC correlation, oscillation ratios, component errors and total loss. Each directory also has a `metadata.csv` with the targets, `run_time_s` and `measure_time_s`. Use `simulate.log`, `optimize.log` and the optimizer’s logs under `optimize/`, including `DG_FR_and_Error(scale5000).txt`, to trace the run.

The script prints the baseline rates alongside those from the optimization row with the lowest total loss. With the executable already built, a reference CPU run using fixed Nelder–Mead coefficients took 7 min 25 s. The optimizer recorded 75 evaluations. Loss fell from 1,296.4 to 130.0, and all nine best-row rates were within their configured bands.

| DG population | Baseline (Hz) | Lowest-loss row (Hz) |
|---|---:|---:|
| GC | 1.05 | 0.63 |
| MC | 0.00 | 1.32 |
| BC | 17.45 | 22.75 |
| AAC | 253.80 | 21.10 |
| BCCCK | 0.00 | 3.80 |
| HICAP | 2.60 | 2.45 |
| HIPP | 11.45 | 10.60 |
| MOPP | 0.00 | 6.25 |
| TML | 4.05 | 4.60 |

Runtime depends on hardware, and numerical results can differ between CPU and GPU. With only two cells in each interneuron group and a three-iteration search, the example demonstrates how to interpret an evaluation and how the objective changes during optimization.
