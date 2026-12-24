#!/usr/bin/env python3
"""
draw_dg_connectivity_matrix.py
-----------------------------------
Build an (n+1)×(n+1) neuron-type connectivity matrix for DG.

  • first column : DV distribution (line plot, rotated)
  • first row    : DV distribution (line plot)
  • inner cells  : DV→DV connectivity (linear colour scale per panel)
                   └─ skipped if Wt == 0
"""
from __future__ import annotations
from pathlib import Path
from os.path import join
from matplotlib.colors import LogNorm
from scipy.ndimage import gaussian_filter1d         
from scipy.interpolate import PchipInterpolator
from matplotlib.cm import ScalarMappable
from matplotlib.colors import Normalize

import numpy as np
import pandas as pd
import h5py
import matplotlib.pyplot as plt
import matplotlib.gridspec as gridspec

# ─── user settings ──────────────────────────────────────────────────
numBins     = 50 # number of bins for DV-DV connectivity
numPoints_Position = 50 # reduce this number then do interpolation so that it is more smooth
region_name = "DG"
text_size   = 32
# ────────────────────────────────────────────────────────────────────

# ════════════════════════════════════════════════════════════════════
#  alias map (CSV ↔︎ H5)
# ════════════════════════════════════════════════════════════════════
ALIAS: dict[str, str] = {
    "Mossy": "MC",
    "BisC":  "Bistratified",
    "TL":    "Trilaminar",
    "NG":    "Neurogliaform",
}
def aliased(name: str) -> str:
    return ALIAS.get(name, name)

# ════════════════════════════════════════════════════════════════════
#  helper functions
# ════════════════════════════════════════════════════════════════════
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

# dv_connectivity: Dorsal-Ventral connectivity 
def dv_connectivity(pre_cell: str, post_cell: str, region: str, dset, locs, id_ranges):
        
    ########################################################
    ## Convergence 
    ########################################################
    # pre_csv  = f"{region}-{pre_cell}"# for convergence, can comment out?
    # post_csv = f"{region}-{post_cell}"# for convergence, can comment out?
    # pre_h5   = f"{region}-{aliased(pre_cell)}"
    # post_h5  = f"{region}-{aliased(post_cell)}"
    # post_start, post_end = id_ranges[post_csv]
    # connection_map_dv = []
    # for pid in range(post_start, post_end + 1):
    #     post_dv = locs[pid, 1]
    #     try:
    #         pre_ids = dset["Con"][post_h5][pre_h5][str(pid)][:]
    #     except KeyError:
    #         pre_ids = np.array([], dtype=int)
    #     pre_dv = locs[pre_ids, 1] if pre_ids.size else np.array([], float)
    #     connection_map_dv.append((pid, post_dv, pre_dv))

    # pre_dv_list, post_dv_list = [], []
    # for _, post_dv, pre_dv in connection_map_dv:
    #     if pre_dv.size == 0:
    #         continue
    #     pre_dv_list.append(pre_dv)
    #     post_dv_list.append(np.full_like(pre_dv, post_dv))
    ########################################################
    ## Convergence 
    ########################################################
    
    ########################################################
    ## Divergence
    ########################################################
    pre_h5   = f"{region}-{aliased(pre_cell)}"
    post_h5  = f"{region}-{aliased(post_cell)}"
   
    pre_start, pre_end = id_ranges[pre_h5]
    post_start, post_end = id_ranges[post_h5]

    connection_map_dv = []
    for pid in range(pre_start, pre_end + 1):
        ## presyn DV (y-axis)
        pre_dv = locs[pid, 1]
        # outgoing postsyn targets for this presyn cell
        try:
            post_ids = dset["Div"][pre_h5][post_h5][str(pid)][:]
        except KeyError:
            post_ids = np.array([], dtype=int)
        ## postsyn DVs (x-axis)
        post_dv = locs[post_ids, 1] if post_ids.size else np.array([], float)
        connection_map_dv.append((pid, pre_dv, post_dv))

    pre_dv_list, post_dv_list = [], []
    for _, pre_dv, post_dv in connection_map_dv:
        if post_dv.size == 0:
            continue
        # replicate the presyn DV once per outgoing postsyn
        pre_dv_list.append(np.full_like(post_dv, pre_dv))
        post_dv_list.append(post_dv)
    ########################################################
    ## Divergence END
    ########################################################
    
    if not pre_dv_list:
        dummy = np.linspace(0, 1, numBins + 1)
        z = np.zeros((numBins, numBins))
        return z, z, dummy, dummy

    pre_dv_all  = np.concatenate(pre_dv_list)
    post_dv_all = np.concatenate(post_dv_list)

    # pre_start,  pre_end  = id_ranges[pre_h5]
    pre_positions_dv  = locs[pre_start :pre_end  + 1, 1]
    post_positions_dv = locs[post_start:post_end + 1, 1]

    xedges = np.linspace(post_dv_all.min(), post_dv_all.max(), numBins + 1)
    yedges = np.linspace(pre_dv_all .min(), pre_dv_all .max(), numBins + 1)

    raw, _, _ = np.histogram2d(post_dv_all, pre_dv_all, bins=[xedges, yedges]) ## raw counted of number of connections
    hist_norm = normalize_hist2d(raw, xedges, yedges, post_positions_dv, pre_positions_dv) ## connection density
    
    return raw.T, hist_norm.T, xedges, yedges

# ════════════════════════════════════════════════════════════════════
#  main
# ════════════════════════════════════════════════════════════════════
def draw_connectivity_matrix(region_dir: Path, h5_path: Path, region: str = region_name):

    names = (pd.read_csv(region_dir / f"{region}_neuron_names.csv",
                         header=None).iloc[0].dropna().tolist())
    n = len(names)
    conn_tbl = pd.read_csv(region_dir / f"{region}_conn.csv")
    expected = [f"{pre}-{post}" for pre in names for post in names]
    if conn_tbl["name"].tolist() != expected:
        raise ValueError("DG_conn.csv must contain every pre-post pair in DG_neuron_names.csv order")
    # Show the projections enabled in the simulated DG circuit. The anatomical
    # file can contain additional targets, including GC -> BCCCK.
    enabled = set(conn_tbl.loc[conn_tbl["Wt_init"] != 0, "name"])

    with h5py.File(h5_path, "r") as dset:
        locs = dset["Locs"]["HC"][:]

        id_ranges = {}
        for cell in names:
            path = dset["IDranges"][region][aliased(cell)][()]
            id_ranges[f"{region}-{cell}"]          = path   # CSV key
            id_ranges[f"{region}-{aliased(cell)}"] = path   # H5 key
        
        ####################################################################
        ## Plot neuron distribution
        ####################################################################
        distr_cache = {}
        for cell in names:
            start, end = id_ranges[f"{region}-{cell}"]
            y_all = locs[start:end + 1, 1]
          
            y_edges = np.linspace(y_all.min(), y_all.max(), numPoints_Position) # 40
            counts, _ = np.histogram(y_all, bins=y_edges) # no smooth
            centres = 0.5 * (y_edges[1:] + y_edges[:-1])
            distr_cache[cell] = (centres, counts, y_edges)# works
        
        # principal vs interneuron scaling (PC vs others)
        # principal_name = names[0]  # assume first name is PC
        # PROB_MAX_PC    = distr_cache[principal_name][1].max()
        # PROB_MAX_INH   = max(p.max() for name, (_, p, _) in distr_cache.items()
                             # if name != principal_name)
                             
        OWN_RANGE = {"GC", "MC", "Mossy"}  # include both labels just in case

        inh_vals = [
            p.max() for name, (_, p, _) in distr_cache.items()
            if name not in OWN_RANGE
        ]
        PROB_MAX_INH = max(inh_vals) if inh_vals else 1.0
            
        ####################################################################
        ## Build cache for DV-DV connectivity maps
        ####################################################################
        dv_cache   = {}
        all_pos_raw  = []
        all_pos_dens = []
        
        GLOBAL_MAX_RAW  = 0.0
        GLOBAL_MAX_DENS = 0.0
        
        for pre in names:
            for post in names:
                if f"{pre}-{post}" not in enabled:
                    continue
                raw_map, dens_map, xedges, yedges = dv_connectivity(pre, post, region, dset, locs, id_ranges)
                dv_cache[(pre, post)] = (raw_map, dens_map, xedges, yedges)
                
                pos = raw_map[raw_map > 0]
                if pos.size:
                    all_pos_raw.append(pos)

                pos = dens_map[dens_map > 0]
                if pos.size:
                    all_pos_dens.append(pos)
                
                ## global linear range
                GLOBAL_MAX_RAW  = max(GLOBAL_MAX_RAW,  float(raw_map.max()))
                GLOBAL_MAX_DENS = max(GLOBAL_MAX_DENS, float(dens_map.max()))
                
        ## global log range (raw count)
        if all_pos_raw:
            POS_ALL = np.concatenate(all_pos_raw)
            LOG_MIN_RAW = 1.0 # minimal 1 connection
            LOG_MAX_RAW = float(POS_ALL.max())
        else:
            LOG_MIN_RAW, LOG_MAX_RAW = 1.0, 1.0

        ## global log range (density)
        if all_pos_dens:
            POS_ALL = np.concatenate(all_pos_dens)
            LOG_MIN_DENS = 1e-5 # set minimal density as 1e-5
            LOG_MAX_DENS = float(POS_ALL.max())
        else:
            LOG_MIN_DENS, LOG_MAX_DENS = 1e-5, 1.0
      
    ############################################################################
    ## Plot connectivity matrix (GridSpec: extra last column for ONE shared cbar)
    ############################################################################
    nrows = n+1
    ncols = n+2  

    fig_raw = plt.figure(figsize=(3*(n+1)+1.2, 3*(n+1)))
    gs_raw = gridspec.GridSpec(nrows, ncols, figure=fig_raw, width_ratios=[1] * (n+1)+[0.08],
                               wspace=0.15, hspace=0.15)

    fig_dens = plt.figure(figsize=(3*(n+1)+1.2, 3*(n+1)))
    gs_dens = gridspec.GridSpec(nrows, ncols, figure=fig_dens, width_ratios=[1] * (n + 1) + [0.08],
                               wspace=0.15, hspace=0.15)

    axes_raw  = np.empty((nrows, n + 1), dtype=object)
    axes_dens = np.empty((nrows, n + 1), dtype=object)

    for i in range(nrows):
        for j in range(n + 1):
            axes_raw[i, j]  = fig_raw.add_subplot(gs_raw[i, j])
            axes_dens[i, j] = fig_dens.add_subplot(gs_dens[i, j])

    ## one shared colorbar axis on the far right; start from row 1 so it's "lower"
    # cax_raw = fig_raw.add_subplot(gs_raw[1:, -1]) ## occupy the last column
    # cax_dens = fig_dens.add_subplot(gs_dens[1:, -1]) ## occupy the last column
    
    cax_raw = fig_raw.add_subplot(gs_raw[4:6, -1]) ## occupy row 4-5
    cax_dens = fig_dens.add_subplot(gs_dens[4:6, -1]) ## occupy row 4-5

    for i in range(n + 1):
        for j in range(n + 1):

            axr = axes_raw[i, j]
            axd = axes_dens[i, j]

            axr.set_xticks([]); axr.set_yticks([])
            axd.set_xticks([]); axd.set_yticks([])

            # "close histogram"
            for ax in (axr, axd):
                for s in ax.spines.values():
                    s.set_visible(False)

            if i == 0 and j == 0:
                axr.axis("off"); axd.axis("off")
                continue

           # first column : inputs (rotated line plot)
            if j == 0 and i > 0:
                cell = names[i - 1]
                centres, counts, y_edges = distr_cache[cell]

                if counts.size >= 2:
                    f = PchipInterpolator(centres, counts.astype(float))
                    y_fine = np.linspace(centres[0], centres[-1], 400)
                    counts_fine = f(y_fine)
                    # fill grey (closed to baseline x=0)
                    axr.fill_betweenx(y_fine, 0, counts_fine, color='0.7', linewidth=0)
                    axd.fill_betweenx(y_fine, 0, counts_fine, color='0.7', linewidth=0)

                    # outline (optional but usually nice)
                    axr.plot(counts_fine, y_fine, color='k', linewidth=1)
                    axd.plot(counts_fine, y_fine, color='k', linewidth=1)

                else:
                    axr.fill_betweenx(centres, 0, counts, color='0.7', linewidth=0)
                    axd.fill_betweenx(centres, 0, counts, color='0.7', linewidth=0)
                    axr.plot(counts, centres, color='k', linewidth=1)
                    axd.plot(counts, centres, color='k', linewidth=1) 

                    

                # max_val = PROB_MAX_PC if cell == principal_name else PROB_MAX_INH
                # axr.set_xlim(0, max_val); axr.invert_xaxis()
                # axd.set_xlim(0, max_val); axd.invert_xaxis()
                
                if cell in OWN_RANGE:
                    max_val = counts.max() if counts.size else 1.0
                else:
                    max_val = PROB_MAX_INH

                axr.set_xlim(0, max_val); axr.invert_xaxis()
                axd.set_xlim(0, max_val); axd.invert_xaxis()
                
                axr.set_ylim(y_edges[0], y_edges[-1]); axr.set_yticks([])
                axd.set_ylim(y_edges[0], y_edges[-1]); axd.set_yticks([])
                axr.set_ylabel(cell, rotation='vertical', fontsize=text_size)
                axd.set_ylabel(cell, rotation='vertical', fontsize=text_size)
                continue

            # first row: DV distribution
            if i == 0 and j > 0:
                cell = names[j - 1]
                centres, counts, y_edges = distr_cache[cell]

                if counts.size >= 2:
                    f = PchipInterpolator(centres, counts.astype(float))
                    y_fine = np.linspace(centres[0], centres[-1], 400)
                    counts_fine = f(y_fine)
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
  
                
                # max_val = PROB_MAX_PC if cell == principal_name else PROB_MAX_INH
                # axr.set_ylim(0, max_val)
                # axd.set_ylim(0, max_val)
                
                if cell in OWN_RANGE:
                    max_val = counts.max() if counts.size else 1.0
                else:
                    max_val = PROB_MAX_INH

                axr.set_ylim(0, max_val)
                axd.set_ylim(0, max_val)
                
                
                axr.set_xlim(y_edges[0], y_edges[-1]); axr.set_xticks([])
                axd.set_xlim(y_edges[0], y_edges[-1]); axd.set_xticks([])
                axr.set_title(cell, fontsize=28)
                axd.set_title(cell, fontsize=28)
                continue

            # inner DV-DV panels
            pre  = names[i-1]
            post = names[j-1]

            if (pre, post) not in dv_cache:
                axr.axis("off"); axd.axis("off")
                continue

            raw_map, dens_map, xedges, yedges = dv_cache[(pre, post)]
            extent = [xedges[0], xedges[-1], yedges[0], yedges[-1]]

            ## Connection Plot 
            masked_raw = np.ma.masked_where(raw_map <= 0, raw_map)
            cmap_raw = plt.cm.binary.copy()
            cmap_raw.set_bad(color='white')

            axr.imshow(masked_raw, origin='lower', cmap=cmap_raw,
                       vmin=0, vmax=raw_map.max(), # linear scale per subplot
                       extent=extent, aspect='auto')

            # Cmax label (RAW)
            cmax_raw = int(raw_map.max())
            # axr.text(0.02, 0.99, f"Cmax={cmax_raw}", transform=axr.transAxes, ha="left", va="top",
            #          fontsize=14, bbox=dict(facecolor="white", edgecolor="none", alpha=0.7))
            
            axr.set_title(f"{cmax_raw}", fontsize=28, pad=2)

            ## Connection Density Plot 
            masked_dens = np.ma.masked_where(dens_map <= 0, dens_map)
            cmap_dens = plt.cm.binary.copy()
            cmap_dens.set_bad(color='white')

            axd.imshow(masked_dens, origin='lower', cmap=cmap_dens,
                       vmin=0, vmax=dens_map.max(),# linear scale per subplot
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

# ════════════════════════════════════════════════════════════════════
#  run
# ════════════════════════════════════════════════════════════════════
if __name__ == "__main__":
    here       = Path(__file__).resolve().parent
    region_dir = here
    # h5_path    = here.parent.parent / "connectivity" / "data_convergence_scale10_EC3_ECINfullscale.h5"#data_convergence_scale10
    h5_path    = here.parent.parent / "connectivity" / "CA1_ECscale2_data_divergence_scale10_fixed.h5"
    draw_connectivity_matrix(region_dir, h5_path)
