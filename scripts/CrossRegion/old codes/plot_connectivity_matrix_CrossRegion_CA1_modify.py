#!/usr/bin/env python3
"""
draw_cross_connectivity_matrix.py
---------------------------------
Cross-region connectivity matrix.

  • first column : DV histogram of INPUT cells          (common y-axis)
  • first row    : DV histogram of LOCAL cells (rotated, common y-axis)
  • inner cells  : DV→DV connectivity  (per-panel linear scale + edge blur)
"""

from __future__ import annotations
from pathlib import Path
import numpy as np
import pandas as pd
import h5py
import matplotlib.pyplot as plt
from scipy.ndimage import gaussian_filter
from matplotlib.colors import LogNorm

# ─── user settings ──────────────────────────────────────────────
numBins     = 30
region_name = "CA1"          # DG, CA3, …
text_size   = 30
EDGE_BINS   = 2             # outer bins that are blurred
SIGMA       = 1.5           # σ for gaussian_filter
ATTEN       = 0.5           # extra dimming applied to blurred edge (0–1)
DO_BLUR     = False          # set to True if we want blurred


# ════════════════════════════════════════════════════════════════
#  alias map (CSV ↔︎ H5)
# ════════════════════════════════════════════════════════════════
ALIAS = {
    "MEC-Stellate": "MEC3",
    "LEC-Stellate": "LEC3",
    "DG-GC":        "GC",
    "Mossy":        "MC",
    "CA3-PC":       "PC",
    "BisC":         "Bistratified",
    "TL":           "Trilaminar",
    "NG":           "Neurogliaform",
    
    "MEC-III":       "MEC3",  
    "LEC-III":       "LEC3",   
    "CA1-PC":        "PC",     
}
def aliased(name: str) -> str:          # idempotent
    return ALIAS.get(name, name)

# ════════════════════════════════════════════════════════════════
#  DV→DV helper (raw counts, like unit test)
# ════════════════════════════════════════════════════════════════
def dv_connectivity(pre_cell:str, pre_region:str,
                    post_cell:str, post_region:str,
                    dset, locs_tbl:dict[str,np.ndarray],
                    id_ranges, bins=numBins):
    """Return raw 2-D histogram (no normalisation) and its edges."""
    pre_key     = f"{pre_region}-{aliased(pre_cell)}"
    post_key    = f"{post_region}-{aliased(post_cell)}"
    
    locs_pre  = locs_tbl["EC"] if pre_region=="EC" else locs_tbl["HC"]
    locs_post = locs_tbl["HC"]
    
    ########################################################
    ## Convergence 
    ########################################################
    # post_start, post_end = id_ranges[post_key]
    # pre_dv, post_dv = [], []
    # for pid in range(post_start, post_end+1):
    #     post_dv_val = locs_post[pid,1]
    #     try:
    #         pre_ids = dset["Con"][post_key][pre_key][str(pid)][:]
    #     except KeyError:
    #         pre_ids = np.empty(0, dtype=int)
    #     if pre_ids.size:
    #         pre_dv.append(locs_pre[pre_ids,1])
    #         post_dv.append(np.full_like(pre_ids, post_dv_val, dtype=float))
    # if not pre_dv:                       # no connections at all
    #     dummy = np.linspace(0,1,bins+1)
    #     return np.zeros((bins,bins)), dummy, dummy

    # pre_all  = np.concatenate(pre_dv)
    # post_all = np.concatenate(post_dv)

    # # --- raw counts histogram (unit-test style) -----------------
    # heat, xedges, yedges = np.histogram2d(
    #     post_all,           # postsynaptic DV on x-axis
    #     pre_all,            # presynaptic DV on y-axis
    #     bins=bins,
    #     range=[
    #         [post_all.min(), post_all.max()],
    #         [pre_all.min(),  pre_all.max()]
    #     ]
    # )
    # return heat.T, xedges, yedges        # transpose → rows = y, cols = x
   ########################################################
   ## Convergence END
   ########################################################
   
   ########################################################
   ## Convergence END
   ########################################################

   ########################################################
   ## Divergence 
   ########################################################
    pre_start, pre_end = id_ranges[pre_key]
    pre_dv, post_dv = [], []
    for pid in range(pre_start, pre_end + 1):
        pre_dv_val = locs_pre[pid, 1]  # presyn DV (y-axis)
        try:
            post_ids = dset["Div"][pre_key][post_key][str(pid)][:]
        except KeyError:
           post_ids = np.empty(0, dtype=int)
        if post_ids.size:
            post_dv.append(locs_post[post_ids, 1])                       # postsyn DVs (x-axis)
            pre_dv.append(np.full_like(post_ids, pre_dv_val, dtype=float))  # replicate presyn DV
    if not pre_dv:
        dummy = np.linspace(0, 1, bins + 1)
        return np.zeros((bins, bins)), dummy, dummy

    pre_all  = np.concatenate(pre_dv)
    post_all = np.concatenate(post_dv)

    heat, xedges, yedges = np.histogram2d(
        post_all, pre_all, bins=bins,
        range=[[post_all.min(), post_all.max()],
               [pre_all .min(), pre_all .max()]]
    )
    return heat.T, xedges, yedges          # rows = y-bins, cols = x-bins

   ########################################################
   ## Divergence END
   ########################################################


# ════════════════════════════════════════════════════════════════
#  main
# ════════════════════════════════════════════════════════════════
def draw_connectivity_matrix(region_dir:Path, h5_path:Path,
                             region:str=region_name, bins:int=numBins):

    # 1) CSV cell-type lists ------------------------------------------------
    inputs = pd.read_csv(region_dir/f"{region}_cross_input_names.csv",
                         header=None).iloc[0].dropna().tolist()
    locals = pd.read_csv(region_dir/f"{region}_cross_localneuron_names.csv",
                         header=None).iloc[0].dropna().tolist()
    n_in, n_lo = len(inputs), len(locals)

    conn_tbl = pd.read_csv(region_dir/f"{region}_cross_conn_initial.csv")
    W = conn_tbl["Wt"] if "Wt" in conn_tbl.columns else conn_tbl.iloc[:,10]

    # 2) open HDF5 ----------------------------------------------------------
    with h5py.File(h5_path,"r") as dset:
        locs_tbl = {"EC": dset["Locs"]["EC"][:],
                    "HC": dset["Locs"]["HC"][:]}

        # ---- ID-ranges ----------------------------------------------------
        id_ranges = {}
        for c in inputs:
            if '-' in c and c.split('-', 1)[0] in ("EC", "DG", "CA1", "CA3"):
                pre_reg, raw_cell = c.split('-', 1)
            else:
                pre_reg, raw_cell = "EC", c
            key = aliased(raw_cell)
            p = dset["IDranges"][pre_reg][key][()]
            id_ranges[c] = p
            id_ranges[f"{pre_reg}-{key}"] = p   # alias form

        for c in locals:
            key = aliased(c)
            p = dset["IDranges"][region][key][()]
            id_ranges[f"{region}-{c}"]   = p
            id_ranges[f"{region}-{key}"] = p

        # ---- DV histograms (input / local) -------------------------------
        distr_in, distr_lo = {}, {}
        for c in inputs:
            if '-' in c and c.split('-', 1)[0] in ("EC", "DG", "CA1", "CA3"):
                pre_reg, _ = c.split('-', 1)
            else:
                pre_reg = "EC"
            start, end = id_ranges[c]
            ysrc = "EC" if pre_reg == "EC" else "HC"
            y = locs_tbl[ysrc][start:end + 1, 1]
            ye = np.linspace(y.min(),y.max(),10)
            cnt,_ = np.histogram(y,bins=ye)
            centres = 0.5*(ye[1:]+ye[:-1])
            distr_in[c] = (centres, cnt, ye)

        for c in locals:
            start,end = id_ranges[f"{region}-{c}"]
            y = locs_tbl["HC"][start:end+1,1]
            ye = np.linspace(y.min(),y.max(),10)
            cnt,_ = np.histogram(y,bins=ye)
            centres = 0.5*(ye[1:]+ye[:-1])
            distr_lo[c] = (centres, cnt, ye)

        # ---- principal vs interneuron scale for LOCAL cells --------------
        principal_name = locals[0]  # assume first local is PC
        PROB_MAX_PC_LO  = distr_lo[principal_name][1].max()
        PROB_MAX_INH_LO = max(p.max() for name, (_, p, _) in distr_lo.items()
                              if name != principal_name)

        # ---- DV→DV maps ---------------------------------------------------
        dv_cache = {}
        all_pos    = [] # global log range variable
        all_dv_max = [] # global linear range variable
        for pre in inputs:
            if '-' in pre and pre.split('-', 1)[0] in ("EC", "DG", "CA1", "CA3"):
                pre_reg, pre_cell_raw = pre.split('-', 1)
            else:
                pre_reg, pre_cell_raw = "EC", pre
            for post in locals:
              dv_cache[(pre, post)] = dv_connectivity(
                aliased(pre_cell_raw), pre_reg,
                aliased(post),         region,
                dset, locs_tbl, id_ranges, bins)
              
         # ---- global log range (shared across all subplots) ----
        all_pos = []
        for (pre, post), (data, _, _) in dv_cache.items():
            pos = data[data > 0]
            if pos.size:
                all_pos.append(pos)

        if all_pos:
            POS_ALL = np.concatenate(all_pos)
            LOG_MIN = 1.0 #max(POS_ALL.min(), 1e-6)  # floor to avoid 0 in LogNorm
            LOG_MAX = float(POS_ALL.max()) #POS_ALL.max()
        else:
            LOG_MIN, LOG_MAX = 1.0, 1.0 #1e-6, 1.0        # fallback if everything is zero

    # 3) draw --------------------------------------------------------------
    fig, axes = plt.subplots(n_in+1, n_lo+1,
                             figsize=(3*(n_lo+1), 3*(n_in+1)))

    for i in range(n_in+1):
        for j in range(n_lo+1):
            ax = axes[i,j]; ax.set_xticks([]); ax.set_yticks([])

            if (i==0 and j==0):
                ax.axis("off")
                continue

            # first column : inputs
            if j==0 and i>0:
                cell = inputs[i-1]
                centres,cnts,ye = distr_in[cell]

                # line version of horizontal histogram
                if cnts.size > 0:
                    cnts_ext = np.concatenate((cnts, [cnts[-1]]))
                else:
                    cnts_ext = cnts
                ax.step(cnts_ext, ye, where='pre', color='C0')  # x=counts, y=DV edges

                ax.invert_xaxis()
                ax.set_ylim(ye[0],ye[-1])
                ax.set_ylabel(cell,
                              rotation='vertical',fontsize=text_size)
                continue

            # first row : locals (rotated)
            if i==0 and j>0:
                cell = locals[j-1]
                centres,cnts,ye = distr_lo[cell]

                # line version of vertical histogram
                if cnts.size > 0:
                    cnts_ext = np.concatenate((cnts, [cnts[-1]]))
                else:
                    cnts_ext = cnts
                ax.step(ye, cnts_ext, where='pre', color='C0')  # x=DV edges, y=counts

                # PC vs interneuron y-scale
                max_val = PROB_MAX_PC_LO if cell == principal_name else PROB_MAX_INH_LO
                ax.set_ylim(0, max_val)
                ax.set_xlim(ye[0],ye[-1])
                ax.set_xticks([])
                # remove subtitles for histogram row
                # ax.set_title(locals[j-1],fontsize=text_size)
                continue

            # inner panels
            pre,post = inputs[i-1], locals[j-1]
            w_idx = (i - 1) * n_lo + (j - 1)                    # unchanged
            if w_idx >= len(W) or W.iloc[w_idx] == 0:
                 ax.axis("off")
                 continue

            data, xedges, yedges = dv_cache[(pre,post)]
            # data = data.copy()                        # we’ll blur in-place

            # if DO_BLUR and EDGE_BINS > 0:
            #     blurred = gaussian_filter(data, sigma=SIGMA, mode='reflect')
            #     data[:EDGE_BINS,:]   = blurred[:EDGE_BINS,:]   * ATTEN
            #     data[-EDGE_BINS:,:]  = blurred[-EDGE_BINS:,:]  *ATTEN
            #     data[:, :EDGE_BINS]  = blurred[:, :EDGE_BINS]  * ATTEN
            #     data[:, -EDGE_BINS:] = blurred[:, -EDGE_BINS:] * ATTEN

            # masked = np.ma.masked_where(data == 0, data)
            
            raw_count = data  # keep raw counts
            masked = np.ma.masked_where(raw_count <= 0, raw_count)
            cmap   = plt.cm.binary.copy(); cmap.set_bad('white')
            im = ax.imshow(masked,
                           origin='lower',
                           aspect='auto',
                           extent=[xedges[0], xedges[-1],
                                   yedges[0], yedges[-1]],
                           cmap=cmap, 
                           #vmin=0, vmax=data.max() # each plot has its linear range
                           norm=LogNorm(vmin=LOG_MIN, vmax=LOG_MAX)
                           )

            # colour-bar removed as requested
            # plt.colorbar(im, ax=ax, orientation='vertical',
            #              fraction=0.046, pad=0.02)

    plt.tight_layout()
    plt.show()

# ═══════════════════════════════════════════════════════════════
#  run
# ═══════════════════════════════════════════════════════════════
if __name__ == "__main__":
    here = Path(__file__).resolve().parent
    draw_connectivity_matrix(
        region_dir = here,
        # h5_path=here.parent.parent/"connectivity"/"data_convergence_scale10_EC3_ECINfullscale.h5"
        h5_path=here.parent.parent/"connectivity"/"CA1_ECscale3_data_divergence_scale10.h5"
    )
