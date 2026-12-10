# HippoModel

HippoModel is a CARLsim6-based C++ package for running and optimizing large-scale hippocampal spiking neural network models. It currently supports DG, CA3, and CA1 workflows with shared execution, connectivity loading, loss calculation, and Nelder-Mead optimization infrastructure.

This repository is organized so another developer can quickly find where to change neuron parameters, synapse parameters, inputs, connections, optimization targets, and loss settings.

## HippoModel Quick Start Notes

#######################################
## Step 1. Configure your region
#######################################

Run the commands from the project root.

```bash
cd /home/song/CARLsim/projects/largescalemodel_scale10

```
There are two configuration files, one per command. Each launch reads its file, so after a config edit you can go straight to step 3. Replace `<Region>` below with `DG`, `CA3` or `CA1`.

- [config/hippomodel_optimization.toml](config/hippomodel_optimization.toml) is read by `hippomodel_optimize_<Region>`.
- [config/hippomodel_run.toml](config/hippomodel_run.toml) is read by `hippomodel_run_<Region>` (fixed-weight run).

Each command stops with an error if its file contains a setting of the other command.

| Section | File | What to set |
| --- | --- | --- |
| `[paths.<Region>]` | both | Set `connectivity_h5` to the network file. With `network_scale = "auto"`, the output label comes from the filename’s final `_scaleN`. In the optimization file, also set `target_psd_file` to the reference spectrum and `output_dir` to the results directory. |
| `[inputs.<Region>.<population>]` | both | Set each `file` to the spike train for that input population. Inputs must cover the full fixed-weight run or one optimization evaluation (settling plus recording). |
| `[simulation]` | both | Set `seed`. To choose the backend, add `mode = "CPU"` or `mode = "GPU"` (default GPU). Both use the CUDA-enabled userconn build and require a visible NVIDIA GPU. |
| `[run]` | run | Set `run_time` in whole seconds (40 in the supplied file) and `weights`: `"baseline"` runs with the baseline weights, `"optimized"` multiplies them by the scaling factors pasted in `<Region>BaselineWeights.cpp` (see below). |
| `[run.spike_monitor.<Region>]` | run | Set each group to `"DEFAULT"` to write its spike file. Set it to `"NULL"` or omit it to skip recording that group. |
| `[optimizer]` | optimization | Set `tolerance` and `max_iterations`. |
| `[loss.<Region>]` | optimization | For each evaluation, set `Run_Time` (settling) and `Measure_Time` (recording) in whole seconds. Set the population rate targets and bands, correlation and rhythm targets, e.g. `targetMeanDGGC`, `lowerDGGC`, `upperDGGC`, `targetGCcorr` and `targetGCBeta` for DG. A rate key names its group as `<Region><Type>`: `targetMeanCA3BisC` is the target of `CA3_BisC`. |

The weight values of a fixed-weight run are in `src/region/<Region>/<Region>BaselineWeights.cpp`: the baseline weights (`<Region>BaselineWeights()`) and, for `weights = "optimized"`, the scaling factors (`<Region>OptimizedScalingFactors()`). To use optimized factors, paste them over the line of numbers there. They can be copied from `nelder_mead_output` (comma-separated, or a whole row: the iteration and loss at its start are skipped), from the terminal (space-separated), or from `<Region>_best_scaling_factors(scaleN).txt`, which the optimizer writes to its `output_dir`. Rebuild after changing that file.

For CA3 or CA1, supply the configured scale10 HDF5 and LEC spike file or update their paths. This checkout lacks that HDF5 and the configured `results/spk_EC_LEC.dat` (CA3) and `results/spk_EC_LEC3.dat` (CA1).

#######################################
## Step 2. Build the executables
#######################################

The build creates executable files `hippomodel_optimize_<Region>` and `hippomodel_run_<Region>` for each region. You should rebuild it every time after C++ codes changes (.cpp and .h files), including edits to `src/region/<Region>/<Region>BaselineWeights.cpp`.

In the same directory (/home/song/CARLsim/projects/largescalemodel_scale10), copy and paste the following:

```bash
sudo cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/home/song/CARLsim/userconn/carlsim -S . -B build

sudo cmake --build build -j 4

```
#######################################
## Step 3. Optimize or run the network
#######################################

The commands below use DG. Choose `DG` or `CA3` or `CA1` for the region you want to optimize or run.

## 1. Optimize (Fit synaptic weight scaling factors to the configured activity targets)

In the same directory (/home/song/CARLsim/projects/largescalemodel_scale10), copy and paste the following. Choose one of the three comments below:

```bash

./build/hippomodel_optimize_DG --config config/hippomodel_optimization.toml

./build/hippomodel_optimize_CA3 --config config/hippomodel_optimization.toml

./build/hippomodel_optimize_CA1 --config config/hippomodel_optimization.toml

```

To look at the optimization results, under your region’s `output_dir`, look for `nelder_mead_output(<Region>,scaleN).txt`, and other four log files: `<Region>_{FR,Corr,betaR,gammaR}_and_Error(scaleN).txt` (for instance: nelder_mead_output(DG,scale200).txt, DG_FR_and_Error(scale200).txt, DG_Corr_and_Error(scale200).txt, DG_betaR_and_Error(scale200).txt). Total loss = mean firing-rate band error + correlation error + beta error. The evaluators also compute and log gamma error but exclude it from the total loss for now.

(For SBI/MLP, DG also writes one row per evaluation to `DG_training_scaleN/evaluations.csv` and run settings to the adjacent `metadata.csv`. Choose a fresh `output_dir` when repeating DG at the same scale)



## 2. Run the network with fixed weights (no optimization)

Choose one of the three comments below:

```bash
./build/hippomodel_run_DG --config config/hippomodel_run.toml

./build/hippomodel_run_CA3 --config config/hippomodel_run.toml

./build/hippomodel_run_CA1 --config config/hippomodel_run.toml

```
If you want to modify the network (i.e., the DG region), edit the code in `src/region/DG` (see "Adding a neuron type or a connection" below for which file holds what). Then repeat step 2 to rebuild (create executable files again).



**Spike files are overwritten.** Each recorded group writes `results/spk_<group>.dat` under the launch directory. For example, a DG run with `DG_GC = "DEFAULT"` replaces `results/spk_DG_GC.dat`, which CA3 reads as input. The program rejects spike outputs that would overwrite the current run's inputs. CARLsim also writes its usual log and simulation snapshot under the launch directory, at `results/carlsim.log` and `results/sim_*.dat`.

#######################################
## Adding a neuron type or a connection
#######################################

Example: add `CA1_SCA` and `CA1_PC -> CA1_SCA`. All paths below are relative to the model project root, except the separate Python generator. A fixed-weight run needs four C++ files plus a run TOML monitor line to record the new group. Optimization needs the additional steps below. Rebuild after C++ edits.

1. **Generate the connectivity first.** `CA1_SCA` is not in the current `.h5` file. In the Python connectivity generator at `/home/song/CARLsim/projects/largescalemodel/connectivity/lsm-connectivity-carlsim-main-div`, population counts are in `settings.py` (SCA is commented out), CA1 cell and connection data are in `num_synapses_CA1.py`, and spatial connectivity parameters are in `stochastic_connectivity.py`. Complete the new type and connection there and regenerate the file. It must contain `IDranges/CA1/SCA`, the corresponding rows in `Locs/HC`, and `Div/CA1-PC/CA1-SCA/<pre ID>` datasets with the synapses. Point `[paths.CA1].connectivity_h5` in the relevant TOML file to it. A C++ `connect` line does not create these synapses.

2. **`src/region/CA1/CA1LoadConnectivity.cpp` — add one group-table row.** The fields are the CARLsim name, ID range path, and name under `Div`:

   ```cpp
   {"CA1_SCA", "IDranges/CA1/SCA", "CA1-SCA"},
   ```

3. **`src/region/CA1/CA1ModelSetup.cpp` — create and configure the group.** In `createCA1Groups()`, add:

   ```cpp
   const int num_CA1_SCA = static_cast<int>(connectivity.loc_x.at("CA1_SCA").size());
   int CA1_SCA = sim.createGroup("CA1_SCA", num_CA1_SCA, INHIBITORY_NEURON);
   groupIDs["CA1_SCA"] = CA1_SCA;
   ```

   In `configureCA1CellModels()`, add `setConductances` and `setNeuronParameters` calls using `group_ids.at("CA1_SCA")` and the validated SCA conductance and Izhikevich parameters. This is about five added lines; using a local group-ID variable adds one more. Parameters copied from another type are placeholders until validated.

4. **`src/region/CA1/CA1ConnectionSetup.cpp` — add the connection.** For example, the numerical conductance multipliers below are placeholders:

   ```cpp
   const int CA1_SCA = group_ids.at("CA1_SCA");
   connectionIDs["CA1PC_CA1SCA"] = sim.connect(CA1_PC, CA1_SCA, myConn, 1.0, 0.0, SYN_FIXED);
   ```

   Use a unique connection name and connect each group pair only once. These lines define the optimizer parameter order and the `nelder_mead_output` column order. Adding or moving a line changes that order: old output rows and scaling-factor vectors must be matched again by connection name before reuse. The exported `<Region>_best_scaling_factors(scaleN).txt` already uses names.

5. **`src/region/CA1/CA1BaselineWeights.cpp` — add one baseline-map entry** in `CA1BaselineWeights()` (weight below is a placeholder):

   ```cpp
   {"CA1PC_CA1SCA", 0.1f},
   ```

   With `[run] weights = "baseline"` this is all. With `weights = "optimized"`, `CA1OptimizedScalingFactors()` in the same file needs one more number, at the new connection's position (the order of the `connectionIDs` lines); factors from an optimization run made before the new connection was added no longer fit.

6. **`config/hippomodel_run.toml` — record the new group.** Under `[run.spike_monitor.CA1]`, add `CA1_SCA = "DEFAULT"`. Use `"NULL"` or omit the line to skip its spike file. Steps 1–6 are enough for a fixed-weight run. For a connection between existing types, only the connectivity, connection line and baseline entry need changing.

7. **For optimization: `src/region/CA1/CA1OptimizationBounds.cpp` — add a lower/upper bound pair and one `packBounds` row.** For example (bounds are placeholders), declare the variables beside the other bounds and insert the row in the initializer list:

   ```cpp
   double lowerCA1PC_SCA = 0.01, upperCA1PC_SCA = 10.0;
   // In packBounds:
   {"CA1PC_CA1SCA", lowerCA1PC_SCA, upperCA1PC_SCA},
   ```

   Bounds are packed by name. Runtime `ei_registrations`, `limitPair` and bounds order are automatic; there are no runtime index numbers to edit. EI inputs are classified using the presynaptic group's excitatory/inhibitory type.

8. **For optimization: `config/hippomodel_optimization.toml` — add three keys under `[loss.CA1]`.** These example rates in Hz are placeholders:

   ```toml
   targetMeanCA1SCA = 10.0
   lowerCA1SCA = 5.0
   upperCA1SCA = 15.0
   ```

   `src/config/RuntimeConfig.cpp` maps these names to `CA1_SCA` automatically; it needs no edit.

9. **For optimization: measure and score the new type.** Add `mon_ca1_sca` to `include/hippomodel/network/CA1NetworkContext.h` and create its spike monitor in `src/network/CA1NetworkBuilder.cpp`, following the existing `mon_ca1_*` entries. In `src/loss/CA1Evaluator.cpp`, start/stop recording it, collect its firing rates and mean, publish the mean with `ProgressiveEI::UpdateFiringRate`, and add `CA1_SCA` to `orderedOutputGroups()` and the printed rates. The ordered group list controls firing-rate scoring and log column order. EI registration itself is automatic in `include/hippomodel/optimizer/EIRegistration.h` and `src/workflow/OptimizeWorkflow.cpp`.

10. **If building unit tests: `unittest/test_connections.cpp` — update the frozen CA1 connection order and EI lists.** Adding a connection intentionally fails this regression test until its expected lists, including their indices, match the new network. Then rebuild (Step 2. Build the executables, near the top of this README).

**What happens if you forget a step:**

- Missing `IDranges/CA1/SCA`: loading stops with an error naming the missing path. A valid group with no `Div` data for the connection produces `Warning: no synapses for ...` and zero synapses.
- Missing baseline weight or bound: validation stops and names `CA1BaselineWeights.cpp` or `CA1OptimizationBounds.cpp`. Missing firing-rate values: validation stops and identifies `[loss.CA1]` in the optimization TOML. An unknown monitor name is rejected in the run TOML's monitor configuration.
- Missing evaluator monitoring/publication: the optimizer stops after its first evaluation with an error naming `src/loss/CA1Evaluator.cpp`. Adding the group to the scored/logged list is also necessary to include its firing-rate penalty.

#######################################
## Troubleshooting the executable
#######################################

CMake embeds the userconn library directory in both executables’ RPATH, so you can keep your existing `LD_LIBRARY_PATH`. If startup reports `undefined symbol ... setUserConnectivity`, rebuild using step 2. Run the following check with your chosen executable. Its CARLsim libraries should resolve under `/home/song/CARLsim/userconn/carlsim/lib`.

```bash
ldd build/hippomodel_optimize_DG | grep carlsim

```
#######################################
## Project layout
#######################################

```text
config/                      hippomodel_optimization.toml and hippomodel_run.toml
include/hippomodel/          C++ headers grouped by function
  analysis/                  Firing rates, correlations and power spectra
  config/                    Runtime configuration
  io/                        Connectivity, spike-input checks and training output
  loss/                      Regional objective functions
  network/                   CARLsim network construction
  optimizer/                 Nelder–Mead and progressive EI
  region/                    DG, CA3 and CA1: .h5 groups, cell models, connections, weights, bounds
  workflow/                  Fixed-weight and optimization workflows
src/                         C++ implementations in the same subfolders
tools/main_optimize.cpp      Entry point for the three regional optimizers
tools/main_run.cpp           Entry point for the three regional fixed-weight runners
connectivity/                Network connectivity files (.h5). Not in the repository: generate them with the Python connectivity generator
scripts/                     MATLAB analysis and plotting scripts
  sbi/                       Python simulation-based inference
unittest/                    C++ unit and integration tests
example_networks/DG_small/   Small runnable DG network
results/                     Input spike files and run outputs. Not in the repository
docs/                        Technical documentation
legacy/                      Original single-file code, kept for reference. Not used
```


## Optional workflows

- **C++ tests.** Configure with `cmake -S . -B build_ut -DHIPPOMODEL_BUILD_UNITTESTS=ON`, build with `cmake --build build_ut -j 4`, then run `ctest --test-dir build_ut --output-on-failure`. [Test requirements and coverage](unittest/README.md)
- **Small DG example.** Run `./example_networks/DG_small/run_example.sh` to generate inputs, evaluate baseline weights and run a short optimization. [Example instructions](example_networks/README.md)
- **SBI.** Edit `scripts/sbi/config.py` to select the region and directory containing its training folders. Run `/home/song/miniconda3/envs/env_python/bin/python scripts/sbi/run.py` to train and sample weights. [SBI scripts](scripts/sbi/)
- **EI method comparison.** Compare firing-rate convergence and sampled weights for the two schedules on small DG runs. [Comparison and figures](results/EI_method_comparison/README.md)
