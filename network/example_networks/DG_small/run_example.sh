#!/usr/bin/env bash
# Usage: run_example.sh [build_dir] [--optimize]
set -euo pipefail

EXAMPLE_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(cd "${EXAMPLE_DIR}/../.." && pwd)"
BUILD_DIR="${1:-${PROJECT_DIR}/build}"
SIM_MODE="${SIM_MODE:-CPU}"
if (( $# > 2 )) || [[ -n "${2:-}" && "$2" != --optimize ]] || [[ "${1:-}" == -* ]]; then
    echo "Usage: $0 [build_dir] [--optimize]" >&2
    exit 2
fi
case "$SIM_MODE" in CPU|GPU) ;; *) echo "SIM_MODE must be CPU or GPU" >&2; exit 2 ;; esac
command -v python3 >/dev/null || { echo "Python 3 is required for the summary" >&2; exit 1; }
if [[ -n "${CARLSIM_LIB_DIR:-}" ]]; then
    export LD_LIBRARY_PATH="${CARLSIM_LIB_DIR}${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}"
fi

cmake -S "$PROJECT_DIR" -B "$BUILD_DIR" -DHIPPOMODEL_BUILD_EXAMPLES=ON
BUILD_DIR="$(cd "$BUILD_DIR" && pwd)"
cmake --build "$BUILD_DIR" --target hippomodel_optimize_DG hippomodel_run_DG hippomodel_make_example_DG_data -j 4

mkdir -p "$EXAMPLE_DIR/runs"
RUN_DIR="$(mktemp -d "$EXAMPLE_DIR/runs/$(date +%Y%m%d_%H%M%S)_XXXXXX")"
echo "Example directory: $RUN_DIR"
cd "$RUN_DIR"
cp -R "$EXAMPLE_DIR/data_static" .
"$BUILD_DIR/hippomodel_make_example_DG_data" data 42

for stage in simulate optimize run; do
    sed -e 's|@RUN_DIR@|.|g' -e "s|^mode = \"CPU\"|mode = \"$SIM_MODE\"|" \
        "$EXAMPLE_DIR/config/example_DG_$stage.toml" > "example_DG_$stage.toml"
done

evaluate_dg() {
    local stage="$1"
    echo "Running $stage ($SIM_MODE). Log: $RUN_DIR/$stage.log"
    "$BUILD_DIR/hippomodel_optimize_DG" --config "example_DG_$stage.toml" > "$stage.log"
    python3 - "$stage" <<'PY'
import csv
import sys

path = f"{sys.argv[1]}/DG_training_scale5000/evaluations.csv"
with open(path, newline="") as data:
    rows = list(csv.DictReader(data))
if not rows:
    raise SystemExit(f"No evaluation in {path}")
best = min(rows, key=lambda row: float(row["total_loss"]))
print(f"{path} (evaluations: {len(rows)}, lowest loss: {best['total_loss']})")
for group in ("DG_GC", "DG_MC", "DG_BC", "DG_AAC", "DG_BCCCK", "DG_HICAP", "DG_HIPP", "DG_MOPP", "DG_TML"):
    print(f"{group:10s} {float(best['fr_' + group]):9.2f} Hz")
PY
}

evaluate_dg simulate
if [[ "${2:-}" == --optimize ]]; then
    evaluate_dg optimize
    echo "Running with fitted factors. Log: $RUN_DIR/run.log"
    "$BUILD_DIR/hippomodel_run_DG" --config example_DG_run.toml > run.log
fi
