## C++ tests

Six CTest entries exercise the C++ model and optimizer. The integration test generates synthetic DG connectivity and uses CARLsim Poisson input. You can run the suite without the full connectivity dataset.

### Build and run

Complete [Step 2](../../README.md#step-2-build-the-executables) first. Install GoogleTest and run the following commands from `HippoModel/network/`. The tests reuse the CARLsim paths in `build/`. Keep a GPU visible for CUDA initialization even for CPU-mode tests.

```bash
cmake -S . -B build -DHIPPOMODEL_BUILD_UNITTESTS=ON
cmake --build build -j4
ctest --test-dir build --output-on-failure
```

Expect six passing executables. Newly linked executables search their embedded library directories before `LD_LIBRARY_PATH`. As an extra safeguard, CTest prepends the directory containing the configured `CARLSIM_LIBRARY` to the test library path. This matters on systems with multiple CARLsim builds, where loading the wrong library can produce an undefined symbol for `setUserConnectivity`. For a shorter run, use `ctest --test-dir build -LE integration --output-on-failure`. The five remaining executables include the core test that initializes CARLsim.

### What each executable checks

**`hippomodel_unittest_core`** checks the following behavior, including Poisson input validation, required optimized-weight files, and rejection of incompatible or malformed scaling factors.

- **Region definitions and bounds.** DG, CA3 and CA1 have 67, 61 and 59 pathways respectively. Each pathway has valid endpoints and a baseline weight. Bounds admit the all-ones starting vector, use each pathway’s own initial guess and reject a wrong-sized guess.
- **Analysis and configuration.** Tests cover population-mean relative errors, summation across populations, single-band and multiband oscillation losses, rejection of zero targets for scored terms, band-power ratios and normalized PSD length for 5, 2 and 1 ms bins. Config tests load an example, check the default simulation mode and reject invalid modes and unknown keys. Simplex rebuild configuration tests cover defaults and custom values for the improvement threshold, window length and jitter sigma. They also check that invalid values are rejected when ON and ignored when OFF.
- **Regional timing and key migration.** `RuntimeConfig.EvaluationTimesAreReadPerRegion` checks the supplied values. `EvaluationTimesAreIndependentPerRegion` loads distinct durations for DG, CA3 and CA1. `MissingOrNonPositiveEvaluationTimeIsRejected` covers missing values and values outside 1–100000 s. `OldAllCapsKeysAreRejected` checks the former loss-key spelling.
- **Input coverage.** The `InputCoverage` tests check invalid event IDs, truncated records and headers, the largest timestamp in an unordered file, an empty file, sufficient coverage, a short input and a missing file.
- **ProgressiveEI.** Tests check E/I scaling direction, bounds and the convergence flag, including a NaN firing rate. `BandFlagUsesTheLatestEvaluationOfTheReturnedPoint` checks that a bound-clamped repeat keeps the lowest loss and takes the latest band flag.
- **DG connection generation.** Tests check weights, the 1.19 factor for infrapyramidal EC input, distance/velocity delays, the 1–20 ms limits and reproducible 0 or +1 ms jitter for repeated synapses.

**`hippomodel_unittest_nelder_mead` and `hippomodel_unittest_nelder_mead_allei`** each run the 17 tests in `NelderMeadAllEITests.inc` for Method 1 (All EI). The former includes the workflow header `NelderMead.h`, the latter its identical copy `NelderMead_AllEI.h`. Ten cover bounds, quadratic improvement and convergence, duplicate handling, NaN losses and re-evaluation of an infeasible initial vertex with a supplied objective. Four check the rank schedule, initial band status and logging.

- `EIVisitsTheRanksInTurn` checks seven successive EI starts on a three-vertex simplex, including wraparound.
- `InBandVerticesAreSkipped` checks that EI skips every iteration when all vertices are in band.
- `SuppliedInBandStatusIsUsed` checks that the first rank scan honors band flags supplied with the initial simplex.
- `LoggedBestIsAnEvaluatedPoint` checks that the final logged parameters exactly match an evaluated vector and the returned point.

**`hippomodel_unittest_nelder_mead_dg` and `hippomodel_unittest_nelder_mead_ca`** each run the 19 tests in `NelderMeadTests.inc` against Method 2 (Best EI) in `NelderMead_BestEI.h`, built with DG and CA3 settings respectively. CA1 uses the same EI settings as CA3.

- **Bounds and objectives.** Tests cover bounded-transform round trips, feasible results, improvement over the starting simplex, convergence on a quadratic, ranking NaN losses last and re-evaluating a clipped initial vertex with a supplied loss.
- **EI starts and logging.** The `EIStartsOnlyFromTheBestVertex` test starts with label 0 as the best vertex. It checks that the first EI attempt of each iteration that runs EI matches the preceding “Current Best” parameters and objective, and that EI is skipped when the best vertex has already started EI. Other tests check the region-specific first start, one start per point, immediate restarts from accepted points when multiple attempts are enabled, and exclusion of accepted in-band points. The chained EI test also checks that the logged best parameters exactly match an evaluated vector and the returned point.
- **Duplicate vertices.** Tests cover parameter equality within tolerance, preserving the simplex when EI returns an existing vertex (including with wide bounds), and keeping a lower re-evaluation of either the current best or another vertex that becomes best.

Both NM methods run four simplex rebuild tests. They check rebuild timing and the iteration limit, the logged best point and parameter bounds, the sliding improvement window and its reset, and the effect of jitter sigma on the spread of rebuilt vertices.

**`hippomodel_unittest_dg_network`** (integration) builds the small DG in a temporary directory and calls `DGEvaluator::objective` with all weights scaled first by 1.0, then by 0.8. It checks the Poisson groups, tests matching and mismatched file headers with a mixed input configuration, and checks the sum of the three errors, finite losses and population firing rates, one training row per evaluation, weight-column order and the presence of selected metadata targets. Each evaluation simulates 25 s of settling and 10 s of recording. The two-evaluation test took about 16 s on the reference machine.

### Known optimizer limitations

All four optimizer test executables run `ConvergesToTheMinimumOfAQuadratic`. It checks that each coordinate is within 0.01 of the minimum at (1, 2). The adaptive version stalled near (1.62, 2.26) with a loss of 0.45. Fixed coefficients pass the test. All tests are enabled.

**Coefficient benchmark.** The benchmark used 20 function/dimension combinations from 2 to 67 dimensions, with the same 20 starts per combination for each variant. At 200 evaluations per dimension, fixed coefficients won 371 paired runs, the adaptive version (update tolerance 1.0) won 26, and three tied within the benchmark tolerance. Fixed coefficients reached an objective below 10⁻⁶ in 175 of 400 runs (44%). The adaptive version reached that threshold in zero runs. Its recorded best value was the same at 50 and 1,000 evaluations per dimension for every start. A reflection that beat the best vertex drove alpha down, and only contraction branches could raise it again. Expansion updates drove gamma down, and accepted contractions drove rho down. As the simplex contracted, steps could become too small to improve the objective.

**DG simulation noise.** In example-network runs of about 260 simulations, the two versions tied for seed 42. Adaptive coefficients gave lower losses by 4.3 for seed 43 and 2.2 for seed 44. Each evaluation continues from the previous network state. When the same weights were evaluated again, the absolute loss difference had a median of about 26 and a maximum of about 300. The seed differences fall within that variation. EI initialization and EI operations accounted for almost all of the loss reduction in those runs. The coefficient choice rests on the benchmark functions.

**Boxed parameters.** Both the refactored and original optimizers clamp the sine-transform coordinate at ±π/2. When all vertices cross the same limit, they map to the same bound and the parameter can stay there. Removing the clamp helped fixed coefficients on tests with interior optima but hurt Gao–Han coefficients on tests with optima at or beyond the bounds. The clamp remains in both implementations.

The integration test covers DG on the synthetic inputs. The Python SBI pipeline is outside the scope of this suite.
