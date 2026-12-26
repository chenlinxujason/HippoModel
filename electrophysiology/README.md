# Single-neuron-level optimization of synaptic dynamics

[Stage 1](https://pmc.ncbi.nlm.nih.gov/articles/PMC13738966/) optimizes synaptic conductance and decay kinetics to match the half-height width (HHW, ms) and peak amplitude (AMP, mV) of a unitary postsynaptic potential (PSP). Stage 2 adjusts conductances in the network while holding the kinetics fixed.

## Interpreting the panels

Run the [MATLAB preview commands](../README.md#unitary-postsynaptic-potentials) from the repository root. MATLAB R2022a produced one figure per script.

- [Inter-regional PSPs](InterRegion/plot_conn_PSP_izhi_inter.m) use the three `*_cross_conn.csv` tables, their input names and their local neuron names. Each row of panels follows an afferent population. Each column follows a postsynaptic population.
- [Intra-regional PSPs](IntraRegion/plot_conn_PSP_izhi_intra.m) use `DG_conn.csv`, `CA3_conn.csv`, `CA1_conn.csv` and the three `intra_*.csv` tables. The first column illustrates intrinsic firing in response to current injection.
- Each directory contains the neuron and pulse functions used by its script. Preserve row order. Cell parameters, decay constants and gains are specified in the tables. `Wt_init` and `Wt_opt` select nominal weights for the initial and optimized traces. `DataBorrow` equal to `--` suppresses the initial trace. Record the experimental source or the rationale for borrowing parameters separately.

Both scripts use the PSP scale bars in [Fig. 3a,b](https://pmc.ncbi.nlm.nih.gov/articles/PMC13738966/figure/F3/), 0.5 mV vertically and 100 ms horizontally. Each PSP axis covers 200 ms. Large responses occupy additional vertical space at a constant voltage scale. Gray curves show the initial response where available. Red and blue curves show optimized excitatory and inhibitory responses. The intrinsic spike traces in the first column have their own axes.

## Single-connection optimization example

[optimize_Izhi_PSP.m](optimize_Izhi_PSP.m) uses `lsqnonlin` and `MultiStart` to optimize `tau_fast` and `Wt` for one connection. The example targets are `targeted_HHW = 19.5` ms and `targeted_amp = 0.131` mV. Check for both Optimization Toolbox and Global Optimization Toolbox before running. The MATLAB session needs one copy of the neuron helpers on its path.

```bash
cd electrophysiology
matlab -batch "addpath(fullfile(pwd,'InterRegion')); assert(exist('createOptimProblem','file') > 0,'Global Optimization Toolbox required'); rng(42,'twister'); optimize_Izhi_PSP"
```

The seed above is an example. The function prints the optimized parameters and the resulting PSP amplitude and HHW, then plots the optimization trajectory. It has no batch export. The validation environment stopped at `createOptimProblem`. Reconcile the following before using this example to reconstruct Stage 1.

| Quantity | Current example | Reference for reconstruction |
| --- | --- | --- |
| Objective | Sum of squared AMP and HHW residuals | The preprint defines a sum of absolute errors |
| Decay kinetics | Fixed slow-to-fast ratio of 10.75 | Receptor-specific relations in Methods |
| Presynaptic input | `1/step_size + 0.39` | The matrix scripts use a unit event |
| Initial estimate | `[35.5, 0.5]` | Both values exceed the supplied upper bounds `[30, 0.2]` |
| Postsynaptic model | One set of CA1 parameters | Match the cell subtype, holding potential and gains to each pathway |

## Relating the tables to Stage 2

Match the presynaptic and postsynaptic names in the PSP tables to the active `sim.connect` calls in the [regional C++ sources](../network/src/region/). Each region defines its own connection order and initial synaptic weights in C++ (`baseline`). These initial values can come from Stage 1 or be set by the user. Compare the [network-optimized weights](../README.md#synaptic-weights) before spatial modulation.

**CA3 PC → CA3 PC.** The [first data row](IntraRegion/CA3_conn.csv) gives `Wt_init = 0.181` for the initial PSP. The [initial network weight](../network/src/region/CA3/CA3BaselineWeights.cpp) is 1% of that value, or `0.00181`. The earlier 1/10 network program applied a factor of `4.59497`. Its product, `0.0083168957`, rounds to the tabulated `Wt_opt = 0.008316896`. Columns 18 and 19 of the CA3 tables also contain the initial network weight and optimized weight. The MATLAB plotters read columns 11 and 12.

For all 67 DG and 61 CA3 projections the earlier initial weight multiplied by its scaling factor agrees with `Wt_opt` within 1e-8. The source snapshots were `main_largescalemodel_EC_DG_div_Opt.cpp` and `main_largescalemodel_CA3type2(sfa)_div_Opt.cpp`. This is an arithmetic check against the tables. It does not identify a particular figure-producing run. CA1 still requires a verified factor set.

The current CA3 initial weights agree with those in the earlier CA3 program. In DG, 60 current initial weights differ from those in the earlier program. Reusing its factors with the current initial weights changes the nominal weights. Use the [factor file](../network/README.md#use-network-optimized-synaptic-weights) from the matching network revision.

For a complete reconstruction, retain each projection's experimental AMP and HHW, citation, cell parameters, holding potential, spike convention, optimized synaptic parameters, any adjustment to the initial weight, run identifier and final scaling factor. Confirm the nominal weight and any location-dependent modulation separately.
