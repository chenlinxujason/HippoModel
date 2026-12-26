## Small DG network with Poisson input

The [small DG example](../../README.md#optional-small-dg-example) in the main README gives the commands for a single evaluation and an optional optimization. This guide explains the inputs, settings and outputs.

### Single evaluation

The script reuses the configured build directory, enables `HIPPOMODEL_BUILD_EXAMPLES` and prints a new directory under `DG_small/runs/`. It runs on the CPU by default. The CUDA-enabled userconn installation still needs a visible NVIDIA GPU. Set `SIM_MODE=GPU` to run on the GPU. If needed, set `CARLSIM_LIB_DIR` to the directory containing the matching userconn libraries.

1. [make_example_DG_data.cpp](DG_small/make_example_DG_data.cpp) writes `data/example_DG_scale5000.h5` and `data/candidates_x0.csv`. The CSV contains one row of 67 unit scaling factors.
2. [example_DG_simulate.toml](DG_small/config/example_DG_simulate.toml) selects candidate mode in `hippomodel_optimize_DG`. The program settles for 25 s, records for 10 s and evaluates the candidate once.
3. Read `simulate/DG_training_scale5000/evaluations.csv` for the firing rates of the nine DG populations, correlation, band ratios and loss. The corresponding `metadata.csv` includes both EC rates. The console prints the nine rates and loss.

### Change the EC activity

The network contains 240 granule cells, 10 mossy cells and two cells in each of seven interneuron populations. The two external groups add 460 lateral and 660 medial entorhinal neurons. The generator draws synapse counts from pathway-specific Poisson distributions and favors nearby presynaptic neurons along the septotemporal axis. This connectivity sampling is separate from spike generation.

[DGNetworkBuilder.cpp](../src/network/DGNetworkBuilder.cpp) allocates one `PoissonRate` array per EC group and calls `setSpikeRate` after `setupNetwork()`, following [CARLsim6 Tutorial 9](https://uci-carl.github.io/CARLsim6/tut9_dastdp.html). Each neuron receives the group's constant rate in Hz. The random stream continues across evaluations. There is no theta modulation or spike-file replay.

```toml
[inputs.DG.EC_LEC]
poisson_rate_hz = 2.0

[inputs.DG.EC_MEC]
poisson_rate_hz = 2.0
```

Edit these entries in the [three templates](DG_small/config/) before launching a new trial to use the same drive for the baseline, search and fixed-weight simulation. Each DG input accepts either `poisson_rate_hz` (finite, 0–1000 Hz) or `file`. CA3 and CA1 require file inputs.

### Optimize and run the DG network

With `--optimize`, the script runs the single evaluation above, followed by two steps.

1. [example_DG_optimize.toml](DG_small/config/example_DG_optimize.toml) starts a short Nelder–Mead optimization. Initialization evaluates 68 vertices for 67 parameters. `max_iterations = 3` allows up to two more search iterations. Expect several minutes on CPU. Check `optimize/DG_training_scale5000/evaluations.csv` and `optimize/DG_best_scaling_factors(scale5000).txt`.
2. [example_DG_run.toml](DG_small/config/example_DG_run.toml) loads that export into a fresh network and records 35 s. Check `run.log` for the weight table and `results/spk_DG_*.dat` for nine **output** recordings. Compare activity over 25–35 s with the optimizer's recording window. The simulation with optimized scaling factors starts from a fresh network, so the measurements can differ from the optimizer's best evaluation.

The script saves the resolved TOMLs, synthetic connectivity, reference spectrum and logs together. Paths in the saved TOMLs are relative to that trial directory. Use a new directory for each repeat to preserve the previous recordings.
