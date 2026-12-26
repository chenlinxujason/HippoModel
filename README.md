# HippoModel

HippoModel is a CARLsim6-based C++ package for running and optimizing a large-scale spiking neuronal network model of the rat hippocampus. The model includes 25 neuron types and 187 neuron-type to neuron-type connections across the dentate gyrus (DG), CA3 and CA1.

**Run the network** · [1. Configure your region](#step-1-configure-your-region) · [2. Build the executables](#step-2-build-the-executables) · [3. Optimize or run](#step-3-optimize-or-run-the-network)

**Prepare inputs and figures** · [PSP matrices](#unitary-postsynaptic-potentials) · [Connectivity generation](#generate-connectivity) · [Connectivity matrices](#connectivity-matrices) · [EC spike trains](#entorhinal-input)

## Requirements

Install the dependencies for the workflow you plan to run. The MATLAB PSP plots and Python connectivity plots run independently of CARLsim.

| Workflow | Software and hardware |
| --- | --- |
| [Network simulation and Stage 2 optimization](#step-1-configure-your-region) | Linux, Bash, CMake **3.22 or later**, a C++17 compiler with OpenMP, Boost, HDF5, HighFive and zlib. The simulator requires the lab's CUDA-enabled **CARLsim6 userconn** build and a visible NVIDIA GPU, including in CPU mode. |
| [C++ tests](network/unittest/README.md) | The network dependencies plus GoogleTest. The [small DG example](#optional-small-dg-example) also uses Python 3. |
| [Connectivity matrices](#connectivity-matrices) and [MEC activity](#entorhinal-input) | Python 3.11 with NumPy, SciPy, pandas, h5py and Matplotlib. Versions are pinned in [requirements-figures.txt](requirements-figures.txt). |
| [Connectivity generation](#generate-connectivity) | The Python environment above plus a C compiler, Cython, MPI and mpi4py. |
| [Unitary PSPs and Stage 1 fitting](#unitary-postsynaptic-potentials) | MATLAB. The plots were tested with R2022a. Fitting additionally requires Optimization Toolbox and Global Optimization Toolbox. |
| [Network activity analyses](#network-dynamics-and-spatial-firing) | MATLAB with the CARLsim Offline Analysis Toolbox for spike recordings and Signal Processing Toolbox for spectral analysis. Spatial firing maps use Python. |

**Simulator access.** The lab's userconn extension provides `setUserConnectivity`. Obtain matching source and installed libraries before [building the C++ programs](#step-2-build-the-executables). Distribution of this extension is pending.

<details>
<summary>Tested environment and scope of validation</summary>

The C++ build used Ubuntu 20.04.6 LTS, CMake 3.22.4, GCC 9.4.0, Boost 1.71.0, HDF5 1.10.6, HighFive 2.7.1 and OpenMP 4.5. All six CTest entries passed, including the synthetic DG network. The Python plotting tests used Python 3.11.4. The generator import and sampler checks used Cython 3.0.0 and mpi4py 3.1.6.

Both MATLAB PSP scripts produced figures. The Stage 1 optimizer stopped at `createOptimProblem` on the test machine. The full 1/10-scale simulation still requires the original run configuration, simulator revision, inputs and optimized scaling factors.

</details>

## Project layout

```text
HippoModel/
├── electrophysiology/              MATLAB single-neuron fitting and PSP matrices
│   ├── optimize_Izhi_PSP.m         Stage 1 example for one connection
│   ├── InterRegion/                Inter-regional PSPs, neuron models and CSV tables
│   └── IntraRegion/                Intra-regional PSPs, firing traces and CSV tables
├── connectivity/                   Anatomical connectivity generation
│   ├── generate_connectivity.py    Generate the divergence HDF5 file
│   ├── settings.py                 Population sizes, scale and output paths
│   └── fast_sampler.pyx            Cython sampler
├── entorhinal/                     Generate trajectory, MEC grid cells spike trains
│   ├── README.md                   EC recording inventory
│   └── EC_INPUTS.sha256            Checksums for the original spike trains
├── network/                        CARLsim6 simulation and Stage 2 optimization
│   ├── config/                     Run and optimize the model with TOML files
│   ├── include/hippomodel/         C++ headers
│   ├── src/                        C++ implementations
│   ├── tools/                      main_run.cpp and main_optimize.cpp
│   ├── unittest/                   Unit and integration tests
│   └── example_networks/DG_small/   Example DG network with Poisson input
└── figures/
    ├── connectivity_matrices/      Inter- and intra-regional connectivity (Fig. 2)
    └── activity/                   Analyses of network dynamics (Figs. 4 and 5)
```

<details>
<summary>C++ source files by function</summary>

The [headers](network/include/hippomodel/) and [implementations](network/src/) use the same subdirectories.

```text
  analysis/                  Firing rates, correlations and power spectra
  config/                    Runtime configuration
  io/                        Connectivity, spike-input checks and training output
  loss/                      Regional objective functions
  network/                   CARLsim network construction
  optimizer/                 Nelder–Mead and progressive EI
  region/                    DG, CA3 and CA1 HDF5 groups, cell models, connections, weights, bounds
  workflow/                  Fixed-weight and optimization workflows
```

[main_run.cpp](network/tools/main_run.cpp) starts a fixed-weight simulation. [main_optimize.cpp](network/tools/main_optimize.cpp) starts network-level optimization. The [C++ reference](network/README.md#choose-what-to-edit) maps each model change to its source file.

</details>

## Electrophysiology and model inputs

Start these commands in the repository root (`HippoModel/`). If you already have a connectivity HDF5 and the required spike trains, [go directly to Step 1](#step-1-configure-your-region). Plotting figures is optional.

### Unitary postsynaptic potentials

The [electrophysiology folder](electrophysiology/) contains MATLAB code for the neuronal firing traces and unitary postsynaptic potential (PSP) matrices in Fig. 3. The [inter-regional script](electrophysiology/InterRegion/plot_conn_PSP_izhi_inter.m) plots inputs between regions. The [intra-regional script](electrophysiology/IntraRegion/plot_conn_PSP_izhi_intra.m) plots local connections and intrinsic firing. Both read the supplied CSV tables.

<details>
<summary>Plot both PSP matrices in MATLAB</summary>

Each script clears the MATLAB workspace. Run them in separate sessions to save `inter.png` and `intra.png` in a new directory. The PSP scale bars represent 0.5 mV and 100 ms.

```bash
export PSP_OUT="$(mktemp -d "$PWD/psp-preview.XXXXXX")"
matlab -batch "set(groot,'defaultFigureVisible','off'); run('electrophysiology/InterRegion/plot_conn_PSP_izhi_inter.m'); exportgraphics(gcf,fullfile(getenv('PSP_OUT'),'inter.png'),'Resolution',150)"
matlab -batch "set(groot,'defaultFigureVisible','off'); run('electrophysiology/IntraRegion/plot_conn_PSP_izhi_intra.m'); exportgraphics(gcf,fullfile(getenv('PSP_OUT'),'intra.png'),'Resolution',150)"
printf '%s\n' "$PSP_OUT"
```

</details>

### Single-neuron-level optimization of synaptic dynamics

Stage 1 fits synaptic parameters to the amplitude and half-height width of a unitary PSP. [optimize_Izhi_PSP.m](electrophysiology/optimize_Izhi_PSP.m) demonstrates the fit for one connection. See the [MATLAB fitting instructions](electrophysiology/README.md#single-connection-fitting-example) for the required toolboxes and example command. The matrix scripts use existing tables, and the C++ model reads its own initial weights. The [parameter guide](electrophysiology/README.md#relating-the-tables-to-stage-2) explains how to compare them.

### Python setup

Create this environment once for connectivity generation, plotting and MEC spike generation. Reactivate it with `source .venv/bin/activate` in each new Bash session.

```bash
python3.11 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements-figures.txt
```

### Generate connectivity

[generate_connectivity.py](connectivity/generate_connectivity.py) generates an HDF5 file containing population ID ranges, neuron positions and postsynaptic partners for each presynaptic neuron. Set population sizes and output paths in [settings.py](connectivity/settings.py). The [sampler](connectivity/stochastic_connectivity.py) imports the [Cython implementation](connectivity/fast_sampler.pyx) and falls back to Python if compilation fails.

<details>
<summary>Generate a new 1/10-scale HDF5 file with 32-bit IDs</summary>

1. Activate the [Python environment](#python-setup). Install MPI and a C compiler. Under `connectivity/`, place the four [external input directories](#generator-input-checksums) named `EC_dist/`, `Associational/`, `MossyFiber/` and `SchafferCollaterals/`. Use only trusted pickle files.
2. From the repository root, run the following commands in a fresh working copy. The example selects 1/10 scale and 32-bit IDs for compatibility with the matrix plotters. The generator defaults to 1/15 and 24-bit IDs. The command stops if the example output already exists.

```bash
python -m pip install Cython==3.0.0 mpi4py==3.1.6
(
  set -e
  cd connectivity
  export CONN_SCALE_N=10 CONN_DIV_ID_BITS=32
  python -c 'import stochastic_connectivity as sc; assert sc._fast_sampler is not None'
  if [[ -e CA1_ECscale2_data_divergence_scale10.h5 ]]; then
    echo "Output already exists. Use a fresh working copy." >&2
    exit 1
  fi
  mpiexec -n 1 python generate_connectivity.py
)
```

With the supplied output directory, the result is `connectivity/CA1_ECscale2_data_divergence_scale10.h5`. Once you create `network/inputs/` in Step 1, link the file there and set `connectivity_h5 = "inputs/CA1_ECscale2_data_divergence_scale10.h5"` for a new simulation. Use the original connectivity file to replay a study run. Scale alone does not recover the historical mossy-cell and interneuron counts or the original synaptic partners.

</details>

### Connectivity matrices

[plot_connectivity_matrices.py](figures/connectivity_matrices/plot_connectivity_matrices.py) reads an existing divergence HDF5 with 32-bit IDs and exports the inter-regional (Fig. 2e) and intra-regional (Fig. 2g) matrices for DG, CA3 and CA1. Choose a fresh output directory.

```bash
read -r -p "Absolute path to the 1/10 HDF5 file: " h5
python figures/connectivity_matrices/plot_connectivity_matrices.py --h5 "$h5" --out outputs/fig2
```

For one matrix, append `--panel intra --region DG`. The [plotter](figures/connectivity_matrices/plot_connectivity_matrices.py) exports counts and density as SVG files. It also saves the DG intra-regional panel as `Fig2g_DG_counts` and `Fig2g_DG_density` in SVG and PNG formats. Keep the input checksum with the run's `completed.json`.

<details>
<summary>Fig. 2 source files and interpretation</summary>

The original EC → DG and EC/CA3 → CA1 scripts reference `CA1EC_scale2_DGMC_scale5_data_divergence_scale10.h5`. The remaining four reference `CA1_ECscale2_data_divergence_scale10_fixed.h5`. Both names indicate the same scale. Their equivalence remains unverified. The revised DG panel used the first file, with SHA-256 `4c249cee25288bd9665bee255a6f762f272fb5876894b912fe3354f90977a343`.

Rows are presynaptic and columns are postsynaptic. The plotting CSV selects panels using `Wt_init`. The HDF5 file supplies actual synaptic partners. The revised DG panel shows the projections enabled in the [simulated network](network/src/region/DG/DGConnectionSetup.cpp). A blank panel does not establish anatomical absence.

Each panel has its own grayscale maximum. Density divides the contact count in a bin by the product of its presynaptic and postsynaptic population counts. LEC afferents use the transverse coordinate. Other afferents use the dorsoventral coordinate.

</details>

### Entorhinal input

If you have the [EC recordings](entorhinal/README.md), use them directly in [Step 1](#step-1-configure-your-region). To generate medial entorhinal cortex (MEC) spikes, activate the [Python environment](#python-setup). Supply the lateral entorhinal cortex (LEC) recordings separately.

1. Using only trusted files, put `gridMapCoefficients.pickle` and `gridCellTopography.pickle` in `entorhinal/`. In [test_GridCell_adjustmean.py](entorhinal/test_GridCell_adjustmean.py), point `fname_con` to the connectivity HDF5.
2. Select one `IDrange_EC_MEC` line and set `N_MEC` to match. For the study network, use `MEC` with `66000` for layer II or `MEC3` with `128000` for layer III.
3. **To change the firing rate**, edit `targeted_mean` in Hz (currently `2.4`). The `2.1` in `mean_str` labels the file only. Set `file_name` to a fresh output name, such as `"MEC2.dat"` or `"MEC3.dat"`.
4. Run the command below once per layer from the repository root. Use the resulting `.dat` files as MEC inputs in [Step 1](#connectivity-and-spike-files).

```bash
(cd entorhinal && python test_GridCell_adjustmean.py)
```

## Step 1. Configuration

Run Steps 1–3 from `HippoModel/network/`. From the repository root, enter the C++ project directory.

```bash
cd network
mkdir -p inputs results
```

Use the path to your checkout. For instance, on the USC Modeling and Interface Lab workstation, you can start with `cd "$HOME/CARLsim/projects/HippoModel/network"`. 

There are two configuration files in 'toml' format ('hippomodel_optimization.toml', and 'hippomodel_run.toml'). You can edit these two files to configure the network. 

- [config/hippomodel_optimization.toml](network/config/hippomodel_optimization.toml) is read by `hippomodel_optimize_<Region>`.
- [config/hippomodel_run.toml](network/config/hippomodel_run.toml) is read by `hippomodel_run_<Region>` for fixed-weight simulations.

For a first test without the research data, go to [Step 2](#step-2-build-the-executables) and then run the [small DG example](#optional-small-dg-example).

### How to configure these two toml files

Edit the existing keys for the region you want to run. Each command rejects settings specific to the other command.

| Section | File | What to set |
| --- | --- | --- |
| `[paths.<Region>]` | Both | Set `connectivity_h5` to the HDF5 file. With `network_scale = "auto"`, the label comes from the final `_scaleN` in the filename. In the optimization file, set `target_psd_file` and `output_dir`. |
| `[inputs.<Region>.<population>]` | Both | Set `file` to the spike train for that input population. |
| `[simulation]` | Both | Set `seed`, `num_gpus` and `integration_step`. To choose the backend, add `mode = "CPU"` or `mode = "GPU"` (default). |
| `[run]` | Run | Set `run_time` in whole seconds (40 in the supplied file) and choose `weights` as described below. |
| `[run.spike_monitor.<Region>]` | Run | Set a group to `"DEFAULT"` to write its spike file. Set it to `"NULL"` or omit it to skip recording. |
| `[optimizer]` | Optimize | Set the loss threshold `tolerance` and iteration limit `max_iterations`. |
| `[loss.<Region>]` | Optimize | Set settling time `Run_Time` and recording duration `Measure_Time` in whole seconds, firing-rate targets and bounds, correlation and oscillation targets. |

### Connectivity and spike files

The study used a **1/10-scale** network. The original HDF5 and EC spike recordings are external data. The templates contain different scales and workstation paths. For a full DG → CA3 → CA1 run, select the same HDF5 file for every region in both TOMLs. You can use other scales with matching inputs.

Place the HDF5 and spike files or symbolic links under `network/inputs/`. Paths in the TOMLs resolve from the launch directory (`network/`). For example, edit these keys in `[paths.DG]`, `[paths.CA3]` and `[paths.CA1]` for the original 1/10 file.

```toml
connectivity_h5 = "inputs/CA1EC_scale2_DGMC_scale5_data_divergence_scale10.h5"
network_scale = "auto"
```

Set the `file` keys in the selected TOML files as shown below. The four `inputs/` names are local aliases. For DG alone, supply just the first two recordings. If starting with CA3 or CA1, supply the upstream recordings listed for that region. The [EC input inventory](entorhinal/README.md) identifies the original files.

| Input section | `file` | Supplied by |
| --- | --- | --- |
| `[inputs.DG.EC_LEC]` | `"inputs/LEC2.dat"` | Layer II LEC |
| `[inputs.DG.EC_MEC]` | `"inputs/MEC2.dat"` | Layer II MEC |
| `[inputs.CA3.EC_LEC]` | `"results/spk_EC_LEC.dat"` | DG Run |
| `[inputs.CA3.EC_MEC]` | `"results/spk_EC_MEC.dat"` | DG Run |
| `[inputs.CA3.DG_GC]` | `"results/spk_DG_GC.dat"` | DG Run |
| `[inputs.CA1.EC_LEC3]` | `"inputs/LEC3.dat"` | Layer III LEC |
| `[inputs.CA1.EC_MEC3]` | `"inputs/MEC3.dat"` | Layer III MEC |
| `[inputs.CA1.CA3_PC]` | `"results/spk_CA3_PC.dat"` | CA3 Run |

In `hippomodel_run.toml`, keep `DG_GC`, `EC_LEC` and `EC_MEC` set to `"DEFAULT"` under `[run.spike_monitor.DG]`. Keep `CA3_PC` and `CA1_PC` enabled in their own regions. Leave external input monitors in CA3 and CA1 at `"NULL"` to protect upstream recordings.

Each recording must match the input population size and cover the full run or one optimization evaluation (`Run_Time + Measure_Time`). The templates use 40 integration steps per millisecond and 15-second measurements. The [preprint Methods](https://pmc.ncbi.nlm.nih.gov/articles/PMC13738966/) report 10 steps per millisecond and 2-second measurements. Check the original experiment settings before comparing results.

### Synaptic weights

The [preprint Methods](https://pmc.ncbi.nlm.nih.gov/articles/PMC13738966/) use conductances obtained by fitting unitary PSPs in Stage 1 as the **initial synaptic weights** for Stage 2. You can also define your own initial weights in [DG](network/src/region/DG/DGBaselineWeights.cpp), [CA3](network/src/region/CA3/CA3BaselineWeights.cpp) and [CA1](network/src/region/CA1/CA1BaselineWeights.cpp). Rebuild after changing those C++ tables. The [PSP tables](electrophysiology/README.md#relating-the-tables-to-stage-2) are used separately for plotting.

For each projection, **network-optimized synaptic weight = initial synaptic weight × optimized scaling factor**, before any location-dependent adjustments.

- **Run with initial weights** — set `weights = "baseline"` in `[run]`. Each scaling factor is 1.
- **Run with previously optimized weights** — set `weights = "optimized"`. Uncomment `weights_file` in each relevant `[paths.<Region>]` section of `hippomodel_run.toml` and point it to the saved factors. Use the initial weights from the same experiment.
- **Optimize new weights** — set both columns below. Optimize writes the factors on successful completion. Run reads them with `weights = "optimized"`. Changing the factor file requires only a restart.

| Section | `weights_file` in `hippomodel_run.toml` | `output_dir` in `hippomodel_optimization.toml` for a new fit |
| --- | --- | --- |
| `[paths.DG]` | `"outputs/fit/DG/DG_best_scaling_factors(scale10).txt"` | `"outputs/fit/DG"` |
| `[paths.CA3]` | `"outputs/fit/CA3/CA3_best_scaling_factors(scale10).txt"` | `"outputs/fit/CA3"` |
| `[paths.CA1]` | `"outputs/fit/CA1/CA1_best_scaling_factors(scale10).txt"` | `"outputs/fit/CA1"` |

## Step 2. Build the executables

From `HippoModel/network/`, set the two userconn paths to your installed CARLsim6 libraries and matching source tree. The build creates `hippomodel_optimize_<Region>` and `hippomodel_run_<Region>` for each region.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DHIPPOMODEL_CARLSIM_PREFIX="$HOME/CARLsim/userconn/carlsim" \
  -DHIPPOMODEL_CARLSIM_SOURCE="$HOME/CARLsim/userconn/CARLsim6" &&
cmake --build build -j 4 &&
ls build/hippomodel_{optimize,run}_{DG,CA3,CA1}
```

After changing a `.cpp` or `.h` file, rebuild with `cmake --build build -j 4`. [RuntimeConfig.cpp](network/src/config/RuntimeConfig.cpp) reads the TOML at startup, so changing file paths, targets, run duration or scaling factor files requires only a restart.

## Step 3. Optimize or run the network

Stay in `network/`. **Choose one regional command at a time.** To simulate with initial or previously optimized weights, go directly to [Run](#run-the-network-with-fixed-synaptic-weights). To fit new weights, start with [Optimize](#optimize-the-scaling-factors).

### Optimize the scaling factors

In `config/hippomodel_optimization.toml`, set a fresh `output_dir` and your local `target_psd_file` under `[paths.<Region>]`. For DG, the following template values set the search limits and the granule-cell firing rate, spatial correlation and beta power ratio targets. Keep the other keys in these sections.

```toml
[optimizer]
tolerance = 1.0
max_iterations = 300
rebuild_simplex_trigger = "ON"
rebuild_improvement_below_percent = 1.5
rebuild_K_iterations = 12
rebuild_jitter_sigma = 0.3

[loss.DG]
Run_Time = 5
Measure_Time = 15
targetMeanDGGC = 0.66
lowerDGGC = 0.4
upperDGGC = 0.92
targetGCcorr = 0.2
targetGCBeta = 0.3
```

Choose the command for your region.

```bash
./build/hippomodel_optimize_DG --config config/hippomodel_optimization.toml
```

```bash
./build/hippomodel_optimize_CA3 --config config/hippomodel_optimization.toml
```

```bash
./build/hippomodel_optimize_CA1 --config config/hippomodel_optimization.toml
```

The optimizer minimizes the sum of firing-rate, population correlation and oscillation losses. Look in the region’s `output_dir` for the Nelder–Mead log, component errors and `<Region>_best_scaling_factors(scaleN).txt`. DG also writes `DG_training_scaleN/evaluations.csv` and `metadata.csv`. DG refuses an existing training directory. CA3 and CA1 can overwrite earlier logs.

<details>
<summary>Nelder–Mead settings and reference spectra</summary>

With the supplied settings, if the best loss improves by less than 1.5% over 12 iterations, the next iteration rebuilds the simplex. The optimizer keeps the best vertex and perturbs each of its scaling factors by a log-normal multiplier with log standard deviation 0.3, clipped to the allowed bounds. Initialization counts as iteration 1. Each rebuild consumes one iteration. Optimization stops at the loss tolerance or iteration limit.

The CA3 template references a DG spectrum and the CA1 template references a CA3 spectrum. Check those paths for your experiment. The current objective uses the beta power ratio. The full-spectrum discrepancy and gamma error are excluded. See [search settings and loss functions](network/README.md#set-the-targets-and-search-settings).

</details>

### Run the network with fixed synaptic weights

In `config/hippomodel_run.toml`, set `weights = "baseline"` to use initial weights or `weights = "optimized"` to load the [saved scaling factors](#synaptic-weights). Choose the command for your region.

```bash
./build/hippomodel_run_DG --config config/hippomodel_run.toml
```

```bash
./build/hippomodel_run_CA3 --config config/hippomodel_run.toml
```

```bash
./build/hippomodel_run_CA1 --config config/hippomodel_run.toml
```

**Spike files are overwritten.** Each recorded group writes `results/spk_<group>.dat`. Save previous results before a rerun. Use separate working directories for concurrent experiments. Run records from time zero, including the initial transient. Optimize discards the settling interval before each measurement.

### Run all three regions

For fixed weights, run **DG → CA3 → CA1** in order. For new optimization, set `weights = "optimized"` and the three `weights_file` paths in the Run TOML, then follow this sequence.

| Order | Commands from Step 3 | Check before continuing |
| --- | --- | --- |
| 1 | Optimize DG, then run DG | `results/spk_DG_GC.dat`, `results/spk_EC_LEC.dat` and `results/spk_EC_MEC.dat` feed CA3. |
| 2 | Optimize CA3, then run CA3 | `results/spk_CA3_PC.dat` feeds CA1 together with the layer III EC recordings. |
| 3 | Optimize CA1, then run CA1 | Inspect `results/spk_CA1_PC.dat` and the other monitored populations. |

Optimize exports scaling factors. Run generates the spike files for the next region. If you already have matching upstream recordings, you can start with CA3 or CA1.

## Adding a neuron type or a connection

Open [network/src/region/](network/src/region/) and select `DG`, `CA3` or `CA1`. The [C++ file guide](network/README.md#choose-what-to-edit) covers cell models, connection definitions, weights, delays and optimization bounds. The [CA1 SCA walkthrough](network/README.md#adding-a-neuron-type-or-a-connection) follows a new cell type and projection from the HDF5 generator through C++ setup, TOML recording, optimization and tests. To change the loss formula, edit the [regional evaluators](network/README.md#change-the-loss-function) and repeat Step 2.

## Troubleshooting the executable

If startup reports an undefined `setUserConnectivity` symbol, check which CARLsim libraries the program loads. They should resolve to the userconn installation selected in Step 2.

```bash
ldd build/hippomodel_optimize_DG | grep carlsim
```

See [tests and troubleshooting](network/README.md#tests-and-troubleshooting) for input coverage, factor files and CTest commands.

## Network dynamics and spatial firing

The analysis scripts are under [figures/activity/](figures/activity/). Paths in the sections below start at the repository root. If you are still in `network/`, run `cd ..` first.

These scripts analyze the activity measures in Figs. 4 and 5. Their correspondence to the original figure exports has not been verified.

| Panel | Analysis | Required data |
| --- | --- | --- |
| 4c | [Nelder–Mead comparison](figures/activity/OptFIgure_Ablation.m) | Four sets of optimization logs. The script currently references scale500 files. |
| 4d | [Spatial correlation and beta power](figures/activity/CorrPSD_analysis_beta.m) | `locs_DGGC.dat` and four DG granule-cell recordings for the low and high target combinations. |
| 5a | Rasters, correlations, rates and power spectra for [DG](figures/activity/demoOAT_DG_modify_updated.m), [CA3](figures/activity/demoOAT_CA3_modify_updated.m) and [CA1](figures/activity/demoOAT_CA1_modify_updated.m) | Regional spike trains, cell positions in neuron ID order and the analysis intervals. |
| 5b,c | [Spatial firing maps and information distributions](entorhinal/test_ECGrid_PlaceCell_SimData_loadMEC_selectedFiltered_zscore_jet_spatialScoreHist_KDE_area1_sharedY.py) | The trajectory and corresponding spike times and cell IDs. |

For the MATLAB spike analyses, work in a separate copy of [figures/activity](figures/activity/). Set [initOAT.m](figures/activity/initOAT.m) to the local CARLsim Offline Analysis Toolbox, verify `which SpikeReader` in MATLAB and place the `locs_*.dat` position files beside the scripts. Relative `../results/` paths refer to the directory one level above `activity/`. The ablation script has a separate `baseDir`. Review each file list before execution.

The repository does not include the original Fig. 4a benchmark series or the artwork for Fig. 4b. The [network guide](network/README.md#reproducing-the-preprint) describes the inputs needed to reproduce a study run.

## Generator input checksums

<details>
<summary>External input files and SHA-256 checksums</summary>

To verify the complete set of anatomical and MEC inputs on Linux, place the files at the listed paths and run this command from the repository root.

```bash
awk -F '\t' 'length($3) == 64 && $3 ~ /^[0-9a-f]+$/ {print $3 "  " $1}' README.md | sha256sum -c -
```

```text
relative_path	bytes	sha256
connectivity/EC_dist/1-DG39DY_Lateral_mat.npy	693216	2dcf50857f40495d629e8cc895c58157b56db80c719542811f48ce4dca043abe
connectivity/EC_dist/1-DG39DY_Medial_mat.npy	751328	f9c7f1e7854a7c86170885ff90d67e270a3e17fb0564485be507406af525ef9b
connectivity/EC_dist/10-DG25FB_Lateral_mat.npy	693216	0e56c6eed0264a729d1f324328d2116c8994a6de996c237fd16e6bd4002f060e
connectivity/EC_dist/10-DG25FB_Medial_mat.npy	751328	24dda0fc9f3b97ea08da60aa4464aa5c08be006377aa9a321ed45f14771b9544
connectivity/EC_dist/11-DG35DY_Lateral_mat.npy	693216	5f19faf452e90ca5efeac7994281a82b7fd948642507a3c912fcfea399ed4ea7
connectivity/EC_dist/11-DG35DY_Medial_mat.npy	751328	eea5478cbf0692f47bf20f56bb9d7a2226c4ff94331eef3500528c58523edee0
connectivity/EC_dist/12-DGEC18FB_Lateral_mat.npy	693216	e3728de7136a382ae27db8737e648956be27f3c62445f7394dbf313f4b70bb8c
connectivity/EC_dist/12-DGEC18FB_Medial_mat.npy	751328	b9f4163dc0d8f3fa8c24ddb543d4b549ee2d3aaa38969cb4266b97b7232f1d3f
connectivity/EC_dist/13-DGEC11DY_Lateral_mat.npy	693216	a7580ea78165da013131d17d066c6e2fd64ac444ea0a43684470c48d78768464
connectivity/EC_dist/13-DGEC11DY_Medial_mat.npy	751328	7bce8be151b4b7f577d082c59275400374a47b2ca460331799f0de2eb24907fc
connectivity/EC_dist/2-DG36DY_Lateral_mat.npy	693216	adc3e01de368f85f9e8867e0f2f9864dccf42dbf35a199d772d0fd762cc7a4ff
connectivity/EC_dist/2-DG36DY_Medial_mat.npy	751328	d26256417e6950e7fa9a497311ddbceefe5e414e7fdf4a39478c9c57bf6725e2
connectivity/EC_dist/3-DGEC16DY_Lateral_mat.npy	693216	79a8acccfb9f09d5461347cbf6b7bb230e59e59e169a72473026fac1b02806ae
connectivity/EC_dist/3-DGEC16DY_Medial_mat.npy	751328	8142c87e76659d5d7cdc973ef40eadb096fa888437b4b07b1e7f69c7efe8e60f
connectivity/EC_dist/4-DGEC15FB_Lateral_mat.npy	693216	2efcedf1c3cc74a4eaf468d4d172ca3ef1056a81f93b1e44eab07dd0475dd984
connectivity/EC_dist/4-DGEC15FB_Medial_mat.npy	751328	a752457d7c4f36e1f67000bbb0f2dcdd1169b86e98d1e4e218a8dcfe51ba5897
connectivity/EC_dist/5-DG24FB_Lateral_mat.npy	693216	218ecdd61d35a7c29a7a9e2f438c84b8602dc384a8c3883d087470e824a4c002
connectivity/EC_dist/5-DG24FB_Medial_mat.npy	751328	7da690f229d05b1093a5bd39fe774894ee4f08a9354652e319b071de9414ec55
connectivity/EC_dist/6-DG44FB_Lateral_mat.npy	693216	73a4ef40236272529ff248ef100d0a3c1b530a67aaa6757896624009c997928d
connectivity/EC_dist/6-DG44FB_Medial_mat.npy	751328	814eb850cd2f0ee3b22a169e4314d5c8f1ed7393845010bf56728c29a8cd063d
connectivity/EC_dist/7-DG44DY_Lateral_mat.npy	693216	5f6f6ccd887c6c3f81e89cd074dbe33611bfe469e0d7c2cbd463907099d8ea8e
connectivity/EC_dist/7-DG44DY_Medial_mat.npy	751328	646ef615ed351d73e779226629bd209ff95dc303931d7a95f74bb936108872bb
connectivity/EC_dist/8-DG43DY_Lateral_mat.npy	693216	8a8823bb446b9f1b7343428abe091d2ac5d56a290ff525af46ae0c5e4f9a8701
connectivity/EC_dist/8-DG43DY_Medial_mat.npy	751328	89d9404d56a9d7f15e25ec7dbf239328a9d62f3e0da2228b17279605af6b42db
connectivity/EC_dist/9-DG34FB_Lateral_mat.npy	693216	ccd716469d73a5b0b4f675d833ac26ae92dc29e38ede5a767a23ddae50cac51c
connectivity/EC_dist/9-DG34FB_Medial_mat.npy	751328	ebc388a80fa55faf52ec4a78b58279b182fedde852c93286fa9cddb5018140fe
connectivity/Associational/CA3assoc_spline_data_less-skew.pickle	15714	9f6686ce0704a4b3089e37d8c7007df97f8668d2953bd27b9fc62092e97f7a74
connectivity/Associational/rad_ori_split.pickle	268	2d6531407721b20a950b8c2f838289d800d08e0290bda934766e5969c821a121
connectivity/MossyFiber/data_MFsynFactor_noconditions.pickle	257	9894601cba1d35ee94be607847f56cb4bfc85fa30dfad22ab3d3e7b4e4c0e60f
connectivity/SchafferCollaterals/data_CA3a-CA1_con.pickle	1120	22faf92dc3984925ac95b79f2bfb04c209f062b0557860a690da9baa18c0a7f1
connectivity/SchafferCollaterals/data_CA3b-CA1_con.pickle	1120	3ec94abaa5126d9d8f5d51ad8c18bfd248e997fba6465019f49ebf141bce64c0
connectivity/SchafferCollaterals/data_CA3c-CA1_con.pickle	1305	95479a73584d1f57081669aafb19695e71dd81b97e3d386a963e57c8522d0750
connectivity/SchafferCollaterals/rad_ori_split_CA1.pickle	268	f77aae06417bdd47225556a7bcbd62750f15710c070f3852737d8f38ea2526b9
entorhinal/gridCellTopography.pickle	710	894e3c74624c8d1c98af0d9cf2ac76a419f166dc6fc0d567a2b67a8e6ec6e5f8
entorhinal/gridMapCoefficients.pickle	380	2d560f21721ff65940a8c4727bc957dedc8f67ead3a0b84d86e108b3dcdecf7a
```

</details>

## Related preprint

Gene J. Yu, Chenlin Xu, Lars Niedermeier, Xiang Zhang, Hongwei Dong and Dong Song. [A Large-Scale Anatomically and Electrophysiologically Constrained Model of Hippocampus at Behavioral Time Scales](https://doi.org/10.21203/rs.3.rs-11447128/v1). Research Square, version 1. [Methods and figure legends](https://pmc.ncbi.nlm.nih.gov/articles/PMC13738966/)

## Optional small DG example

After [Step 2](#step-2-build-the-executables), run the [small DG example](network/example_networks/README.md) from `HippoModel/network/`. It generates synthetic connectivity and Poisson input locally. A single evaluation reports nine population rates and a total loss. The 1,384 cells include the EC inputs. The example rates have no biological calibration.

```bash
./example_networks/DG_small/run_example.sh build
```

To fit the same synthetic network and replay it with optimized scaling factors, use the optional `--optimize` argument. Each invocation creates a new directory under `network/example_networks/DG_small/runs/`.

```bash
./example_networks/DG_small/run_example.sh build --optimize
```

## Contact
For questions, suggestions, or collaborations, please contact:
Gene Yu: gene.jong.yu@gmail.com
Chenlin Xu: jasonchenlinxu@outlook.com
Dong Song: dsong@usc.edu



