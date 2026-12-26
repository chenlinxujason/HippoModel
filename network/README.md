# HippoModel C++ reference

Use the [main README](../README.md#step-1-configuration) to configure DG, CA3 or CA1, build the six executables and run or optimize the network. This reference covers source files, model changes, tests and troubleshooting.

## Build

Follow [Step 2](../README.md#step-2-build-the-executables) from `HippoModel/network/`. Run the commands below in that directory. All C++ paths are relative to it.

`HIPPOMODEL_CARLSIM_PREFIX` must contain `include/carlsim.h`, `lib/cmake/carlsim/` and the CARLsim, stopwatch and spike-generator libraries. `HIPPOMODEL_CARLSIM_SOURCE` must contain `tools/spike_generators/`.

**What userconn does.** Each [network builder](src/network/) reads the HDF5 divergence tables and calls `ctx->sim->setUserConnectivity(ctx->connectivity.divergence)` before `setupNetwork()`. Each presynaptic group, postsynaptic group and local presynaptic ID maps to a list of local postsynaptic IDs. Repeated IDs represent multiple synapses. The connection generator provides synaptic weights and delays. Both the installed header and shared library must provide `setUserConnectivity`.

## Choose what to edit

Use the DG pathway from lateral entorhinal cortex to granule cells (`EC_LEC → DG_GC`, named `LEC_DGGC`) as a working example. For CA3 or CA1, open the corresponding region directory and file prefix.

| I want to change… | Where to edit | Rebuild C++? |
| --- | --- | --- |
| Connectivity file, input trains, seed or backend | `[paths.DG]`, `[inputs.DG.*]` and `[simulation]` in the [Run](config/hippomodel_run.toml) or [Optimize](config/hippomodel_optimization.toml) configuration | No |
| Run duration, spike recordings or optimized scaling factors | Run TOML, `[run]`, `[run.spike_monitor.DG]`, `[paths.DG].weights_file` | No |
| Evaluation windows, firing-rate bands, correlation or beta targets | Optimization TOML, `[loss.DG]` | No |
| Iteration limit, tolerance or simplex rebuilding | Optimization TOML, `[optimizer]` | No |
| Which individual neurons connect | Regenerate the HDF5 `Div` tables in the connectivity generator and select the new file. Keep population names and projection definitions unchanged | No |
| A population's HDF5 mapping or cell parameters | [DGLoadConnectivity.cpp](src/region/DG/DGLoadConnectivity.cpp) or [DGModelSetup.cpp](src/region/DG/DGModelSetup.cpp) | Yes |
| A projection or its fast and slow conductance multipliers | [DGConnectionSetup.cpp](src/region/DG/DGConnectionSetup.cpp) | Yes |
| Initial synaptic weight or scaling factor bounds | [DGBaselineWeights.cpp](src/region/DG/DGBaselineWeights.cpp) or [DGOptimizationBounds.cpp](src/region/DG/DGOptimizationBounds.cpp) | Yes |
| Per-synapse weight or delay rules | [DGConnectionGenerator.cpp](src/network/DGConnectionGenerator.cpp) | Yes |
| Loss formula or search algorithm | [DGEvaluator.cpp](src/loss/DGEvaluator.cpp) or [NelderMead.h](include/hippomodel/optimizer/NelderMead.h) | Yes |

**Why TOML edits work without rebuilding.** At startup, [RuntimeConfig.cpp](src/config/RuntimeConfig.cpp) reads `--config` and selects the region compiled into the executable. It passes the parsed values to the workflow before network construction. Restart the relevant program after editing TOML. A running process keeps its loaded settings. Changes to the C++ functions themselves require a rebuild.

### Change an existing projection

From `network/`, find the same connection name in three files.

```bash
grep -n 'LEC_DGGC' src/region/DG/DG{ConnectionSetup,BaselineWeights,OptimizationBounds}.cpp
```

1. In `DGConnectionSetup.cpp`, `sim.connect(EC_LEC, DG_GC, myConn, 1.0, 0.11, SYN_FIXED)` defines the projection. The two numbers set fast and slow conductance multipliers.
2. In `DGBaselineWeights.cpp`, the `LEC_DGGC` entry sets its initial synaptic weight to `0.4f`. For example, with a scaling factor of `1.5`, the pathway weight is `0.6` before any spatial adjustments.
3. In `DGOptimizationBounds.cpp`, review `lowerLECGC`, `upperLECGC` and the `LEC_DGGC` entry in the bounds table. The upper bound depends on the initial weight. Repeat the optimization if the change invalidates the previous scaling factors.
4. Rebuild with `cmake --build build -j 4`.

For a new population or projection, follow the [CA1 SCA example](#adding-a-neuron-type-or-a-connection).

## Network inputs and optimization

DG has 67 projection-specific parameters. The [DG definition](src/region/DG/DGConnectionSetup.cpp) includes 53 intra-regional projections plus seven each from LEC and MEC. The [figure guide](../README.md#connectivity-matrices) distinguishes these projections from anatomical contacts in the HDF5 file.

The [regional loaders](src/region/) use HDF5 population ranges (`IDranges`), cell locations (`Locs/HC` and `Locs/EC`) and lists of postsynaptic IDs (`Div`). The [generator](../connectivity/) creates these data. The [matrix plotters](../figures/connectivity_matrices/) read them. Both Run and Optimize validate the input neuron counts, event IDs and time coverage. Check the neuron ordering independently.

### Set the targets and search settings

Replace each `target_psd_file` with a path on your machine. This field is required. A failed read can log an error and allow the search to continue. The evaluator discards the full-spectrum discrepancy. The beta power ratio still enters the loss.

File inputs rewind between evaluations. Network state carries over. The [main configuration guide](../README.md#how-to-configure-the-two-toml-files) lists the settling and recording settings for each region.

In `[optimizer]`, `max_iterations = 300` includes initialization as iteration 1. A rebuild consumes one iteration. The bounded Nelder–Mead search uses progressive excitation/inhibition adjustments and stops at the limit or when the best loss reaches the absolute `tolerance` of 1.0. The template rebuilds the simplex when improvement falls below 1.5% over 12 iterations, retaining the best vertex and applying log-normal jitter (log SD 0.3) within bounds. Set `rebuild_simplex_trigger = "OFF"` to disable this behavior.

### Use network-optimized synaptic weights

See [synaptic weights](../README.md#synaptic-weights) for the distinction between initial weights and optimized scaling factors. In the Run log, `baseline` denotes the initial weight, `scale` the scaling factor and `weight` their product.

- **Reuse optimized scaling factors.** Point `weights_file` at the complete export. Run verifies region, scale label, connection names, order and factor count. Use the connectivity HDF5 from the same experiment. Preserve the header and order lines. A log row alone will fail validation.
- **Select another weight source.** `"baseline"` uses unit factors. `"compiled"` selects the legacy C++ vectors, supplied as all ones. Earlier executables used `"optimized"` for those compiled vectors. File-based factors only require a restart.

### Change the loss function

The [network objective in the paper](https://pmc.ncbi.nlm.nih.gov/articles/PMC13738966/) adds firing-rate loss, population correlation loss and oscillation loss.

$$
L^n = L_R + L_C + L_O,\qquad
L_q = \sum_k \frac{\left|M_k^{(q),\mathrm{sim}} - M_k^{(q),\mathrm{target}}\right|}{\left|M_k^{(q),\mathrm{target}}\right|}.
$$

Each term sums absolute relative errors over the populations measured for that term. Use positive targets.

- **Firing rate** uses the mean rate of each modeled population. The lower and upper rate bounds guide the optimizer's excitation/inhibition updates.
- **Population correlation** uses spatial correlation in the principal-cell population (DG granule cells or CA3/CA1 pyramidal cells).
- **Oscillation** uses the beta power ratio of that population for the experiment in Fig. 4d. For several selected bands, calculate the error for each band and average those errors.

To edit the objective, locate `result.total_loss` inside `objective()` in the relevant evaluator.

| Region | Source file |
| --- | --- |
| DG | [src/loss/DGEvaluator.cpp](src/loss/DGEvaluator.cpp) |
| CA3 | [src/loss/CA3Evaluator.cpp](src/loss/CA3Evaluator.cpp) |
| CA1 | [src/loss/CA1Evaluator.cpp](src/loss/CA1Evaluator.cpp) |

[NetworkLoss.h](include/hippomodel/loss/NetworkLoss.h) defines the relative error and band average. [EvaluationResult.h](include/hippomodel/loss/EvaluationResult.h) sums the population errors and selects the oscillation bands. Rebuild with `cmake --build build -j 4` after C++ changes. For new targets and recording windows, edit `config/hippomodel_optimization.toml` and restart the optimizer.

## Adding a neuron type or a connection

This example adds `CA1_SCA` and `CA1_PC -> CA1_SCA`. C++ paths below are relative to `network/`. Edit the TOMLs in `config/`. The [Python connectivity generator](../connectivity/) is in the repository's `connectivity/` directory. For a run with initial weights, update four C++ files and add a TOML monitor line to record the new group. Optimization needs the additional steps below. Rebuild after C++ edits.

1. **Generate the connectivity first.** This example assumes an HDF5 file without `CA1_SCA`. In the [Python connectivity generator](../connectivity/), population counts are in `settings.py` (SCA is commented out), CA1 cell and connection data are in `num_synapses_CA1.py`, and spatial connectivity parameters are in `stochastic_connectivity.py`. Apply the intended population scaling explicitly (for example, `2740 // scale_N` if that scaling rule is appropriate). In the lab template the division is inside a comment. Complete the new type and connection there and regenerate the file. It must contain `IDranges/CA1/SCA`, the corresponding rows in `Locs/HC`, and `Div/CA1-PC/CA1-SCA/<pre ID>` datasets with the synapses. Point `[paths.CA1].connectivity_h5` in the relevant TOML file to it. A C++ `connect` line does not create these synapses.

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

   In `configureCA1CellModels()`, add `setConductances` and `setNeuronParameters` calls using `group_ids.at("CA1_SCA")` and the validated SCA conductance and Izhikevich parameters. Parameters copied from another type are placeholders until validated.

4. **`src/region/CA1/CA1ConnectionSetup.cpp` — add the connection.** For example, the numerical conductance multipliers below are placeholders:

   ```cpp
   const int CA1_SCA = group_ids.at("CA1_SCA");
   connectionIDs["CA1PC_CA1SCA"] = sim.connect(CA1_PC, CA1_SCA, myConn, 1.0, 0.0, SYN_FIXED);
   ```

   The example sets the slow multiplier to zero, making this a fast-only projection. Validate both multipliers before use. Review `src/network/CA1ConnectionGenerator.cpp` for spatial weight gradients and delay rules. A new presynaptic type defaults to velocity 0.13 unless explicitly handled. Use a unique connection name and connect each group pair only once. These lines define the optimizer parameter order and the `nelder_mead_output` column order. Adding or moving a line changes that order: old output rows and scaling-factor vectors must be matched again by connection name before reuse. The export records the ordered names and the runner rejects a mismatch.

5. **`src/region/CA1/CA1BaselineWeights.cpp` — add one baseline-map entry** in `CA1BaselineWeights()` (weight below is a placeholder):

   ```cpp
   {"CA1PC_CA1SCA", 0.1f},
   ```

   For `weights = "optimized"`, generate a new export for the updated model. For `weights = "compiled"`, `CA1OptimizedScalingFactors()` in the same file needs one more number, at the new connection's position (the order of the `connectionIDs` lines); factors from an optimization run made before the new connection was added no longer fit.

6. **`config/hippomodel_run.toml` — record the new group.** Under `[run.spike_monitor.CA1]`, add `CA1_SCA = "DEFAULT"`. Use `"NULL"` or omit the line to skip its spike file. Steps 1–6 cover a run with initial weights. For a new connection between existing types, update the connectivity, connection line and baseline entry. Update the scaling factors for runs with optimized weights and the bounds for optimization.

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

10. **If building unit tests: `unittest/test_connections.cpp` — update the frozen CA1 connection order and EI lists.** Adding a connection intentionally fails this regression test until its expected lists, including their indices, match the new network. Also update the CA1 dimensions in `unittest/test_optimization_bounds.cpp` and the compiled factor list, which is tested even when using file-based weights. Then [rebuild](#build) and run the tests.

**What happens if you forget a step:**

- Missing `IDranges/CA1/SCA`: loading stops with an error naming the missing path. A valid group with no `Div` data for the connection produces `Warning: no synapses for ...` and zero synapses.
- Missing baseline weight or bound: validation stops and names `CA1BaselineWeights.cpp` or `CA1OptimizationBounds.cpp`. Missing firing-rate values: validation stops and identifies `[loss.CA1]` in the optimization TOML. An unknown monitor name is rejected in the run TOML's monitor configuration.
- Missing evaluator monitoring/publication: the optimizer stops after its first evaluation with an error naming `src/loss/CA1Evaluator.cpp`. Adding the group to the scored/logged list is also necessary to include its firing-rate error.

## Tests and troubleshooting

See the [C++ test guide](unittest/README.md#build-and-run) for the GoogleTest setup, commands and coverage.

| Symptom | Check |
| --- | --- |
| Missing `setUserConnectivity` or an undefined symbol | [Check the loaded CARLsim libraries](../README.md#troubleshooting-the-executable) and verify that the headers and libraries come from the same userconn installation. |
| Input too short | Check the last spike time, requested duration, population and upstream run. The coverage check allows the last spike to fall within the final second. |
| Missing or mismatched factors | Check `[paths.<Region>].weights_file`, the selected HDF5 and the unchanged optimizer header and order line. |
| Existing DG output | Choose a fresh `output_dir` rather than overwriting an earlier experiment. |

## Reproducing the preprint

For each figure, use the original connectivity, EC spike trains, optimized scaling factors and configuration for the corresponding experiment. Verify the measurement window, targets, parameter bounds and stopping tolerance against the archived run.

Generated factor files are ignored by Git. Include the selected exports in the versioned data archive. Record the code revision, a clean userconn tag (or commit plus local patch), shared-library versions, compiler and CUDA versions, hardware and backend, input filenames, both TOMLs, simulation seed, scaling factor file, analysis commands and expected metrics with tolerances. Archive the exact inputs before running the next stage. A fixed seed alone does not establish equivalence across hardware or across optimization and independent Run.

The [figure guide](../README.md#network-dynamics-and-spatial-firing) records the current coverage. The publication archive and project license are pending. For release, supply the versioned code and data access links, attribution and reuse terms, and a citation for the archived version. See the [Nature Communications code and data policy](https://www.nature.com/ncomms/editorial-policies/reporting-standards).
