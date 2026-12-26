# HippoModel

**Preprint authors**  ·  Gene J. Yu, Chenlin Xu, Lars Niedermeier, Xiang Zhang, Hongwei Dong and Dong Song<br>
**Corresponding author**  ·  Dong Song<br>
Gene J. Yu and Chenlin Xu contributed equally to the study.

## Overview

**HippoModel** is a CARLsim6-based C++ package for running and optimizing a **large scale mechanistic spiking neuronal network model of the rat hippocampus**. The model includes **25 neuron types** and **187 neuron-type to neuron-type connections** across the dentate gyrus (DG), CA3 and CA1.

HippoModel supports two stages of optimization followed by network simulation.

- **Single-neuron-level optimization (Stage 1)** adjusts synaptic parameters to match the **half-height width (HHW)** and **peak amplitude (AMP)** of a unitary postsynaptic potential (PSP).
- **Network-level optimization (Stage 2)** adjusts synaptic weight scaling factors to match firing rates, population correlations and oscillatory activity.
- **Network simulation** uses initial or optimized synaptic weights. Spike trains recorded in DG and CA3 provide input to the next region along the DG → CA3 → CA1 pathway.

The [preprint](https://doi.org/10.21203/rs.3.rs-11447128/v1) describes the 1/10-scale model. Other network scales can be simulated with matching connectivity and spike trains.

---

## Repository Structure

### Project layout

```text
HippoModel/
├── electrophysiology/              Stage 1 optimization and PSP matrices (Fig. 3)
│   ├── optimize_Izhi_PSP.m         Optimize one connection for PSP HHW and amplitude
│   ├── InterRegion/                Inter-regional PSPs and parameter tables
│   └── IntraRegion/                Intra-regional PSPs and neuronal firing traces
├── connectivity/                   Anatomical connectivity generation
│   ├── settings.py                 Set population sizes, network scale and output paths
│   ├── generate_connectivity.py    Generate the connectivity HDF5 file
│   └── fast_sampler.pyx            Sample synaptic connections with Cython
├── entorhinal/                     Medial entorhinal cortex (MEC) spike train input
│   ├── RatMovement.py              Generate the trajectory
│   ├── GridCell.py                 Model grid cell activity
│   └── test_GridCell_adjustmean.py Generate MEC spike trains at a target mean rate
├── network/                        CARLsim6 simulation and Stage 2 optimization
│   ├── config/                     Configure optimization and simulation in TOML
│   ├── include/hippomodel/         C++ headers
│   ├── src/                        Network construction, loss functions and optimization
│   ├── tools/                      Entry points for optimization and simulation
│   ├── unittest/                   Unit and integration tests
│   └── example_networks/DG_small/  Small DG network with Poisson input
├── figures/
│   ├── connectivity_matrices/      Inter- and intra-regional connectivity (Fig. 2)
│   └── activity/                   Network dynamics and spatial firing (Figs. 4 and 5)
└── requirements-figures.txt        Python dependencies for figure generation
```

**Model inputs**  ·  [Stage 1 optimization](#single-neuron-level-optimization-of-synaptic-dynamics)  ·  [Anatomical connectivity](#generate-connectivity)  ·  [MEC spike trains](#generate-mec-spike-trains)  ·  [LEC Poisson input](#lec-poisson-input)

**Figures**  ·  [Connectivity matrices](#connectivity-matrices)  ·  [PSP matrices](#unitary-postsynaptic-potentials)  ·  [Network dynamics and spatial firing](#network-dynamics-and-spatial-firing)

**Run HippoModel**  ·  [Requirements](#requirements)  ·  [1. Configuration](#step-1-configuration)  ·  [2. Build](#step-2-build-the-executables)  ·  [3. Optimize or run](#step-3-optimize-or-run-the-network)

**First run without the study data**  ·  [Build the executables](#step-2-build-the-executables), then run the [small DG example](#optional-small-dg-example) with synthetic connectivity and Poisson input.

### Requirements

For network simulation and optimization, use Linux, Bash, CMake 3.22 or later, a C++17 compiler with OpenMP, Boost, HDF5, HighFive and zlib. The model uses the CUDA-enabled **CARLsim6 userconn** extension, which provides `setUserConnectivity`. The build requires matching source and installed libraries. A visible NVIDIA GPU is required even in CPU mode. Distribution of the userconn extension is pending.

The MATLAB PSP scripts and Python connectivity plots run independently of CARLsim.

<details>
<summary><strong>Dependencies for testing, generating inputs and plotting figures</strong></summary>

| Workflow | Software and hardware |
| --- | --- |
| [C++ tests](network/unittest/README.md) | The network dependencies plus GoogleTest. The [small DG example](#optional-small-dg-example) also uses Python 3. |
| [Connectivity matrices](#connectivity-matrices) and [MEC activity](#generate-mec-spike-trains) | Python 3.11 with NumPy, SciPy, pandas, h5py and Matplotlib. Versions are pinned in [requirements-figures.txt](requirements-figures.txt). |
| [Connectivity generation](#generate-connectivity) | The Python environment above plus a C compiler, Cython, MPI and mpi4py. |
| [Unitary PSPs and Stage 1 optimization](#unitary-postsynaptic-potentials) | MATLAB. The plots were tested with R2022a. Stage 1 optimization also requires Optimization Toolbox and Global Optimization Toolbox. |
| [Network activity analyses](#network-dynamics-and-spatial-firing) | MATLAB with the CARLsim Offline Analysis Toolbox for spike recordings and Signal Processing Toolbox for spectral analysis. Spatial firing maps use Python. |

</details>

<details>
<summary>Tested environment and scope of validation</summary>

The C++ build used Ubuntu 20.04.6 LTS, CMake 3.22.4, GCC 9.4.0, Boost 1.71.0, HDF5 1.10.6, HighFive 2.7.1 and OpenMP 4.5. All six CTest entries passed, including the synthetic DG network. The Python plotting tests used Python 3.11.4. The generator import and sampler checks used Cython 3.0.0 and mpi4py 3.1.6.

Both MATLAB PSP scripts produced figures. The Stage 1 optimizer stopped at `createOptimProblem` on the USC Neural Modeling and Interface Lab workstation. The full 1/10-scale simulation still requires the original run configuration, simulator revision, inputs and optimized scaling factors.

</details>

### Network simulation and optimization

The [C++ reference](network/README.md) explains how to change neuron types, connections and loss functions. Use the [optimization TOML](network/config/hippomodel_optimization.toml) to optimize scaling factors or the [run TOML](network/config/hippomodel_run.toml) to simulate the network. Run DG, CA3 and CA1 in sequence so each region has the spike trains it needs. The executables read the TOML files at startup. After editing a TOML file, restart the executable without rebuilding it.

<details>
<summary><strong>Step 1. Configure connectivity, spike trains and weights in the two TOML files</strong></summary>

### Step 1. Configuration

Run Steps 1–3 from `HippoModel/network/`. On the USC Neural Modeling and Interface Lab workstation, the repository root is `$HOME/CARLsim/projects/HippoModel`. From the root of your checkout, enter the network directory and create the input and output directories.

```bash
cd network
mkdir -p inputs results
```

Replace `<Region>` with `DG`, `CA3` or `CA1`.

| Task | Configuration file | Executable |
| --- | --- | --- |
| Optimize synaptic weight scaling factors | [hippomodel_optimization.toml](network/config/hippomodel_optimization.toml) | `hippomodel_optimize_<Region>` |
| Run the network with fixed synaptic weights | [hippomodel_run.toml](network/config/hippomodel_run.toml) | `hippomodel_run_<Region>` |

**Before running DG → CA3 → CA1**, set the paths in both files to the same connectivity HDF5 and matching spike trains. The supplied templates use different network scales. Replace the example paths with the locations of your files. The study recordings and HDF5 file are external inputs.

#### How to configure the two TOML files

Edit the existing keys for the region you want to run. Each executable checks the settings for its own task.

| Section | File | What to set |
| --- | --- | --- |
| `[paths.<Region>]` | Both | Set `connectivity_h5` to the HDF5 file. With `network_scale = "auto"`, the label comes from the final `_scaleN` in the filename. In the optimization file, set `target_psd_file` and `output_dir`. |
| `[inputs.<Region>.<population>]` | Both | Use `file` for recorded spike trains. DG also accepts `poisson_rate_hz` for either EC input. Choose one source per group. |
| `[simulation]` | Both | Set `seed`, `num_gpus` and `integration_step`. To choose the backend, add `mode = "CPU"` or `mode = "GPU"` (default). |
| `[run]` | Run | Set `run_time` in whole seconds (40 in the supplied file) and choose `weights` as described below. |
| `[run.spike_monitor.<Region>]` | Run | Set a group to `"DEFAULT"` to write its spike file. Set it to `"NULL"` or omit it to skip recording. |
| `[optimizer]` | Optimize | Set the loss threshold `tolerance` and iteration limit `max_iterations`. |
| `[loss.<Region>]` | Optimize | Set settling time `Run_Time` and recording duration `Measure_Time` in whole seconds, firing-rate targets and bounds, correlation and oscillation targets. |

#### Connectivity and spike files

Place the HDF5 and spike files or symbolic links under `network/inputs/`. Paths in the TOMLs resolve from the launch directory (`network/`). For example, edit these keys in `[paths.DG]`, `[paths.CA3]` and `[paths.CA1]` for the original 1/10 file.

```toml
connectivity_h5 = "inputs/CA1EC_scale2_DGMC_scale5_data_divergence_scale10.h5"
network_scale = "auto"
```

For recorded inputs, set the `file` keys as shown below. The four `inputs/` names are local aliases. DG can use the first two recordings or [generate LEC spike trains directly in CARLsim6](#lec-poisson-input) alongside the MEC recording. If starting with CA3 or CA1, supply the upstream recordings listed for that region. The [EC input inventory](entorhinal/README.md) identifies the original files.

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

#### Synaptic weights

The [preprint Methods](https://pmc.ncbi.nlm.nih.gov/articles/PMC13738966/) use the synaptic conductances optimized in Stage 1 as the **initial synaptic weights** for Stage 2. You can also define your own initial weights in [DG](network/src/region/DG/DGBaselineWeights.cpp), [CA3](network/src/region/CA3/CA3BaselineWeights.cpp) and [CA1](network/src/region/CA1/CA1BaselineWeights.cpp). Rebuild after changing those C++ tables. The [PSP tables](electrophysiology/README.md#relating-the-tables-to-stage-2) are used separately for plotting.

For each neuron-type to neuron-type connection, **network-optimized synaptic weight = initial synaptic weight × optimized scaling factor**, before any location-dependent adjustments.

- **Run with initial weights** — set `weights = "baseline"` in `[run]`. Each scaling factor is 1.
- **Run with previously optimized weights** — set `weights = "optimized"`. Uncomment `weights_file` in each relevant `[paths.<Region>]` section of `hippomodel_run.toml` and point it to the saved factors. Use the initial weights from the same experiment.
- **Optimize new weights** — set both columns below. Optimize writes the factors on successful completion. Run reads them with `weights = "optimized"`. Changing the factor file requires only a restart.

| Section | `weights_file` in `hippomodel_run.toml` | `output_dir` in `hippomodel_optimization.toml` for a new optimization |
| --- | --- | --- |
| `[paths.DG]` | `"outputs/fit/DG/DG_best_scaling_factors(scale10).txt"` | `"outputs/fit/DG"` |
| `[paths.CA3]` | `"outputs/fit/CA3/CA3_best_scaling_factors(scale10).txt"` | `"outputs/fit/CA3"` |
| `[paths.CA1]` | `"outputs/fit/CA1/CA1_best_scaling_factors(scale10).txt"` | `"outputs/fit/CA1"` |

</details>

<details>
<summary><strong>Step 2. Build the six CARLsim6 executables</strong></summary>

### Step 2. Build the executables

From `HippoModel/network/`, use the paths to your installed CARLsim6 userconn libraries and matching source tree. The example uses the paths on the USC Neural Modeling and Interface Lab workstation. The build creates `hippomodel_optimize_<Region>` and `hippomodel_run_<Region>` for each region.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DHIPPOMODEL_CARLSIM_PREFIX="$HOME/CARLsim/userconn/carlsim" \
  -DHIPPOMODEL_CARLSIM_SOURCE="$HOME/CARLsim/userconn/CARLsim6" &&
cmake --build build -j 4 &&
ls build/hippomodel_{optimize,run}_{DG,CA3,CA1}
```

Use a fresh build directory if you switch CARLsim installations. After changing a `.cpp` or `.h` file, rebuild with `cmake --build build -j 4`. [RuntimeConfig.cpp](network/src/config/RuntimeConfig.cpp) reads the TOML at startup, so changing file paths, targets, run duration or scaling factor files requires only a restart.

</details>

<details>
<summary><strong>Step 3. Optimize or run DG → CA3 → CA1</strong></summary>

### Step 3. Optimize or run the network

Stay in `network/`. **Optimize** saves one scaling factor for each neuron-type to neuron-type connection. **Run** generates the spike trains for the next region. To simulate the network with initial or previously optimized synaptic weights, go directly to [Run](#run-the-network-with-fixed-synaptic-weights).

#### Optimize the scaling factors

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

The optimizer minimizes the sum of firing-rate loss, population correlation loss and oscillation loss. Look in the region’s `output_dir` for the Nelder–Mead log, component errors and `<Region>_best_scaling_factors(scaleN).txt`. DG also writes `DG_training_scaleN/evaluations.csv` and `metadata.csv`. DG refuses an existing training directory. CA3 and CA1 can overwrite earlier logs.

<details>
<summary>Nelder–Mead settings and reference spectra</summary>

With the supplied settings, if the best loss improves by less than 1.5% over 12 iterations, the next iteration rebuilds the simplex. The optimizer keeps the best vertex and perturbs each of its scaling factors by a log-normal multiplier with log standard deviation 0.3, clipped to the allowed bounds. Initialization counts as iteration 1. Each rebuild consumes one iteration. Optimization stops at the loss tolerance or iteration limit.

The CA3 template references a DG spectrum and the CA1 template references a CA3 spectrum. Check those paths for your experiment. The current objective uses the beta power ratio. The full-spectrum discrepancy and gamma error are excluded. See [search settings and loss functions](network/README.md#set-the-targets-and-search-settings).

</details>

#### Run the network with fixed synaptic weights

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

#### Run all three regions

For fixed weights, run **DG → CA3 → CA1** in order. To optimize and then simulate each region, set `weights = "optimized"` and the three `weights_file` paths in the Run TOML, then follow this sequence.

| Order | Optimize and run | Check before continuing |
| --- | --- | --- |
| 1 | Optimize DG, then run DG | `results/spk_DG_GC.dat`, `results/spk_EC_LEC.dat` and `results/spk_EC_MEC.dat` feed CA3. |
| 2 | Optimize CA3, then run CA3 | `results/spk_CA3_PC.dat` feeds CA1 together with the layer III EC recordings. |
| 3 | Optimize CA1, then run CA1 | Inspect `results/spk_CA1_PC.dat` and the other monitored populations. |

If you already have matching upstream recordings, you can start with CA3 or CA1.

</details>

<details>
<summary><strong>Modify the model, run tests or troubleshoot the build</strong></summary>

### Adding a neuron type or a connection

Open [network/src/region/](network/src/region/) and select `DG`, `CA3` or `CA1`. The [C++ file guide](network/README.md#choose-what-to-edit) covers cell models, connection definitions, weights, delays and optimization bounds. The [CA1 SCA walkthrough](network/README.md#adding-a-neuron-type-or-a-connection) follows a new neuron type and connection from the HDF5 generator through C++ setup, TOML recording, optimization and tests. To change the loss formula, edit the [regional evaluators](network/README.md#change-the-loss-function) and repeat Step 2.

### Troubleshooting the executable

If startup reports an undefined `setUserConnectivity` symbol, check which CARLsim libraries the program loads. They should resolve to the userconn installation selected in Step 2.

```bash
ldd build/hippomodel_optimize_DG | grep carlsim
```

See the [C++ test guide](network/unittest/README.md#build-and-run) for CTest commands and [troubleshooting](network/README.md#tests-and-troubleshooting) for input coverage and scaling factor files.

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

</details>

### Model inputs and figures

Run the MATLAB and Python commands from the repository root (`HippoModel/`). If you are in `network/`, run `cd ..` first. When you already have the required HDF5 and spike trains, you can use them directly in [Step 1](#step-1-configuration).

<details>
<summary><strong>Stage 1 optimization and unitary PSP matrices (Fig. 3)</strong></summary>

#### Unitary postsynaptic potentials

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

#### Single-neuron-level optimization of synaptic dynamics

Stage 1 optimizes synaptic weight and decay kinetics to match the **half-height width (HHW, ms)** and **peak amplitude (AMP, mV)** of a unitary PSP for a given connection.

For example, [optimize_Izhi_PSP.m](electrophysiology/optimize_Izhi_PSP.m) uses `targeted_HHW = 19.5` ms and `targeted_amp = 0.131` mV. See the [Stage 1 optimization instructions](electrophysiology/README.md#single-connection-optimization-example) for the required toolboxes and command.

The matrix scripts use existing tables, and the C++ model reads its own initial weights. The [parameter guide](electrophysiology/README.md#relating-the-tables-to-stage-2) explains how to compare them.

</details>

<details>
<summary><strong>Python environment, anatomical connectivity and connectivity matrices (Fig. 2)</strong></summary>

#### Python setup

Create this environment once for connectivity generation, plotting and MEC spike generation. Reactivate it with `source .venv/bin/activate` in each new Bash session.

```bash
python3.11 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements-figures.txt
```

#### Generate connectivity

[generate_connectivity.py](connectivity/generate_connectivity.py) generates an HDF5 file containing population ID ranges, neuron positions and postsynaptic partners for each presynaptic neuron. Set population sizes and output paths in [settings.py](connectivity/settings.py). The [sampler](connectivity/stochastic_connectivity.py) imports the [Cython implementation](connectivity/fast_sampler.pyx) and falls back to Python if compilation fails.

<details>
<summary>Generate a new 1/10-scale HDF5 file with 32-bit IDs</summary>

1. Activate the [Python environment](#python-setup). Install MPI and a C compiler. Under `connectivity/`, place the four external input directories `EC_dist/`, `Associational/`, `MossyFiber/` and `SchafferCollaterals/`. Use only trusted pickle files.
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

#### Connectivity matrices

[plot_connectivity_matrices.py](figures/connectivity_matrices/plot_connectivity_matrices.py) reads an existing divergence HDF5 with 32-bit IDs and exports the inter-regional (Fig. 2e) and intra-regional (Fig. 2g) matrices for DG, CA3 and CA1. Choose a fresh output directory.

```bash
read -r -p "Absolute path to the 1/10 HDF5 file: " h5
python figures/connectivity_matrices/plot_connectivity_matrices.py --h5 "$h5" --out outputs/fig2
```

For one matrix, append `--panel intra --region DG`. The [plotter](figures/connectivity_matrices/plot_connectivity_matrices.py) exports counts and density as SVG files. It also saves the DG intra-regional panel as `Fig2g_DG_counts` and `Fig2g_DG_density` in SVG and PNG formats.

<details>
<summary>Fig. 2 source files and interpretation</summary>

The original EC → DG and EC/CA3 → CA1 scripts reference `CA1EC_scale2_DGMC_scale5_data_divergence_scale10.h5`. The remaining four reference `CA1_ECscale2_data_divergence_scale10_fixed.h5`. Both names indicate the same scale. Their equivalence remains unverified. The revised DG panel used the first file.

Rows are presynaptic and columns are postsynaptic. The plotting CSV selects panels using `Wt_init`. The HDF5 file supplies actual synaptic partners. The revised DG panel shows the neuron-type to neuron-type connections enabled in the [simulated network](network/src/region/DG/DGConnectionSetup.cpp). A blank panel does not establish anatomical absence.

Each panel has its own grayscale maximum. Density divides the contact count in a bin by the product of its presynaptic and postsynaptic population counts. LEC afferents use the transverse coordinate. Other afferents use the dorsoventral coordinate.

</details>

</details>

<details>
<summary><strong>Medial entorhinal cortex (MEC) spike train input</strong></summary>

#### Generate MEC spike trains

Use the [existing recordings](entorhinal/README.md) in [Step 1](#step-1-configuration) or activate the [Python environment](#python-setup) to generate MEC grid cell spike trains. For lateral entorhinal cortex (LEC) neurons, use [Poisson input](#lec-poisson-input).

1. Using only trusted files, put `gridMapCoefficients.pickle` and `gridCellTopography.pickle` in `entorhinal/`. In [test_GridCell_adjustmean.py](entorhinal/test_GridCell_adjustmean.py), point `fname_con` to the connectivity HDF5.
2. Select one `IDrange_EC_MEC` line and set `N_MEC` to match. For the study network, use `MEC` with `66000` for layer II or `MEC3` with `128000` for layer III.
3. **To change the firing rate**, edit `targeted_mean` in Hz (currently `2.4`). The `2.1` in `mean_str` labels the file only. Set `file_name` to a fresh output name, such as `"MEC2.dat"` or `"MEC3.dat"`.
4. Run the command below once per layer from the repository root. Use the resulting `.dat` files as MEC inputs in [Step 1](#connectivity-and-spike-files).

```bash
(cd entorhinal && python test_GridCell_adjustmean.py)
```

</details>

<details>
<summary><strong>Lateral entorhinal cortex (LEC) Poisson spike train input</strong></summary>

#### LEC Poisson input

LEC neurons receive a constant mean firing rate and generate random spike trains in CARLsim6. For example, to generate layer II LEC spikes at 2.1 Hz per neuron, replace the `file` line in the existing `[inputs.DG.EC_LEC]` section of the Run or Optimize TOML with the rate setting below.

```toml
[inputs.DG.EC_LEC]
poisson_rate_hz = 2.1
```

Keep `[inputs.DG.EC_MEC]` pointed at the MEC recording. In the Run TOML, set `EC_LEC = "DEFAULT"` under `[run.spike_monitor.DG]` so CA3 can replay `results/spk_EC_LEC.dat`. CA1 reads a separate layer III LEC spike file. See the [CARLsim6 example](entorhinal/README.md#generate-lec-poisson-spike-trains) for the C++ calls and layer sizes.

</details>

<details>
<summary><strong>Network dynamics and spatial firing (Figs. 4 and 5)</strong></summary>

#### Network dynamics and spatial firing

The MATLAB scripts in [figures/activity/](figures/activity/) and the Python script in [entorhinal/](entorhinal/) analyze the activity measures in Figs. 4 and 5. Their correspondence to the original figure exports has not been verified.

| Panel | Analysis | Required data |
| --- | --- | --- |
| 4c | [Nelder–Mead comparison](figures/activity/OptFIgure_Ablation.m) | Four sets of optimization logs. The script currently references scale500 files. |
| 4d | [Spatial correlation and beta power](figures/activity/CorrPSD_analysis_beta.m) | `locs_DGGC.dat` and four DG granule-cell recordings for the low and high target combinations. |
| 5a | Rasters, correlations, rates and power spectra for [DG](figures/activity/demoOAT_DG_modify_updated.m), [CA3](figures/activity/demoOAT_CA3_modify_updated.m) and [CA1](figures/activity/demoOAT_CA1_modify_updated.m) | Regional spike trains, cell positions in neuron ID order and the analysis intervals. |
| 5b,c | [Spatial firing maps and information distributions](entorhinal/test_ECGrid_PlaceCell_SimData_loadMEC_selectedFiltered_zscore_jet_spatialScoreHist_KDE_area1_sharedY.py) | The trajectory and corresponding spike times and cell IDs. |

For the MATLAB spike analyses, work in a separate copy of [figures/activity](figures/activity/). Set [initOAT.m](figures/activity/initOAT.m) to the local CARLsim Offline Analysis Toolbox, verify `which SpikeReader` in MATLAB and place the `locs_*.dat` position files beside the scripts. Relative `../results/` paths refer to the directory one level above `activity/`. The ablation script has a separate `baseDir`. Review each file list before execution.

The repository does not include the original Fig. 4a benchmark series or the artwork for Fig. 4b. The [network guide](network/README.md#reproducing-the-preprint) describes the inputs needed to reproduce a study run.

</details>

### Optional small DG example

<details>
<summary><strong>Run the small DG example with Poisson input</strong></summary>

After [Step 2](#step-2-build-the-executables), run the [small DG example](network/example_networks/README.md) from `HippoModel/network/`. It generates synthetic connectivity and Poisson input locally. A single evaluation reports nine population rates and a total loss. The 1,384 cells include the EC inputs. The example rates have no biological calibration.

```bash
./example_networks/DG_small/run_example.sh build
```

To optimize the scaling factors and run the same synthetic network with those factors, use the optional `--optimize` argument. Each invocation creates a new directory under `network/example_networks/DG_small/runs/`.

```bash
./example_networks/DG_small/run_example.sh build --optimize
```

</details>

---

## Citing

If you use HippoModel in your research, please cite the [Research Square preprint](https://doi.org/10.21203/rs.3.rs-11447128/v1). The [Methods and figure legends](https://pmc.ncbi.nlm.nih.gov/articles/PMC13738966/) describe the study configuration and analyses.

```bibtex
@misc{yu2026hippomodel,
  author = {Yu, Gene J. and Xu, Chenlin and Niedermeier, Lars and Zhang, Xiang and Dong, Hongwei and Song, Dong},
  title  = {A Large-Scale Anatomically and Electrophysiologically Constrained Model of Hippocampus at Behavioral Time Scales},
  year   = {2026},
  note   = {Research Square preprint, version 1},
  doi    = {10.21203/rs.3.rs-11447128/v1},
  url    = {https://doi.org/10.21203/rs.3.rs-11447128/v1}
}
```

---

## License

The HippoModel software license is pending. Please [contact the authors](#contact) with questions about reuse or distribution.

---

## Contact

For questions, suggestions, or collaborations, please contact the authors.

- Gene Yu — [gene.jong.yu@gmail.com](mailto:gene.jong.yu@gmail.com)
- Chenlin Xu — [jasonchenlinxu@outlook.com](mailto:jasonchenlinxu@outlook.com)
- Dong Song — [dsong@usc.edu](mailto:dsong@usc.edu)
