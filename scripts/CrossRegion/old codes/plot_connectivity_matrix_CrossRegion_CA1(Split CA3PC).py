#!/usr/bin/env python3
"""
draw_cross_connectivity_matrix_CA1_subPC.py
------------------------------------------
CA1 cross‑region connectivity matrix with CA3‑PC split into
sub‑populations a / b / c.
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
region_name = "CA1"
text_size   = 30

DO_BLUR   = False
EDGE_BINS = 2
SIGMA     = 1.5
ATTEN     = 0.5
# ────────────────────────────────────────────────────────────────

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
    "CA1-PC":       "PC",     
}
def aliased(name: str) -> str:
    return ALIAS.get(name, name)

# ════════════════════════════════════════════════════════════════
#  subtype‑aware DV→DV helper
# ════════════════════════════════════════════════════════════════
def tag_lookup(ids: np.ndarray, subtype_byte: bytes, tag_dict: dict[int, bytes]) -> np.ndarray:
    """Return a boolean mask selecting ids whose tag matches subtype_byte."""
    tags = np.fromiter((tag_dict.get(int(i), b'') for i in ids), dtype='|S1')
    return tags == subtype_byte

def dv_connectivity(pre_cell:str, pre_region:str,
                    post_cell:str, post_region:str,
                    dset, locs_tbl, id_ranges, tag_dict,
                    bins=numBins):

    if pre_cell.startswith("PC-"):
        base_cell, subtype = pre_cell.split('-', 1)      # 'PC', 'a' | 'b' | 'c'
        subtype_byte = subtype.encode()
    else:
        base_cell, subtype_byte = pre_cell, None

    pre_key  = f"{pre_region}-{aliased(base_cell)}"
    post_key = f"{post_region}-{aliased(post_cell)}"
    
    locs_pre  = locs_tbl["EC"] if pre_region == "EC" else locs_tbl["HC"]
    locs_post = locs_tbl["HC"]
    
    ########################################################
    ## Convergence 
    ########################################################
    # post_start, post_end = id_ranges[post_key]
    # pre_dv, post_dv = [], []
    # for pid in range(post_start, post_end + 1):
    #     post_dv_val = locs_post[pid, 1]
    #     try:
    #         pre_ids = dset["Con"][post_key][pre_key][str(pid)][:]
    #     except KeyError:
    #         pre_ids = np.empty(0, dtype=int)

    #     if pre_ids.size and subtype_byte and pre_region == "CA3" and base_cell == "PC":
    #         mask = tag_lookup(pre_ids, subtype_byte, tag_dict)
    #         pre_ids = pre_ids[mask]

    #     if pre_ids.size:
    #         pre_dv.append(locs_pre[pre_ids, 1])
    #         post_dv.append(np.full_like(pre_ids, post_dv_val, dtype=float))

    # if not pre_dv:
    #     dummy = np.linspace(0, 1, bins + 1)
    #     return np.zeros((bins, bins)), dummy, dummy

    # pre_all  = np.concatenate(pre_dv)
    # post_all = np.concatenate(post_dv)

    # heat, xedges, yedges = np.histogram2d(
    #     post_all, pre_all, bins=bins,
    #     range=[[post_all.min(), post_all.max()],
    #            [pre_all .min(), pre_all .max()]]
    # )
    # return heat.T, xedges, yedges     # rows = y‑bins
    
    ########################################################
    ## Convergence END
    ########################################################

    ########################################################
    ## Divergence
    ########################################################
    pre_start, pre_end = id_ranges[pre_key]

    # limit presyn IDs to subtype when CA3-PC-a/b/c
    pre_ids_all = np.arange(pre_start, pre_end + 1)
    if subtype_byte and pre_region == "CA3" and base_cell == "PC":
        mask = tag_lookup(pre_ids_all, subtype_byte, tag_dict)
        pre_ids_all = pre_ids_all[mask]

    pre_dv, post_dv = [], []
    for pid in pre_ids_all:
        pre_val = locs_pre[pid, 1]  # presyn DV (y)
        try:
            post_ids = dset["Div"][pre_key][post_key][str(pid)][:]
        except KeyError:
            post_ids = np.empty(0, dtype=int)
        if post_ids.size:
            post_dv.append(locs_post[post_ids, 1])                     # postsyn DV (x)
            pre_dv.append(np.full_like(post_ids, pre_val, dtype=float))# replicate presyn DV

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
    return heat.T, xedges, yedges
    ########################################################
    ## Divergence END
    ########################################################


# ════════════════════════════════════════════════════════════════
#  main
# ════════════════════════════════════════════════════════════════
def draw_connectivity_matrix(region_dir:Path, h5_path:Path, bins=numBins):

    raw_inputs = pd.read_csv(region_dir/"CA1_cross_input_names.csv",
                             header=None).iloc[0].dropna().tolist()
    inputs = []
    for c in raw_inputs:
        if c == "CA3-PC":
            inputs.extend(["CA3-PC-a", "CA3-PC-b", "CA3-PC-c"])
        else:
            inputs.append(c)

    locals = pd.read_csv(region_dir/"CA1_cross_localneuron_names.csv",
                         header=None).iloc[0].dropna().tolist()
    n_in, n_lo = len(inputs), len(locals)

    conn_tbl = pd.read_csv(region_dir/"CA1_cross_conn_initial.csv")
    W = conn_tbl["Wt"] if "Wt" in conn_tbl.columns else conn_tbl.iloc[:, 10]

    # 2) open HDF5 ---------------------------------------------------------
    with h5py.File(h5_path, "r") as dset:
        locs_tbl = {"EC": dset["Locs"]["EC"][:],
                    "HC": dset["Locs"]["HC"][:]}

        # ----- build ID→tag dict -----------------------------------------
        tag_dict = {int(k): dset["CAregion"][k][()] for k in dset["CAregion"].keys()}

        # ---- ID‑ranges ---------------------------------------------------
        # id_ranges = {}
        # for c in inputs:
        #     pre_reg, pre_cell = c.split('-', 1)
        #     base_cell = pre_cell.split('-', 1)[0]
        #     key = aliased(base_cell)
        #     id_ranges[c] = dset["IDranges"][pre_reg][key][()]
        
        id_ranges = {}
        for c in inputs:
            if '-' in c and c.split('-', 1)[0] in ("EC", "DG", "CA1", "CA3"):
                pre_reg, pre_cell_full = c.split('-', 1)
                base_cell = pre_cell_full.split('-', 1)[0]
                key = aliased(base_cell) # e.g., "PC" -> "PC"
            else:
                pre_reg, pre_cell_full = "EC", c
                key = aliased(pre_cell_full) # "MEC-III" -> "MEC3", "LEC-III" -> "LEC3"
            
            id_ranges[c] = dset["IDranges"][pre_reg][key][()]
            id_ranges[f"{pre_reg}-{key}"] = id_ranges[c]   # alias form


        for c in locals:
            key = aliased(c)
            rng = dset["IDranges"]["CA1"][key][()]
            id_ranges[f"CA1-{c}"]   = rng
            id_ranges[f"CA1-{key}"] = rng

        # ---- DV histograms ----------------------------------------------
        # distr_in, distr_lo = {}, {}
        # for c in inputs:
        #     pre_reg, pre_cell = c.split('-', 1)
        #     base_cell = pre_cell.split('-', 1)[0]
        #     start, end = id_ranges[c]
        #     ysrc = "EC" if pre_reg == "EC" else "HC"

        #     if '-' in pre_cell and pre_reg == "CA3" and base_cell == "PC":
        #         subtype_byte = pre_cell.split('-', 1)[1].encode()
        #         ids = np.arange(start, end + 1)
        #         mask = tag_lookup(ids, subtype_byte, tag_dict)
        #         y = locs_tbl[ysrc][ids[mask], 1]
        #     else:
        #         y = locs_tbl[ysrc][start:end + 1, 1]

        #     ye = np.linspace(y.min(), y.max(), 10) if y.size else np.linspace(0, 1, 10)
        #     cnt, _ = np.histogram(y, bins=ye) if y.size else (np.zeros(9, int), None)
        #     centres = 0.5 * (ye[1:] + ye[:-1])
        #     distr_in[c] = (centres, cnt, ye)
        
        distr_in, distr_lo = {}, {}
        for c in inputs:
            if '-' in c and c.split('-', 1)[0] in ("EC", "DG", "CA1", "CA3"):
                pre_reg, pre_cell_full = c.split('-', 1)
            else:
                pre_reg, pre_cell_full = "EC", c
            start, end = id_ranges[c]
            ysrc = "EC" if pre_reg == "EC" else "HC"
            # handle CA3-PC-a/b/c filtering as you already do:
            base_cell = pre_cell_full.split('-', 1)[0]
            if '-' in pre_cell_full and pre_reg == "CA3" and base_cell == "PC":
                subtype_byte = pre_cell_full.split('-', 1)[1].encode()
                ids = np.arange(start, end + 1)
                mask = tag_lookup(ids, subtype_byte, tag_dict)
                y = locs_tbl[ysrc][ids[mask], 1]
            else:
                y = locs_tbl[ysrc][start:end + 1, 1]
            ye = np.linspace(y.min(), y.max(), 10) if y.size else np.linspace(0, 1, 10)
            cnt, _ = np.histogram(y, bins=ye) if y.size else (np.zeros(9, int), None)
            centres = 0.5 * (ye[1:] + ye[:-1])
            distr_in[c] = (centres, cnt, ye)


        for c in locals:
            start, end = id_ranges[f"CA1-{c}"]
            y = locs_tbl["HC"][start:end + 1, 1]
            ye = np.linspace(y.min(), y.max(), 10)
            cnt, _ = np.histogram(y, bins=ye)
            centres = 0.5 * (ye[1:] + ye[:-1])
            distr_lo[c] = (centres, cnt, ye)

        # ---- DV→DV maps --------------------------------------------------
        # dv_cache = {}
        # for pre in inputs:
        #     pre_reg, pre_cell = pre.split('-', 1)
        #     for post in locals:
        #         dv_cache[(pre, post)] = dv_connectivity(
        #             pre_cell, pre_reg, post, "CA1",
        #             dset, locs_tbl, id_ranges, tag_dict, bins)
        
        dv_cache = {}
        for pre in inputs:
            if '-' in pre and pre.split('-', 1)[0] in ("EC", "DG", "CA1", "CA3"):
                pre_reg, pre_cell = pre.split('-', 1)
            else:
                pre_reg, pre_cell = "EC", pre
            for post in locals:
                dv_cache[(pre, post)] = dv_connectivity(
                    pre_cell, pre_reg, post, "CA1",
                    dset, locs_tbl, id_ranges, tag_dict, bins)
                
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

    # 3) draw -------------------------------------------------------------
    fig, axes = plt.subplots(n_in + 1, n_lo + 1,
                             figsize=(3 * (n_lo + 1), 3 * (n_in + 1)))

    for i in range(n_in + 1):
        for j in range(n_lo + 1):
            ax = axes[i, j]; ax.set_xticks([]); ax.set_yticks([])

            if i == 0 and j == 0:
                ax.axis("off"); continue

            if j == 0 and i > 0:  # first column
                centres, cnts, ye = distr_in[inputs[i - 1]]
                ax.barh(centres, cnts, height=np.diff(ye)[0],
                        color='C0', edgecolor='black')
                ax.invert_xaxis()
                ax.set_ylim(ye[0], ye[-1])
                ax.set_ylabel(inputs[i - 1],
                              rotation='vertical', fontsize=text_size)
                continue

            if i == 0 and j > 0:  # first row
                centres, cnts, ye = distr_lo[locals[j - 1]]
                ax.bar(centres, cnts, width=np.diff(ye)[0],
                       color='C0', edgecolor='black')
                ax.set_xlim(ye[0], ye[-1])
                ax.set_title(locals[j - 1], fontsize=text_size)
                continue

            # inner panels
            pre, post = inputs[i - 1], locals[j - 1]
            base_pre = pre
            if pre.startswith("CA3-PC-"):          # CA3-PC-a / -b / -c
                base_pre = "CA3-PC"
            base_idx = raw_inputs.index(base_pre)  # index in original CSV list
            w_idx    = base_idx * n_lo + (j - 1)

            if w_idx < len(W) and W.iloc[w_idx] == 0:
                ax.axis("off")
                continue
            
            
            #idx = (i - 1) * n_lo + (j - 1)
            #if idx < len(W) and W.iloc[idx] == 0:     # ← skip only true zero‑weight cells
            #    ax.axis("off");
            #    continue

            data, xedges, yedges = dv_cache[(pre, post)]
            # if DO_BLUR and EDGE_BINS > 0:
            #     blurred = gaussian_filter(data, sigma=SIGMA, mode='reflect')
            #     data[:EDGE_BINS, :]   = blurred[:EDGE_BINS, :]   * ATTEN
            #     data[-EDGE_BINS:, :]  = blurred[-EDGE_BINS:, :]  * ATTEN
            #     data[:, :EDGE_BINS]   = blurred[:, :EDGE_BINS]   * ATTEN
            #     data[:, -EDGE_BINS:]  = blurred[:, -EDGE_BINS:]  * ATTEN

            # masked = np.ma.masked_where(data == 0, data)
            
            
            raw_count = data  # keep raw counts
            masked = np.ma.masked_where(raw_count <= 0, raw_count)
            cmap = plt.cm.binary.copy(); cmap.set_bad('white')
            im = ax.imshow(masked, origin='lower', aspect='auto',
                           extent=[xedges[0], xedges[-1],
                                   yedges[0], yedges[-1]],
                           cmap=cmap, 
                           #vmin=0, vmax=data.max() # each plot has its linear range
                           norm=LogNorm(vmin=LOG_MIN, vmax=LOG_MAX)
                           )
            plt.colorbar(im, ax=ax, orientation='vertical',
                         fraction=0.046, pad=0.02)

    plt.tight_layout(); plt.show()

# ════════════════════════════════════════════════════════════════
#  run
# ════════════════════════════════════════════════════════════════
if __name__ == "__main__":
    here = Path(__file__).resolve().parent
    draw_connectivity_matrix(
        region_dir=here,
        # h5_path=here.parent.parent/"connectivity"/"data_convergence_scale10_EC3_ECINfullscale.h5"
        h5_path=here.parent.parent/"connectivity"/"data_divergence_scale10_update.h5"
    )
