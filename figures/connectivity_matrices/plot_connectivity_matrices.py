"""Plot inter- and intra-regional connectivity matrices from a divergence HDF5 file."""
from argparse import ArgumentParser
from pathlib import Path
import json
import runpy

import h5py
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

HERE = Path(__file__).resolve().parent
REGIONS = ("DG", "CA3", "CA1")


def script_for(panel, region):
    if panel == "inter":
        return HERE / "CrossRegion" / f"plot_connectivity_matrix_CrossRegion_{region}.py"
    return HERE / region / f"plot_connectivity_matrix_{region}.py"


def export_dg_panel(fig, out, label):
    """Format the nine-by-nine DG panel with the labels used in Fig. 2g."""
    names = ("GC", "MC", "AAC", "BC", "BC CCK", "HICAP", "HIPP", "MOPP", "TML")
    size = len(names) + 1  # The first row and column contain marginal distributions.
    if len(fig.axes) != size**2 + 1:
        raise ValueError("Expected a DG matrix with nine populations and one colorbar")
    fig.axes[-1].set_visible(False)
    for index, ax in enumerate(fig.axes[:size**2]):
        row, col = divmod(index, size)
        if row == 0 and col:
            ax.set_title(names[col-1], fontsize=39, rotation=90, pad=15)
        elif col == 0 and row:
            ax.set_ylabel(names[row-1], fontsize=39, rotation=0, labelpad=15,
                          ha="right", va="center")
        elif row and col:
            ax.set_title("")
    fig.subplots_adjust(wspace=0.08, hspace=0.08)
    for ext in ("svg", "png"):
        filename = out / f"Fig2g_DG_{label}.{ext}"
        fig.savefig(filename, dpi=140, bbox_inches="tight", pad_inches=0.15,
                    metadata={"Date": None} if ext == "svg" else None)
        print(f"Wrote {filename.name}", flush=True)


def render(panel, region, source, out):
    script = script_for(panel, region)
    draw = runpy.run_path(str(script))["draw_connectivity_matrix"]
    try:
        draw(region_dir=script.parent, h5_path=source)
        ids = plt.get_fignums()
        if len(ids) != 2:
            raise RuntimeError(f"{script.name} returned {len(ids)} figures, expected two")
        for label, num in zip(("counts", "density"), ids):
            name = f"{panel}_{region}_{label}.svg"
            fig = plt.figure(num)
            is_dg = panel == "intra" and region == "DG"
            fig.savefig(out / name, metadata={"Date": None},
                        bbox_inches="tight" if is_dg else None)
            if is_dg:
                export_dg_panel(fig, out, label)
            print(f"Wrote {name}", flush=True)
    finally:
        plt.close("all")


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--h5", required=True, type=Path, help="Divergence HDF5 file")
    parser.add_argument("--out", required=True, type=Path, help="New output directory")
    parser.add_argument("--panel", choices=("inter", "intra", "both"), default="both")
    parser.add_argument("--region", choices=REGIONS + ("all",), default="all")
    args = parser.parse_args()
    panels = ("inter", "intra") if args.panel == "both" else (args.panel,)
    regions = REGIONS if args.region == "all" else (args.region,)
    if not args.h5.is_file():
        parser.error(f"Missing connectivity file: {args.h5}")
    if args.out.exists():
        parser.error(f"Select a new output directory: {args.out}")
    with h5py.File(args.h5, "r") as data:
        required = ["Div", "Locs/HC", "IDranges"]
        if "inter" in panels:
            required += ["Locs/EC"]
        missing = [k for k in required if k not in data]
        if missing:
            parser.error(f"Missing HDF5 data: {missing}")
    args.out.mkdir(parents=True)
    matplotlib.rcParams["svg.hashsalt"] = "hippomodel"
    for panel in panels:
        for region in regions:
            render(panel, region, args.h5, args.out)
    record = dict(file=args.h5.name, bytes=args.h5.stat().st_size, panels=panels, regions=regions)
    (args.out / "completed.json").write_text(json.dumps(record, indent=2) + "\n")


if __name__ == "__main__":
    main()
