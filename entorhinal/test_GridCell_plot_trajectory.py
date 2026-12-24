#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Created on Sun Apr 19 2026
Modified for separate trajectory and activity display windows

@author: Chenlin Xu

Plot MEC behavior-relevant input figures using a pre-saved spike .dat file.

Figure setup:
    - Virtual rat trajectory panel: 1–1200 s
    - Firing-rate traces: 1–40 s
    - MEC population raster: 1–40 s
    - Grid-cell spatial fields: full-session spatial rate maps
"""

import os
import numpy as np
import h5py
import matplotlib.pyplot as plt
import matplotlib.gridspec as gridspec
from scipy.ndimage import gaussian_filter1d

from RatMovement import RatMovement


# ============================================================
# 0. Paths and parameters
#    These MUST match the values used when the .dat was saved
# ============================================================

dat_path = os.path.expanduser(
    "~/CARLsim/projects/largescalemodel/results/"
    "MEC_66000cells_1200.0sec(mean=2.1Hz,ymax=2.4,60x60cm,"
    "non-uniform grid field,d_10,min=0.1Hz)_SimData_MCscale5.dat"
)

fname_con = os.path.expanduser(
    "~/CARLsim/projects/largescalemodel/connectivity/"
    "CA1_ECscale2_data_divergence_scale100.h5"
)

# Rat / simulation parameters
seed = 1760
tstop = 1200000       # ms = 1200 s = 20 min
tres = 1              # ms
sres = 2.0            # cm
xlim = 60.0           # cm
ylim = 60.0           # cm
topspeed = 0.03       # cm/ms
max_interval = 500.0  # ms
N_MEC = 66000


# ============================================================
# 0b. Separate display windows
# ============================================================

# Trajectory panel only
TRAJECTORY_START_S = 1.0
TRAJECTORY_END_S = 1200.0
TRAJECTORY_WINDOW_LABEL = f"{TRAJECTORY_START_S:.0f}–{TRAJECTORY_END_S:.0f} s"

# Firing-rate traces and MEC raster
ACTIVITY_START_S = 1.0
ACTIVITY_END_S = 40.0
ACTIVITY_WINDOW_LABEL = f"{ACTIVITY_START_S:.0f}–{ACTIVITY_END_S:.0f} s"

ACTIVITY_START_MS = 1000.0 * ACTIVITY_START_S
ACTIVITY_END_MS = 1000.0 * ACTIVITY_END_S


# ============================================================
# 0c. Plotting parameters
# ============================================================

N_EXAMPLES = 6              # number of example grid cells
RASTER_CELL_STEP = 60       # every N-th cell is shown in the population raster
TRACE_BIN_MS = 100          # binning for firing-rate traces

# Trajectory panel settings
TRAJECTORY_STEP = 80
TRAJECTORY_LINE_COLOR = "0.55"   # gray
TRAJECTORY_LINE_WIDTH = 0.75
TRAJECTORY_LINE_ALPHA = 0.8

# Start/end markers
TRAJECTORY_START_COLOR = "red"
TRAJECTORY_END_COLOR = "blue"
TRAJECTORY_START_DOT_SIZE = 65
TRAJECTORY_END_DOT_SIZE = 65
TRAJECTORY_START_MARKER = "o"    # red circle
TRAJECTORY_END_MARKER = "s"      # blue square


# ============================================================
# 0d. Time-unit helper
# ============================================================

def get_rat_time_seconds(rat_obj):
    """
    Return rat trajectory time in seconds.

    RatMovement.position["time"] may be stored either in seconds or milliseconds.
    This function detects the unit and converts to seconds if needed.

    If max time is ~1200, it is already seconds.
    If max time is ~1,200,000, it is milliseconds.
    """
    t_raw = np.asarray(rat_obj.position["time"], dtype=float)

    if np.nanmax(t_raw) > 10000:
        return t_raw / 1000.0

    return t_raw


# ============================================================
# 1. Load MEC dorsal-ventral positions
# ============================================================

print("Loading MEC locations …")

with h5py.File(fname_con, "r") as dset:
    locs_HC = dset["Locs"]["EC"][:]
    IDrange_EC_MEC = dset["IDranges"]["EC"]["MEC"][:]
    mec_start = int(IDrange_EC_MEC[0])
    mec_end = int(IDrange_EC_MEC[1])
    locs_MEC = locs_HC[mec_start:mec_end + 1, :]

ys_MEC = locs_MEC[:, 1]

# Mirror original mapping: ID -> y-position along dorsal-ventral axis
EC_locs = np.linspace(ys_MEC.min(), ys_MEC.max(), N_MEC)


# ============================================================
# 2. Reproduce the rat trajectory
# ============================================================

print("Reproducing rat trajectory …")

rat = RatMovement(
    seed,
    tstop,
    tres,
    xlim,
    ylim,
    topspeed,
    max_interval
)
rat.simulate()
rat.to_dictionary()
rat.compute_total_distance()
rat.compute_position_density(sres=sres)

t_check_s = get_rat_time_seconds(rat)

print(
    f"Trajectory time range detected for plotting: "
    f"{t_check_s[0]:.3f}–{t_check_s[-1]:.3f} s"
)
print(f"Virtual trajectory display window: {TRAJECTORY_WINDOW_LABEL}")
print(f"Activity / raster display window: {ACTIVITY_WINDOW_LABEL}")


# ============================================================
# 3. Load spikes from the .dat file
#    File format:
#       20-byte header
#       then repeating (int32 time_ms, int32 neuron_id)
# ============================================================

print(f"Loading spikes from {dat_path}")

with open(dat_path, "rb") as f:
    f.seek(20)
    raw = np.fromfile(f, dtype=np.int32)

if raw.size % 2 != 0:
    raw = raw[:-1]

_data = raw.reshape(-1, 2)

all_times = _data[:, 0]       # ms
all_neuron_ids = _data[:, 1]  # 0-indexed

print(
    f"  {len(all_times):,} spikes, "
    f"{all_neuron_ids.max() + 1} cells present"
)


# ============================================================
# 4. Pick 6 cells evenly spaced along dorsal-ventral axis
# ============================================================

example_ids = np.linspace(0, N_MEC - 1, N_EXAMPLES).astype(int)

# Present dorsal-on-top -> ventral-on-bottom
example_ids = example_ids[::-1]
example_ys = EC_locs[example_ids]

print("Example cell IDs (dorsal → ventral):", example_ids)
print("Example cell  ys  (mm)            :", np.round(example_ys, 3))


# ============================================================
# 5. Build spike maps and firing-rate traces for example cells
# ============================================================

print("Building rate maps and firing-rate traces …")

nbins_x = int(xlim / sres)
nbins_y = int(ylim / sres)

time_map = rat.position_density.copy().astype(float)
time_map[time_map == 0] = 1.0

x_pos = rat.position["x"]
y_pos = rat.position["y"]

spike_maps = {}
firing_traces = {}
spike_times_per_ex = {}

n_time_bins = int(tstop / TRACE_BIN_MS)
time_axis = (np.arange(n_time_bins) + 0.5) * (TRACE_BIN_MS / 1000.0)

for cid in example_ids:
    mask = all_neuron_ids == cid
    s_times = all_times[mask]
    s_times = s_times[s_times < tstop]

    spike_times_per_ex[cid] = s_times

    # Spatial spike map, full session
    tidx = (s_times / tres).astype(int)
    tidx = tidx[tidx < len(x_pos)]

    xi = np.clip((x_pos[tidx] / sres).astype(int), 0, nbins_x - 1)
    yi = np.clip((y_pos[tidx] / sres).astype(int), 0, nbins_y - 1)

    sm = np.zeros((nbins_y, nbins_x))
    np.add.at(sm, (yi, xi), 1)

    spike_maps[cid] = sm

    # Firing-rate trace, full session; plotting window is selected later
    hist, _ = np.histogram(
        s_times,
        bins=n_time_bins,
        range=(0, tstop)
    )

    rate = hist / (TRACE_BIN_MS / 1000.0)
    firing_traces[cid] = gaussian_filter1d(rate, sigma=5)


# ============================================================
# 6. Helper plotting functions
# ============================================================

def plot_virtual_rat_trajectory(
    ax,
    rat_obj,
    start_s=TRAJECTORY_START_S,
    end_s=TRAJECTORY_END_S,
    step=TRAJECTORY_STEP,
):
    """
    Plot virtual rat trajectory from start_s to end_s.

    Uses:
        gray line
        red circle = start point
        blue square = end point
    """
    t_s = get_rat_time_seconds(rat_obj)

    x_all = np.asarray(rat_obj.position["x"], dtype=float)
    y_all = np.asarray(rat_obj.position["y"], dtype=float)

    start_s = float(start_s)
    end_s = float(end_s)

    start_s = max(start_s, float(t_s[0]))
    end_s = min(end_s, float(t_s[-1]))

    if end_s <= start_s:
        raise ValueError(
            f"Invalid trajectory window: start_s={start_s}, end_s={end_s}."
        )

    # Exact start/end positions
    x_start = np.interp(start_s, t_s, x_all)
    y_start = np.interp(start_s, t_s, y_all)

    x_end = np.interp(end_s, t_s, x_all)
    y_end = np.interp(end_s, t_s, y_all)

    keep = (t_s >= start_s) & (t_s <= end_s)

    x_window = x_all[keep]
    y_window = y_all[keep]
    t_window = t_s[keep]

    if len(x_window) < 2:
        raise ValueError(
            f"Trajectory window is too short or empty: "
            f"start_s={start_s}, end_s={end_s}, step={step}."
        )

    # Downsample for clean display
    x_plot = x_window[::step]
    y_plot = y_window[::step]
    t_plot = t_window[::step]

    # Force exact start point
    if t_plot[0] > start_s:
        x_plot = np.insert(x_plot, 0, x_start)
        y_plot = np.insert(y_plot, 0, y_start)
    else:
        x_plot[0] = x_start
        y_plot[0] = y_start

    # Force exact end point
    if t_plot[-1] < end_s:
        x_plot = np.append(x_plot, x_end)
        y_plot = np.append(y_plot, y_end)
    else:
        x_plot[-1] = x_end
        y_plot[-1] = y_end

    ax.plot(
        x_plot,
        y_plot,
        color=TRAJECTORY_LINE_COLOR,
        lw=TRAJECTORY_LINE_WIDTH,
        alpha=TRAJECTORY_LINE_ALPHA,
        zorder=2,
    )
    
    # --------------------------------------------------------
    # Start marker: red circle
    # --------------------------------------------------------
    ax.scatter(
        x_start,
        y_start,
        s=TRAJECTORY_START_DOT_SIZE,
        marker=TRAJECTORY_START_MARKER,
        color=TRAJECTORY_START_COLOR,
        edgecolor="black",
        linewidth=0.6,
        zorder=5,
    )

    ax.text(
        x_start,
        y_start - 3.0,
        "Start",
        color=TRAJECTORY_START_COLOR,
        fontsize=14,
        fontweight="bold",
        ha="center",
        va="top",
        zorder=6,
    )

    # --------------------------------------------------------
    # End marker: blue square
    # --------------------------------------------------------
    ax.scatter(
        x_end,
        y_end,
        s=TRAJECTORY_END_DOT_SIZE,
        marker=TRAJECTORY_END_MARKER,
        color=TRAJECTORY_END_COLOR,
        edgecolor="black",
        linewidth=0.6,
        zorder=5,
    )

    ax.text(
        x_end,
        y_end - 3.0,
        "End",
        color=TRAJECTORY_END_COLOR,
        fontsize=14,
        fontweight="bold",
        ha="center",
        va="top",
        zorder=6,
    )

    ax.set_xlim(0, rat_obj.xlim)
    ax.set_ylim(0, rat_obj.ylim)
    ax.set_aspect("equal")

    return ax


def plot_rate_map(
    ax,
    rate_map,
    xlim_cm,
    ylim_cm,
    cmap="inferno",
    vmax_frac=0.25,
):
    """Rate-map panel in pcolormesh style."""
    x_edges = np.linspace(0, xlim_cm, rate_map.shape[1] + 1)
    y_edges = np.linspace(0, ylim_cm, rate_map.shape[0] + 1)

    vmax = vmax_frac * rate_map.max() if rate_map.max() > 0 else 1

    pc = ax.pcolormesh(
        x_edges,
        y_edges,
        rate_map,
        vmax=vmax,
        cmap=cmap,
        shading="flat",
    )

    ax.set_aspect("equal")
    ax.set_xticks([])
    ax.set_yticks([])

    return pc


def draw_firing_rate_panel(
    ax,
    start_s=ACTIVITY_START_S,
    end_s=ACTIVITY_END_S,
):
    """
    Stacked firing-rate traces + spike tick raster overlay.

    This uses the activity display window, not the trajectory window.
    """
    win_mask = (time_axis >= start_s) & (time_axis <= end_s)

    if not np.any(win_mask):
        raise ValueError(
            f"Empty firing-rate window: start_s={start_s}, end_s={end_s}."
        )

    max_rate = max(
        firing_traces[cid][win_mask].max()
        for cid in example_ids
    )

    if max_rate <= 0:
        max_rate = 1.0

    spacing = max_rate * 1.25

    colors = plt.cm.inferno(np.linspace(0.15, 0.8, len(example_ids)))

    for i, cid in enumerate(example_ids):
        offset = (len(example_ids) - 1 - i) * spacing

        ax.plot(
            time_axis[win_mask],
            firing_traces[cid][win_mask] + offset,
            color=colors[i],
            lw=0.9,
        )

        # Spike ticks above the trace
        st = spike_times_per_ex[cid] / 1000.0
        st = st[(st >= start_s) & (st <= end_s)]

        if len(st) > 1500:
            st = st[::max(1, len(st) // 1500)]

        ax.scatter(
            st,
            np.full_like(st, offset + max_rate * 1.10),
            s=3,
            c=[colors[i]],
            marker="|",
            linewidths=0.8,
        )

    ax.set_xlim(start_s, end_s)
    ax.set_xlabel("Time (s)")
    ax.set_ylabel("Firing rate (Hz), stacked")
    ax.set_yticks([])

    return colors


def place_column_title(fig, gs_slot, text, dy=0.01):
    """Center a title above a GridSpec slot."""
    pos = gs_slot.get_position(fig)

    fig.text(
        0.5 * (pos.x0 + pos.x1),
        pos.y1 + dy,
        text,
        ha="center",
        va="bottom",
        fontsize=12,
    )


def plot_mec_population_raster(
    ax,
    start_s=ACTIVITY_START_S,
    end_s=ACTIVITY_END_S,
):
    """
    Full-width dorsal-ventral population raster.

    This uses the activity display window, not the trajectory window.
    """
    start_ms = 1000.0 * start_s
    end_ms = 1000.0 * end_s

    raster_cell_ids = np.arange(0, N_MEC, RASTER_CELL_STEP)

    sel = (
        np.isin(all_neuron_ids, raster_cell_ids)
        & (all_times >= start_ms)
        & (all_times <= end_ms)
    )

    raster_t = all_times[sel] / 1000.0
    raster_y = EC_locs[all_neuron_ids[sel]]

    ax.scatter(
        raster_t,
        raster_y,
        s=0.08,
        c="k",
        alpha=0.5,
        rasterized=True,
    )

    ax.set_xlim(start_s, end_s)
    ax.set_ylim(ys_MEC.min(), ys_MEC.max())
    ax.invert_yaxis()

    ax.set_xlabel("Time (s)")
    ax.set_ylabel("Dorsal-ventral y (mm)")

    ax.set_title(
        f"MEC population raster ({ACTIVITY_WINDOW_LABEL}; "
        f"every {RASTER_CELL_STEP}ᵗʰ cell; "
        f"{len(raster_cell_ids)} cells shown)"
    )

    return ax


# ============================================================
# 7. OPTION A — 3-panel row
# ============================================================

print("Building Option A figure …")

fig_A = plt.figure(figsize=(14, 4.2))

gsA = gridspec.GridSpec(
    1,
    3,
    width_ratios=[1, 1, 1.6],
    wspace=0.28,
    left=0.05,
    right=0.985,
    top=0.88,
    bottom=0.14,
)

# A1 — trajectory, 1–1200 s
axA1 = fig_A.add_subplot(gsA[0, 0])

plot_virtual_rat_trajectory(
    axA1,
    rat,
    start_s=TRAJECTORY_START_S,
    end_s=TRAJECTORY_END_S,
)

axA1.set_xlabel("x (cm)")
axA1.set_ylabel("y (cm)")
axA1.set_title("Virtual Rat Trajectory")


# A2 — 2 x 3 grid-cell spatial fields
gsA_inner = gridspec.GridSpecFromSubplotSpec(
    2,
    3,
    subplot_spec=gsA[0, 1],
    hspace=0.12,
    wspace=0.12,
)

for i, cid in enumerate(example_ids):
    r, c = i // 3, i % 3
    ax = fig_A.add_subplot(gsA_inner[r, c])
    plot_rate_map(ax, spike_maps[cid] / time_map, xlim, ylim)

place_column_title(
    fig_A,
    gsA[0, 1],
    "Representative Grid-Cell Spatial Fields",
)


# A3 — firing-rate traces, 1–40 s
axA3 = fig_A.add_subplot(gsA[0, 2])

draw_firing_rate_panel(
    axA3,
    start_s=ACTIVITY_START_S,
    end_s=ACTIVITY_END_S,
)

axA3.set_title(f"Behavior-Modulated MEC Activity ({ACTIVITY_WINDOW_LABEL})")


# ============================================================
# 8. OPTION C — 3-panel row + full-width D-V spike raster
# ============================================================

print("Building Option C figure …")

fig_C = plt.figure(figsize=(14, 7.2))

gsC = gridspec.GridSpec(
    2,
    3,
    width_ratios=[1, 1, 1.6],
    height_ratios=[1.0, 0.85],
    wspace=0.28,
    hspace=0.42,
    left=0.06,
    right=0.985,
    top=0.93,
    bottom=0.08,
)

# C1 — trajectory, 1–1200 s
axC1 = fig_C.add_subplot(gsC[0, 0])

plot_virtual_rat_trajectory(
    axC1,
    rat,
    start_s=TRAJECTORY_START_S,
    end_s=TRAJECTORY_END_S,
)

axC1.set_xlabel("x (cm)")
axC1.set_ylabel("y (cm)")
axC1.set_title("Virtual Rat Trajectory")


# C2 — 2 x 3 grid-cell spatial fields
gsC_inner = gridspec.GridSpecFromSubplotSpec(
    2,
    3,
    subplot_spec=gsC[0, 1],
    hspace=0.12,
    wspace=0.12,
)

for i, cid in enumerate(example_ids):
    r, c = i // 3, i % 3
    ax = fig_C.add_subplot(gsC_inner[r, c])
    plot_rate_map(ax, spike_maps[cid] / time_map, xlim, ylim)

place_column_title(
    fig_C,
    gsC[0, 1],
    "Representative Grid-Cell Spatial Fields",
)


# C3 — firing-rate traces, 1–40 s
axC3 = fig_C.add_subplot(gsC[0, 2])

draw_firing_rate_panel(
    axC3,
    start_s=ACTIVITY_START_S,
    end_s=ACTIVITY_END_S,
)

axC3.set_title(f"Behavior-Modulated MEC Activity ({ACTIVITY_WINDOW_LABEL})")


# C4 — full-width dorsal-ventral population raster, 1–40 s
axC4 = fig_C.add_subplot(gsC[1, :])

plot_mec_population_raster(
    axC4,
    start_s=ACTIVITY_START_S,
    end_s=ACTIVITY_END_S,
)


# ============================================================
# 9. Show figures
# ============================================================

plt.show()