#!/usr/bin/env python3
"""
draw_cross_connectivity_matrix.py
---------------------------------
Cross-region connectivity matrix.

  • first column : DV distribution of INPUT cells (line plot, rotated)
  • first row    : DV distribution of LOCAL cells (line plot)
  • inner cells  : DV→DV connectivity (raw counts + density)
                   └─ skipped if Wt == 0
"""

from __future__ import annotations
from pathlib import Path
import numpy as np
import pandas as pd
import h5py
import matplotlib.pyplot as plt
from matplotlib.colors import LogNorm

from scipy.interpolate import PchipInterpolator
import matplotlib.gridspec as gridspec

## Shared color bar
from matplotlib.cm import ScalarMappable
from matplotlib.colors import Normalize


# ─── user settings ──────────────────────────────────────────────
numBins     = 50 # number of bins for DV-DV connectivity, 40 bins
numPoints_Position = 50 # number of bins for location, 40 bins, same as connectivity
region_name = "DG"          # DG, CA3, …
text_size   = 32
# ────────────────────────────────────────────────────────────────


# ════════════════════════════════════════════════════════════════
#  alias map (CSV ↔︎ H5)
# ════════════════════════════════════════════════════════════════
ALIAS = {
    "MEC-II":       "MEC",
    "LEC-II":       "LEC",
    "DG-GC":        "GC",
    "Mossy":        "MC",
    "CA3-PC":       "PC",
    "BisC":         "Bistratified",
    "TL":           "Trilaminar",
    "NG":           "Neurogliaform",

    "MEC-III":      "MEC3",
    "LEC-III":      "LEC3",
    "CA1-PC":       "PC",
}
def aliased(name: str) -> str:
    return ALIAS.get(name, name)


# ════════════════════════════════════════════════════════════════
#  helper functions
# ════════════════════════════════════════════════════════════════
## DV-DV connection density
def normalize_hist2d(raw, xedges, yedges, post_pos, pre_pos):
    post_counts, _ = np.histogram(post_pos, bins=xedges)
    pre_counts,  _ = np.histogram(pre_pos,  bins=yedges)
    denom = np.outer(pre_counts, post_counts)
    with np.errstate(divide='ignore', invalid='ignore'):
        normed = raw.astype(float) / denom
    normed[np.isnan(normed)] = 0
    normed[np.isinf(normed)] = 0
    return normed


# dv_connectivity: cross-region DV connectivity (raw counts + density)
def dv_connectivity(pre_cell: str, pre_region: str,
                    post_cell: str, post_region: str,
                    dset, locs_tbl: dict[str, np.ndarray], id_ranges):

    pre_key  = f"{pre_region}-{aliased(pre_cell)}"
    post_key = f"{post_region}-{aliased(post_cell)}"

    locs_pre  = locs_tbl["EC"] if pre_region == "EC" else locs_tbl["HC"]
    # locs_pre  = locs_tbl["HC"] 
    locs_post = locs_tbl["HC"]   # CA1 is in HC

    ########################################################
    ## Divergence
    ########################################################
    pre_start, pre_end   = id_ranges[pre_key]
    post_start, post_end = id_ranges[post_key]

    pre_dv_list, post_dv_list = [], []

    for pid in range(pre_start, pre_end + 1):
        # pre_dv = locs_pre[pid, 1]  # presyn DV (y-axis)
        pre_dv = locs_pre[pid, 0] if pre_cell == "LEC-II" else locs_pre[pid, 1] # presyn DV (y-axis) and only LEC3 is transversal
        try:
            post_ids = dset["Div"][pre_key][post_key][str(pid)][:]
        except KeyError:
            post_ids = np.empty(0, dtype=int)

        if post_ids.size == 0:
            continue

        post_dv = locs_post[post_ids, 1]  # postsyn DVs (x-axis)
        post_dv_list.append(post_dv)
        pre_dv_list.append(np.full_like(post_dv, pre_dv))

    if not pre_dv_list:
        dummy = np.linspace(0, 1, numBins + 1)
        z = np.zeros((numBins, numBins))
        return z, z, dummy, dummy

    pre_dv_all  = np.concatenate(pre_dv_list)
    post_dv_all = np.concatenate(post_dv_list)

    # pre_positions_dv  = locs_pre[pre_start:pre_end + 1, 1]  # presyn DV (y-axis)
    pre_positions_dv  = locs_pre[pre_start:pre_end + 1, 0] if pre_cell == "LEC-II" else locs_pre[pre_start:pre_end + 1, 1]   # presyn DV (y-axis) and only LEC3 is transversal
    
    post_positions_dv = locs_post[post_start:post_end + 1, 1]

    xedges = np.linspace(post_dv_all.min(), post_dv_all.max(), numBins + 1)
    yedges = np.linspace(pre_dv_all .min(), pre_dv_all .max(), numBins + 1)

    raw, _, _ = np.histogram2d(post_dv_all, pre_dv_all, bins=[xedges, yedges])  # raw counts
    hist_norm = normalize_hist2d(raw, xedges, yedges, post_positions_dv, pre_positions_dv)  # density

    return raw.T, hist_norm.T, xedges, yedges


# ════════════════════════════════════════════════════════════════
#  main
# ════════════════════════════════════════════════════════════════
def draw_connectivity_matrix(region_dir: Path, h5_path: Path, region: str = region_name):

    # 1) CSV cell-type lists
    inputs = pd.read_csv(region_dir / f"{region}_cross_input_names.csv",
                         header=None).iloc[0].dropna().tolist()
    locals_ = pd.read_csv(region_dir / f"{region}_cross_localneuron_names.csv",
                          header=None).iloc[0].dropna().tolist()
    n_in, n_lo = len(inputs), len(locals_)

    conn_tbl = pd.read_csv(region_dir / f"{region}_cross_conn.csv")
    wt = conn_tbl.iloc[:, 10]   # only detect column 11 on the csv, and see if it's 0 then hide panel


    # 2) open HDF5
    with h5py.File(h5_path, "r") as dset:
        locs_tbl = {
            "EC": dset["Locs"]["EC"][:],
            # "EC": dset["Locs"]["HC"][:],
            "HC": dset["Locs"]["HC"][:],
        }

        # ---- ID-ranges
        id_ranges = {}

        # inputs can have explicit region prefix like "CA3-PC" or "EC-MEC3"
        for c in inputs:
            if '-' in c and c.split('-', 1)[0] in ("EC", "DG", "CA1", "CA3"):
                pre_reg, raw_cell = c.split('-', 1)
            else:
                pre_reg, raw_cell = "EC", c
            key = aliased(raw_cell)
            p = dset["IDranges"][pre_reg][key][()]
            id_ranges[c] = p
            id_ranges[f"{pre_reg}-{key}"] = p

        for c in locals_:
            key = aliased(c)
            p = dset["IDranges"][region][key][()]
            id_ranges[f"{region}-{c}"] = p
            id_ranges[f"{region}-{key}"] = p

        ####################################################################
        ## Plot neuron distribution (inputs + locals)
        ####################################################################
        distr_in, distr_lo = {}, {}

        ## INPUT
        for c in inputs:
            if '-' in c and c.split('-', 1)[0] in ("EC", "DG", "CA1", "CA3"):
                pre_reg, _ = c.split('-', 1)
            else:
                pre_reg = "EC"

            start, end = id_ranges[c]
            ysrc = "EC" if pre_reg == "EC" else "HC"
            
            # y_all = locs_tbl[ysrc][start:end + 1, 1] ## dorsal ventral
            
            ## LEC transversal
            raw_cell_old = c
            axis_idx = 0 if raw_cell_old == "LEC-II" else 1
            y_all = locs_tbl[ysrc][start:end + 1, axis_idx]

            y_edges = np.linspace(y_all.min(), y_all.max(), numPoints_Position)  
            counts, _ = np.histogram(y_all, bins=y_edges)
            centres = 0.5 * (y_edges[1:] + y_edges[:-1])
            distr_in[c] = (centres, counts, y_edges)

        ## OUTPUT
        for c in locals_:
            start, end = id_ranges[f"{region}-{c}"]
            y_all = locs_tbl["HC"][start:end + 1, 1] ## dorsal ventral, not need to change

            y_edges = np.linspace(y_all.min(), y_all.max(), numPoints_Position)  
            counts, _ = np.histogram(y_all, bins=y_edges)
            centres = 0.5 * (y_edges[1:] + y_edges[:-1])
            distr_lo[c] = (centres, counts, y_edges)

        #  Shared scaling within each group 
        PROB_MAX_IN = max(cnt.max() for (_, cnt, _) in distr_in.values()) if distr_in else 1.0 # input
        # PROB_MAX_LO = max(cnt.max() for (_, cnt, _) in distr_lo.values()) if distr_lo else 1.0 # output
        
        ####################################################################################
        ## Use different range for distribution. Only interneurons share the same range
        ####################################################################################
        PRINCIPAL_KEYS = ("PC", "GC", "MC", "Mossy", "MEC", "LEC")

        # Collect ALL principal-like locals (not just the first one)
        principal_locals = {c for c in locals_ if any(k in c for k in PRINCIPAL_KEYS)}
        if not principal_locals and locals_:
            principal_locals = {locals_[0]}

        if distr_lo:
            # Principal group scale (GC/MC/MEC/LEC/PC...)
            # PROB_MAX_PC_LO = max(
            #     p.max() for name, (_, p, _) in distr_lo.items()
            #     if name in principal_locals
            # )

            # Interneuron group scale (everything else)
            inh_vals = [
                p.max() for name, (_, p, _) in distr_lo.items()
                if name not in principal_locals
            ]
            PROB_MAX_INH_LO = max(inh_vals) if inh_vals else PROB_MAX_PC_LO
        else:
            # PROB_MAX_PC_LO = 1.0
            PROB_MAX_INH_LO = 1.0
        

        ####################################################################
        ## Build cache for DV-DV connectivity maps (raw + density)
        ####################################################################
        dv_cache = {}
        all_pos_raw  = []
        all_pos_dens = []

        GLOBAL_MAX_RAW  = 0.0
        GLOBAL_MAX_DENS = 0.0

        for pre in inputs:
            if '-' in pre and pre.split('-', 1)[0] in ("EC", "DG", "CA1", "CA3"):
                pre_reg, pre_cell_raw = pre.split('-', 1)
            else:
                pre_reg, pre_cell_raw = "EC", pre

            for post in locals_:
                raw_map, dens_map, xedges, yedges = dv_connectivity(
                    pre_cell_raw, pre_reg,
                    post, region,
                    dset, locs_tbl, id_ranges
                )
                dv_cache[(pre, post)] = (raw_map, dens_map, xedges, yedges)

                pos = raw_map[raw_map > 0]
                if pos.size:
                    all_pos_raw.append(pos)

                pos = dens_map[dens_map > 0]
                if pos.size:
                    all_pos_dens.append(pos)

                GLOBAL_MAX_RAW  = max(GLOBAL_MAX_RAW,  float(raw_map.max()))
                GLOBAL_MAX_DENS = max(GLOBAL_MAX_DENS, float(dens_map.max()))

        ## global log range (raw count)
        if all_pos_raw:
            POS_ALL = np.concatenate(all_pos_raw)
            LOG_MIN_RAW = 1.0
            LOG_MAX_RAW = float(POS_ALL.max())
        else:
            LOG_MIN_RAW, LOG_MAX_RAW = 1.0, 1.0

        ## global log range (density)
        if all_pos_dens:
            POS_ALL = np.concatenate(all_pos_dens)
            LOG_MIN_DENS = 1e-5
            LOG_MAX_DENS = float(POS_ALL.max())
        else:
            LOG_MIN_DENS, LOG_MAX_DENS = 1e-5, 1.0

    ############################################################################
    ## Plot connectivity matrix 
    ############################################################################
    nrows = n_in+1
    ncols = n_lo+2  # last column is for the shared colorbar

    fig_raw = plt.figure(figsize=(3 * (n_lo + 1) + 1.2, 3 * (n_in + 1)))
    gs_raw = gridspec.GridSpec( nrows, ncols, figure=fig_raw,
        width_ratios=[1] * (n_lo + 1) + [0.08],   # thin last column
        wspace=0.15, hspace=0.15
    )

    fig_dens = plt.figure(figsize=(3 * (n_lo + 1) + 1.2, 3 * (n_in + 1)))
    gs_dens = gridspec.GridSpec( nrows, ncols, figure=fig_dens,
        width_ratios=[1] * (n_lo + 1) + [0.08],
        wspace=0.15, hspace=0.15
    )

    # Create the axes grids (same shape as before: [nrows x (n_lo+1)])
    axes_raw  = np.empty((nrows, n_lo + 1), dtype=object)
    axes_dens = np.empty((nrows, n_lo + 1), dtype=object)

    for i in range(nrows):
        for j in range(n_lo + 1):
            axes_raw[i, j]  = fig_raw.add_subplot(gs_raw[i, j])
            axes_dens[i, j] = fig_dens.add_subplot(gs_dens[i, j])

    ## one shared colorbar axis on the far right
    # cax_raw = fig_raw.add_subplot(gs_raw[1:, -1]) ## occupy the last column
    # cax_dens = fig_dens.add_subplot(gs_dens[1:, -1]) ## occupy the last column
    
    cax_raw = fig_raw.add_subplot(gs_raw[2, -1]) ## occupy row 2 (1-based index)
    cax_dens = fig_dens.add_subplot(gs_dens[2, -1]) ## occupy 2 (1-based index)

    # ---- plotting loop (your original logic, but now axr/axd are defined correctly) ----
    for i in range(n_in + 1):
        for j in range(n_lo + 1):

            axr = axes_raw[i, j]
            axd = axes_dens[i, j]
            axr.set_xticks([]); axr.set_yticks([])
            axd.set_xticks([]); axd.set_yticks([])

            # Remove border
            for ax in (axr, axd):
                for s in ax.spines.values():
                    s.set_visible(False)

            # empty corner
            if i == 0 and j == 0:
                axr.axis("off")
                axd.axis("off")
                continue

            # first column : inputs (rotated line plot, not shape-based histogram1)
            if j == 0 and i > 0:
                cell = inputs[i - 1]
                centres, counts, y_edges = distr_in[cell]

                if counts.size >= 2:
                    f = PchipInterpolator(centres, counts.astype(float))
                    y_fine = np.linspace(centres[0], centres[-1], 400) # 400
                    counts_fine = np.clip(f(y_fine), 0, None)
                    
                    # fill grey (closed to baseline x=0)
                    axr.fill_betweenx(y_fine, 0, counts_fine, color='0.7', linewidth=0)
                    axd.fill_betweenx(y_fine, 0, counts_fine, color='0.7', linewidth=0)

                    # outline (optional but usually nice)
                    axr.plot(counts_fine, y_fine, color='k', linewidth=1)
                    axd.plot(counts_fine, y_fine, color='k', linewidth=1)

                    
                    # axr.plot(counts_fine, y_fine, color='k') 
                    # axd.plot(counts_fine, y_fine, color='k')
                    
                else:
                    
                    axr.fill_betweenx(centres, 0, counts, color='0.7', linewidth=0)
                    axd.fill_betweenx(centres, 0, counts, color='0.7', linewidth=0)
                    axr.plot(counts, centres, color='k', linewidth=1)
                    axd.plot(counts, centres, color='k', linewidth=1) 

                    # axr.plot(counts, centres, color='k')
                    # axd.plot(counts, centres, color='k')

                axr.invert_xaxis()
                axd.invert_xaxis()

                axr.set_ylim(y_edges[0], y_edges[-1]); axr.set_yticks([])
                axd.set_ylim(y_edges[0], y_edges[-1]); axd.set_yticks([])

                axr.set_ylabel(cell, rotation='vertical', fontsize=text_size)
                axd.set_ylabel(cell, rotation='vertical', fontsize=text_size)
                continue

            # first row 
            if i == 0 and j > 0:
                cell = locals_[j - 1]
                centres, counts, y_edges = distr_lo[cell]

                if counts.size >= 2:
                    f = PchipInterpolator(centres, counts.astype(float))
                    y_fine = np.linspace(centres[0], centres[-1], 400) # 400
                    counts_fine = np.clip(f(y_fine), 0, None)
                    
                    # fill grey (closed to baseline y=0)
                    axr.fill_between(y_fine, 0, counts_fine, color='0.7', linewidth=0)
                    axd.fill_between(y_fine, 0, counts_fine, color='0.7', linewidth=0)

                    # outline (optional)
                    axr.plot(y_fine, counts_fine, color='k', linewidth=1)
                    axd.plot(y_fine, counts_fine, color='k', linewidth=1)

                    # axr.plot(y_fine, counts_fine, color='k')
                    # axd.plot(y_fine, counts_fine, color='k')
                else:
                    
                    axr.fill_between(centres, 0, counts, color='0.7', linewidth=0)
                    axd.fill_between(centres, 0, counts, color='0.7', linewidth=0)
                    axr.plot(centres, counts, color='k', linewidth=1)
                    axd.plot(centres, counts, color='k', linewidth=1)
                    
                    # axr.plot(centres, counts, color='k')
                    # axd.plot(centres, counts, color='k')

                # if cell == principal_local:
                if cell in principal_locals:
                    # ymax = PROB_MAX_PC_LO
                    ymax = counts.max() if counts.size else 1.0
                else:
                    ymax = PROB_MAX_INH_LO

                axr.set_ylim(0, ymax)
                axd.set_ylim(0, ymax)

                axr.set_xlim(y_edges[0], y_edges[-1]); axr.set_xticks([])
                axd.set_xlim(y_edges[0], y_edges[-1]); axd.set_xticks([])

                axr.set_title(cell, fontsize=text_size)
                axd.set_title(cell, fontsize=text_size)
                continue

            ########################################################
            ## Inner DV-DV panels
            ########################################################
            pre  = inputs[i - 1]
            post = locals_[j - 1]
            w_idx = (i-1)*n_lo + (j-1)
        
            if w_idx >= len(wt) or wt.iloc[w_idx] == 0:
                axr.axis("off")
                axd.axis("off")
                continue

            raw_map, dens_map, xedges, yedges = dv_cache[(pre, post)]
            extent = [xedges[0], xedges[-1], yedges[0], yedges[-1]]

            ## Connection Plot
            masked_raw = np.ma.masked_where(raw_map <= 0, raw_map)
            cmap_raw = plt.cm.binary.copy()
            cmap_raw.set_bad(color='white')

            imr = axr.imshow(masked_raw, origin='lower', cmap=cmap_raw,
                         vmin=0, vmax=raw_map.max(),   # linear scale per subplot
                         extent=extent, aspect='auto')

            # Cmax label
            cmax_raw = int(raw_map.max())
            # axr.text(0.02, 0.99, f"{cmax_raw}", transform=axr.transAxes, ha="left", va="top",
            #      fontsize=20, bbox=dict(facecolor="white", edgecolor="none", alpha=0.7))# fontsize=15
            
            axr.set_title(f"{cmax_raw}", fontsize=28, pad=2)

            ## Connection Density Plot 
            masked_dens = np.ma.masked_where(dens_map <= 0, dens_map)
            cmap_dens = plt.cm.binary.copy()
            cmap_dens.set_bad(color='white')

            imd = axd.imshow(masked_dens, origin='lower', cmap=cmap_dens,
                         vmin=0, vmax=dens_map.max(),  # linear scale per subplot
                         extent=extent, aspect='auto')

    ## Shared colorbar in the last column (connection plot)
    sm = ScalarMappable(norm=Normalize(0, 1), cmap=plt.cm.binary)
    sm.set_array([])
    cbar = fig_raw.colorbar(sm, cax=cax_raw)
    cbar.set_ticks([0, 1]) 
    cbar.set_ticklabels(["0", "Cmax"])
    cbar.ax.tick_params(labelsize=28)

    ## Shared colorbar in the last column (connection density plot)
    sm2 = ScalarMappable(norm=Normalize(0, 1), cmap=plt.cm.binary)
    sm2.set_array([])
    cbar2 = fig_dens.colorbar(sm2, cax=cax_dens)
    cbar2.set_ticks([0, 1])
    cbar2.set_ticklabels(["0", "Cmax"])
    cbar2.ax.tick_params(labelsize=28)

    ## !! Remove tight_layout (it can mess with the dedicated cbar column)
    # fig_raw.tight_layout()
    # fig_dens.tight_layout()
    fig_raw.subplots_adjust(left=0.05, right=0.98, top=0.98, bottom=0.05)
    fig_dens.subplots_adjust(left=0.05, right=0.98, top=0.98, bottom=0.05)

    plt.show()

# ═══════════════════════════════════════════════════════════════
#  run
# ═══════════════════════════════════════════════════════════════
if __name__ == "__main__":
    here = Path(__file__).resolve().parent
    draw_connectivity_matrix(
        region_dir=here,
        h5_path=here.parent.parent / "connectivity" / "CA1EC_scale2_DGMC_scale5_data_divergence_scale10.h5"
    )
