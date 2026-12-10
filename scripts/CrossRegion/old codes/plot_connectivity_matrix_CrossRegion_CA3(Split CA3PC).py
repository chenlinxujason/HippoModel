#!/usr/bin/env python3
"""
draw_cross_connectivity_matrix_CA3_subPC.py
------------------------------------------
CA3 cross-region connectivity matrix with CA3-PC split into
sub-populations a / b / c.

Inputs
  • MEC-Stellate, LEC-Stellate   (EC  → locs table “EC”)
  • DG-GC                        (DG  → locs table “HC”)

Locals
  • CA3 interneurons  +  PC-a / PC-b / PC-c   (all in locs table “HC”)

Layout
  • first column : DV histogram of INPUT cells          (common y-axis)
  • first row    : DV histogram of LOCAL cells          (common y-axis)
  • inner cells  : DV→DV raw-count connectivity (+ optional edge blur)
"""

from __future__ import annotations
from pathlib import Path
import numpy as np
import pandas as pd
import h5py
import matplotlib.pyplot as plt
from  scipy.ndimage import gaussian_filter
from matplotlib.colors import LogNorm  


# ─── user settings ──────────────────────────────────────────────
numBins     = 30
region_name = "CA3"
text_size   = 30
DO_BLUR     = False
EDGE_BINS   = 2
SIGMA       = 1.5
ATTEN       = 0.5
# ────────────────────────────────────────────────────────────────

# ═════════════════════════════════ alias map ════════════════════
ALIAS = {
    "MECII-Stellate": "MEC",
    "LECII-Stellate": "LEC",
    "DG-GC":        "GC",
    "Mossy":        "MC",
    "CA3-PC":       "PC",
    "BisC":         "Bistratified",
    "TL":           "Trilaminar",
    "NG":           "Neurogliaform",
}
def aliased(name:str) -> str:
    return ALIAS.get(name, name)

# ═════════════ helper: CA3-PC tag lookup (b'a' / b'b' / b'c') ═══
def tag_mask(ids:np.ndarray, want:bytes, tag_dict:dict[int,bytes]) -> np.ndarray:
    tags = np.fromiter((tag_dict.get(int(i), b'') for i in ids), dtype='|S1')
    return tags == want

# ═══════════ DV→DV raw-count histogram with subtype support ═════
def dv_connectivity(pre_cell:str, pre_region:str,
                    post_cell:str, post_region:str,
                    dset, locs_tbl, id_ranges, tag_dict, bins=numBins):

    # ── handle postsyn subtype (PC-a / PC-b / PC-c) ─────────────
    if post_cell.startswith("PC-"):
        base_post, sub = post_cell.split('-', 1)      # 'PC', 'a|b|c'
        sub_byte = sub.encode()
    else:
        base_post, sub_byte = post_cell, None

    pre_key  = f"{pre_region}-{aliased(pre_cell)}"
    post_key = f"{post_region}-{aliased(base_post)}"   # <- base key!

    locs_pre  = locs_tbl["EC"] if pre_region=="EC" else locs_tbl["HC"]
    locs_post = locs_tbl["HC"]

    ########################################################
    ## Convergence 
    ########################################################
    # restrict postsyn IDs to the requested subtype
    # rng_start, rng_end = id_ranges[f"{post_region}-{post_cell}"]
    # post_ids = np.arange(rng_start, rng_end+1)
    # if sub_byte:
    #     post_ids = post_ids[tag_mask(post_ids, sub_byte, tag_dict)]
    # if post_ids.size == 0:
    #     dummy = np.linspace(0,1,bins+1)
    #     return np.zeros((bins,bins)), dummy, dummy

    # # ── gather all connection pairs ─────────────────────────────
    # pre_dv, post_dv = [], []
    # for pid in post_ids:
       
    #     # pdv = locs_post[pid,1] # dorsal ventral
    #     pdv = locs_post[pid,0] # transversal
        
    #     try:
    #         pre_ids = dset["Con"][post_key][pre_key][str(pid)][:]
    #     except KeyError:
    #         pre_ids = np.empty(0,int)
    #     if pre_ids.size:
           
    #         # pre_dv.append(locs_pre[pre_ids,1])# dorsal ventral
    #         pre_dv.append(locs_pre[pre_ids,0])# transversal
            
    #         post_dv.append(np.full_like(pre_ids, pdv, dtype=float))

    # if not pre_dv:
    #     dummy = np.linspace(0,1,bins+1)
    #     return np.zeros((bins,bins)), dummy, dummy

    # pre_all  = np.concatenate(pre_dv)
    # post_all = np.concatenate(post_dv)
    # H, xe, ye = np.histogram2d(post_all, pre_all, bins=bins,
    #                            range=[[post_all.min(), post_all.max()],
    #                                   [pre_all .min(), pre_all .max()]])
    # return H.T, xe, ye          # rows = y-bins
    
    ########################################################
    ## Convergence END
    ########################################################

    ########################################################
    ## Divergence (use this)
    ########################################################
    pre_start, pre_end = id_ranges[pre_key]

    pre_dv, post_dv = [], []
    for pid in range(pre_start, pre_end + 1):
        prv = locs_pre[pid, 0]  # presyn coordinate (transversal)
        try:
            post_ids = dset["Div"][pre_key][post_key][str(pid)][:]
        except KeyError:
            post_ids = np.empty(0, int)

        # keep only requested postsyn subtype (if PC-a/b/c)
        if sub_byte and post_ids.size:
            mask = tag_mask(post_ids, sub_byte, tag_dict)
            post_ids = post_ids[mask]

        if post_ids.size:
            post_dv.append(locs_post[post_ids, 0])                      # postsyn coords (transversal)
            pre_dv.append(np.full_like(post_ids, prv, dtype=float))     # replicate presyn coord

    if not pre_dv:
        dummy = np.linspace(0,1,bins+1)
        return np.zeros((bins,bins)), dummy, dummy

    pre_all  = np.concatenate(pre_dv)
    post_all = np.concatenate(post_dv)

    H, xe, ye = np.histogram2d(post_all, pre_all, bins=bins,
                               range=[[post_all.min(), post_all.max()],
                                      [pre_all .min(), pre_all .max()]])
    return H.T, xe, ye
    ########################################################
    ## Divergence END
    ########################################################

# ════════════════════════════════════════════════════════════════
def draw_connectivity_matrix(region_dir:Path, h5_path:Path, bins=numBins):

    # 1) CSV lists ---------------------------------------------------------
    inputs = pd.read_csv(region_dir/"CA3_cross_input_names.csv",
                         header=None).iloc[0].dropna().tolist()

    raw_locals = pd.read_csv(region_dir/"CA3_cross_localneuron_names.csv",
                             header=None).iloc[0].dropna().tolist()

    # expand “PC” into three virtual locals
    locals = []
    for c in raw_locals:
        if c == "PC":
            locals.extend(["PC-a", "PC-b", "PC-c"])
        else:
            locals.append(c)

    n_in, n_lo = len(inputs), len(locals)

    # defensive weight-column load
    wt_csv = pd.read_csv(region_dir/"CA3_cross_conn_initial.csv")
    W = wt_csv["Wt"] if "Wt" in wt_csv.columns else wt_csv.iloc[:,10]

    # 2) open HDF5 ---------------------------------------------------------
    with h5py.File(h5_path,"r") as dset:
        locs_tbl = {"EC": dset["Locs"]["EC"][:],
                    "HC": dset["Locs"]["HC"][:]} 

        tag_dict = {int(k): dset["CAregion"][k][()] for k in dset["CAregion"]}

        # ---- build ID-range dict ----------------------------------------
        id_ranges = {}

        # inputs
        for c in inputs:
            pre_reg = "EC" if c in ("MECII-Stellate", "LECII-Stellate") else "DG"
            rng = dset["IDranges"][pre_reg][aliased(c)][()]
            id_ranges[f"{pre_reg}-{c}"] = rng
            id_ranges[f"{pre_reg}-{aliased(c)}"] = rng  # alias form

        # locals ─ base PC range reused for a/b/c
        for c in raw_locals:
            rng = dset["IDranges"]["CA3"][aliased(c)][()]
            id_ranges[f"CA3-{c}"] = rng
            id_ranges[f"CA3-{aliased(c)}"] = rng
            if c == "PC":
                for sub in ("PC-a","PC-b","PC-c"):
                    id_ranges[f"CA3-{sub}"] = rng

        # ---- one-dim histograms -----------------------------------------
        distr_in, distr_lo = {}, {}
        for c in inputs:
            pre_reg = "EC" if c in ("MECII-Stellate", "LECII-Stellate") else "DG"
            start,end = id_ranges[f"{pre_reg}-{c}"]
            ysrc = "EC" if pre_reg=="EC" else "HC"
            
            y = locs_tbl[ysrc][start:end+1,1] ## dorsal ventral
            # y = locs_tbl[ysrc][start:end+1,0] ## transversal
            
            ye = np.linspace(y.min(), y.max(), 10)
            cnt,_ = np.histogram(y, bins=ye)
            distr_in[c] = (0.5*(ye[1:]+ye[:-1]), cnt, ye)

        for c in locals:
            start,end = id_ranges[f"CA3-{c}"]
            if c.startswith("PC-"):
                sub_byte = c.split('-',1)[1].encode()
                ids = np.arange(start,end+1)
                mask = tag_mask(ids, sub_byte, tag_dict)
                
                y = locs_tbl["HC"][ids[mask],1] # dorsal ventral
               # y = locs_tbl["HC"][ids[mask],0] # transversal
            
            else:
                
                y = locs_tbl["HC"][start:end+1,1] # dorsal ventral
                #y = locs_tbl["HC"][start:end+1,1] # transversal
            
            ye = np.linspace(y.min(), y.max(), 10) if y.size else np.linspace(0,1,10)
            cnt,_ = np.histogram(y, bins=ye) if y.size else (np.zeros(9,int), None)
            distr_lo[c] = (0.5*(ye[1:]+ye[:-1]), cnt, ye)

        # ---- DV→DV cache -------------------------------------------------
        dv_cache = {}
        for pre in inputs:
            pre_reg = "EC" if pre in ("MECII-Stellate","LECII-Stellate") else "DG"
            for post in locals:
                dv_cache[(pre,post)] = dv_connectivity(
                    pre, pre_reg, post, "CA3",
                    dset, locs_tbl, id_ranges, tag_dict, bins)
                
        # ---- global log range (shared across all subplots) ----
        all_pos = []
        for (pre, post), (data, _, _) in dv_cache.items():
            pos = data[data > 0]
            if pos.size:
                all_pos.append(pos)

        if all_pos:
            POS_ALL = np.concatenate(all_pos)
            LOG_MIN = 1.0#max(POS_ALL.min(), 1e-6)  # floor to avoid 0 in LogNorm
            LOG_MAX = POS_ALL.max()
        else:
            LOG_MIN, LOG_MAX = 1e-6, 1.0        # fallback if everything is zero

    # 3) draw --------------------------------------------------------------
    fig, axes = plt.subplots(n_in+1, n_lo+1,
                             figsize=(3*(n_lo+1), 3*(n_in+1)))

    for i in range(n_in+1):
        for j in range(n_lo+1):
            ax = axes[i,j]; ax.set_xticks([]); ax.set_yticks([])

            if i==0 and j==0:
                ax.axis("off"); continue

            # first column : input histograms
            if j==0 and i>0:
                cen,cnt,ye = distr_in[inputs[i-1]]
                ax.barh(cen,cnt, height=np.diff(ye)[0],
                        color='C0', edgecolor='black')
                ax.invert_xaxis()
                ax.set_ylim(ye[0], ye[-1])
                ax.set_ylabel(inputs[i-1], rotation='vertical',
                              fontsize=text_size)
                continue

            # first row : local histograms
            if i==0 and j>0:
                cen,cnt,ye = distr_lo[locals[j-1]]
                ax.bar(cen,cnt, width=np.diff(ye)[0],
                       color='C0', edgecolor='black')
                ax.set_xlim(ye[0], ye[-1])
                ax.set_title(locals[j-1], fontsize=text_size)
                continue

            # inner panels -------------------------------------------------
            pre, post = inputs[i-1], locals[j-1]

            # map PC-a/b/c back to single “PC” column for weight lookup
            post_for_w = "PC" if post.startswith("PC-") else post
            col_idx    = raw_locals.index(post_for_w)
            w_idx      = (i-1)*len(raw_locals) + col_idx
            if w_idx < len(W) and W.iloc[w_idx] == 0:
                ax.axis("off"); continue

            data, xe, ye = dv_cache[(pre,post)]
            if DO_BLUR and EDGE_BINS>0:
                blur = gaussian_filter(data, sigma=SIGMA, mode='reflect')
                data[:EDGE_BINS,:]   = blur[:EDGE_BINS,:]   * ATTEN
                data[-EDGE_BINS:,:]  = blur[-EDGE_BINS:,:]  * ATTEN
                data[:,:EDGE_BINS]   = blur[:,:EDGE_BINS]   * ATTEN
                data[:,-EDGE_BINS:]  = blur[:,-EDGE_BINS:]  * ATTEN

            masked = np.ma.masked_where(data==0, data)
            cmap   = plt.cm.binary.copy(); cmap.set_bad('white')
            im = ax.imshow(masked, origin='lower', aspect='auto',
                           extent=[xe[0], xe[-1], ye[0], ye[-1]],
                           cmap=cmap, 
                           vmin=0, vmax=data.max() # each plot has its linear range
                           #norm=LogNorm(vmin=LOG_MIN, vmax=LOG_MAX)
                           )
            plt.colorbar(im, ax=ax, orientation='vertical',
                         fraction=0.046, pad=0.02)

    plt.tight_layout(); plt.show()

# ════════════════════════════════════════════════════════════════
if __name__ == "__main__":
    here = Path(__file__).resolve().parent
    draw_connectivity_matrix(
        region_dir = here,
        # h5_path=here.parent.parent/"connectivity"/"data_convergence_scale10_EC3_ECINfullscale.h5"
        h5_path=here.parent.parent/"connectivity"/"data_divergence_scale10_update.h5"
    )
