#!/usr/bin/env bash
# Small DG example network: build, generate the example data, simulate once, then run a short
# Nelder-Mead optimization -- all with the same optimizer executable as the full model.
#
#   ./run_example.sh [build_dir]        (default build_dir: <project root>/build_examples)
#
# Environment variables:
#   CARLSIM_LIB_DIR   CARLsim (userconn) library folder (default: /home/song/CARLsim/userconn/carlsim/lib)
#   SIM_MODE          CPU (default) or GPU
set -euo pipefail

EXAMPLE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "${EXAMPLE_DIR}/../.." && pwd)"
BUILD_DIR="${1:-${PROJECT_DIR}/build_examples}"
mkdir -p "${BUILD_DIR}"
BUILD_DIR="$(cd "${BUILD_DIR}" && pwd)"   # absolute, because the script changes directory below
CARLSIM_LIB_DIR="${CARLSIM_LIB_DIR:-/home/song/CARLsim/userconn/carlsim/lib}"
SIM_MODE="${SIM_MODE:-CPU}"

command -v python3 > /dev/null || { echo "python3 is required for the summary at the end" >&2; exit 1; }

# Use the CARLsim build the project is linked against, even if LD_LIBRARY_PATH lists another one.
export LD_LIBRARY_PATH="${CARLSIM_LIB_DIR}${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}"

echo "== 1/4 Build (${BUILD_DIR})"
cmake -S "${PROJECT_DIR}" -B "${BUILD_DIR}" -DHIPPOMODEL_BUILD_EXAMPLES=ON > /dev/null
cmake --build "${BUILD_DIR}" --target hippomodel_optimize_DG hippomodel_make_example_DG_data -j 4

cd "${EXAMPLE_DIR}"
# A new folder per run; it keeps the generated inputs together with the results.
mkdir -p runs
RUN_DIR="$(mktemp -d "runs/$(date +%Y%m%d_%H%M%S)_XXXX")"

echo "== 2/4 Generate example data (${RUN_DIR}/data/)"
"${BUILD_DIR}/hippomodel_make_example_DG_data" "${RUN_DIR}/data" 42

make_config() {  # make_config <simulate|optimize>
    sed -e "s|@RUN_DIR@|${RUN_DIR}|g" -e "s|\"data/|\"${RUN_DIR}/data/|g" \
        -e "s|^mode = \"CPU\"|mode = \"${SIM_MODE}\"|" \
        "config/example_DG_$1.toml" > "${RUN_DIR}/example_DG_$1.toml"
}

echo "== 3/4 Simulate once with every pathway scaling factor = 1.0 (${SIM_MODE})"
make_config simulate
"${BUILD_DIR}/hippomodel_optimize_DG" --config "${RUN_DIR}/example_DG_simulate.toml" > "${RUN_DIR}/simulate.log"
echo "   firing rates, correlation and oscillation ratios: ${RUN_DIR}/simulate/DG_training_scale5000/evaluations.csv"

echo "== 4/4 Short Nelder-Mead optimization (3 iterations, ${SIM_MODE}; a few minutes on a CPU)"
make_config optimize
"${BUILD_DIR}/hippomodel_optimize_DG" --config "${RUN_DIR}/example_DG_optimize.toml" > "${RUN_DIR}/optimize.log"
echo "   every evaluation (weights + features): ${RUN_DIR}/optimize/DG_training_scale5000/evaluations.csv"
echo "   optimizer logs:                         ${RUN_DIR}/optimize/"

python3 - "${RUN_DIR}" <<'EOF'
import csv, sys
run = sys.argv[1]
def rows(kind):
    with open(f"{run}/{kind}/DG_training_scale5000/evaluations.csv") as f:
        return list(csv.DictReader(f))
sim = rows("simulate")[0]
opt = rows("optimize")
best = min(opt, key=lambda r: float(r["total_loss"]))
groups = ["DG_GC", "DG_MC", "DG_BC", "DG_AAC", "DG_BCCCK", "DG_HICAP", "DG_HIPP", "DG_MOPP", "DG_TML"]
print(f"\n{'population':10s} {'x0 (Hz)':>9s} {'best (Hz)':>10s}")
for g in groups:
    print(f"{g:10s} {float(sim['fr_' + g]):9.2f} {float(best['fr_' + g]):10.2f}")
print(f"{'total_loss':10s} {float(sim['total_loss']):9.1f} {float(best['total_loss']):10.1f}"
      f"   ({len(opt)} evaluations)")
EOF
