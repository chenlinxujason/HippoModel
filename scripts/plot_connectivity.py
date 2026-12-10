# Plot connectivity and positions
import matplotlib
import matplotlib.pyplot as plt
import h5py
from os.path import join
import numpy as np
import matplotlib.colors as colors

from matplotlib.colors import LogNorm

# ----------------- Helper function -----------------
def plot_cells(ax, x, y, marker_size, alpha, color, label):
    ax.scatter(x, y, marker_size, color=color, alpha=alpha, label=label)
    ax.set_xlabel("Transverse Position (mm)")
    ax.set_ylabel("Septo-Temporal Position (mm)")
    ax.axis("equal")
    ax.legend()
    
    
def compute_bin_sizes(N, bin_size):
    """
    Given total N neurons and a bin size, returns an array `counts`
    of length num_bins, where counts[i] = number of neurons in bin i.
    """
    num_bins = int(np.ceil(N / bin_size))
    return np.array([
        min(bin_size, N - i*bin_size)
        for i in range(num_bins)
    ])


def normalize_binned(binned_conn, N_pre, N_post, bin_size_pre, bin_size_post):
    """
    Normalize raw counts by (# presynaptic in each pre-bin) * (# postsynaptic in each post-bin).
    Returns a float array of the same shape.
    """
    pre_counts  = compute_bin_sizes(N_pre,  bin_size_pre)
    post_counts = compute_bin_sizes(N_post, bin_size_post)
    
    # Broadcast divide: each cell [i,j] /= (pre_counts[i] * post_counts[j])
    return binned_conn.astype(float) / (pre_counts[:, None] * post_counts[None, :])


# ----------------- Define data location -----------------
#matplotlib.use("TkAgg") # comment out this, and open Tools → Preferences → IPython Console → Graphics and set Backend to Inline.
np.random.seed(821)#318

# Specify directories and file names for connectivity/positions
dir_con = "../connectivity/"
# fname_con = "data_dev_resave_v2.h5"# divergence-resave
fname_con = "CA1_ECscale2_data_divergence_scale10_fixed.h5"# divergence

# fname_con = "data_convergence_scale10_EC3_ECINfullscale.h5"# convengence

# Specify presynaptic and postsynaptic cells of interest
pre_reg = "DG"  # "DG", "EC"
pre_cell = "GC" # "BC", "MEC","MEC3"
pre_name = pre_reg + "-" + pre_cell


post_reg = "DG"  # "DG"
post_cell = "BCCCK"  # "GC" Bistratified, Trilaminar, Neurogliaform
post_name = post_reg + "-" + post_cell

connection_map_dv = []

# Load positions and ID ranges
with h5py.File(join(dir_con, fname_con), "r") as dset:
    # Load locs & IDranges as before
    locs_pre = dset["Locs"]["EC"][:] if pre_reg == "EC" else dset["Locs"]["HC"][:]
    # locs_pre = dset["Locs"]["HC"][:] 
    locs_post = dset["Locs"]["HC"][:]     
    locs = locs_pre
   
    IDranges = {}
    IDranges[pre_name] = dset["IDranges"][pre_reg][pre_cell][()]
    IDranges[post_name] = dset["IDranges"][post_reg][post_cell][()]
    
    post_start, post_end = dset["IDranges"][post_reg][post_cell][()]
    pre_start, pre_end = dset["IDranges"][pre_reg][pre_cell][()]    
    
    # 1) Specify postsynaptic ID of interest to plot convergence
    
    
    ########################################################
    ## Convergence plot
    ########################################################
    # post_ID = np.random.randint(IDranges[post_name][0], IDranges[post_name][1])
    # pre_IDs = dset["Con"][post_name][pre_name][str(post_ID)][:] ## convergence
    # # 2) Build connectivity_map_dv for dorsal ventral position
    # for pid in range(post_start, post_end + 1):
    #     ## get the dorsal–ventral coord of the **postsynaptic cell
    #     post_dv = locs_post[pid, 1] # 0 is transversal

    #     # fetch **presynaptic IDs (or empty if none)
    #     try:
    #         pre_IDs = dset["Con"][post_name][pre_name][str(pid)][:] ## convergence
    #     except KeyError:
    #         pre_IDs = np.array([], dtype=int)

    #     ## now map those **presynaptic IDs to their dorsal–ventral coords
    #     pre_dv = locs_pre[pre_IDs, 1] if pre_IDs.size > 0 else np.array([], dtype=float) # 0 is transversal
      
    # # append the tuple
    # connection_map_dv.append((pid, post_dv, pre_dv))
    
    ########################################################
    ## Convergence plot END
    ########################################################

    
    ########################################################
    ## Divergence plot
    ########################################################
    pre_ID = np.random.randint(IDranges[pre_name][0], IDranges[pre_name][1])
    post_IDs = dset["Div"][pre_name][post_name][str(pre_ID)][:] ## divergence
    # 2) Build connectivity_map_dv for dorsal ventral position
    for pid in range(pre_start, pre_end + 1):
        ## get the dorsal–ventral coord of the **presynaptic cell
        pre_dv = locs_pre[pid, 1] # 0 is transversal
        # pre_dv = locs_pre[pid, 0] # 0 is transversal

        # fetch postsynaptic IDs (or empty if none)
        try:
            post_ids = dset["Div"][pre_name][post_name][str(pid)][:] ## divergence
        except KeyError:
            post_ids = np.array([], dtype=int)

        ## now map those **postsynaptic IDs to their dorsal–ventral coords
        post_dv = locs_post[post_ids, 1] if post_ids.size > 0 else np.array([], dtype=float) # 0 is transversal
       
        ## append the tuple
        connection_map_dv.append((pid, pre_dv, post_dv))
     ########################################################
     ## Divergence plot END
     ######################################################## 
        
    
# 1) Gather all connection pairs into flat arrays
pre_dv_list  = []
post_dv_list = []

########################################################
## Convergence plot
########################################################
# for post_ID, post_dv, pre_dv in connection_map_dv:
#     if pre_dv.size == 0:
#         continue
#     pre_dv_list .append(pre_dv)
#     post_dv_list.append(np.full_like(pre_dv, post_dv))    
    
# pre_dv_all  = np.concatenate(pre_dv_list)
# post_dv_all = np.concatenate(post_dv_list)
########################################################
## Convergence plot END
########################################################


########################################################
## Divergence plot
########################################################
for pid, pre_dv, post_dv in connection_map_dv:
    if post_dv.size == 0:
        continue
    pre_dv_list .append(np.full_like(post_dv, pre_dv))
    post_dv_list.append(post_dv)   
########################################################
## Divergence plot END
########################################################    

    
pre_dv_all  = np.concatenate(pre_dv_list)
post_dv_all = np.concatenate(post_dv_list)

# 2) 2D histogram: x=post, y=pre
nbins = 300 # 30
heatmap, xedges, yedges = np.histogram2d(
    
    ## correct
    post_dv_all,  # now postsyn on x
    pre_dv_all,   # presyn on y

    
    bins=nbins,
    range=[
      [post_dv_all.min(),  post_dv_all.max()],
      [pre_dv_all.min(),   pre_dv_all.max()]
    ]
)

# 3) Plot heatmap.T so that shape matches (y_len, x_len)
fig, ax = plt.subplots(figsize=(8, 6))
# im = ax.imshow(
#     heatmap.T,
#     origin='lower',
#     aspect='auto',
#     extent=[xedges[0], xedges[-1], yedges[0], yedges[-1]],
#     cmap='jet',
#     norm=LogNorm(vmin=1, vmax=heatmap.max())
# )
# cbar = plt.colorbar(im, ax=ax)
# cbar.set_label('Connection Count (log scale)')
cmap = plt.cm.binary.copy()
cmap.set_bad(color='white')  



im_lin = ax.imshow(
    # heatmap.T, ## transpose T, correct
    heatmap, ## no transpose, only for LEC-PC
    origin='lower',
    aspect='auto',
    extent=[xedges[0], xedges[-1], yedges[0], yedges[-1]],
    
    # cmap=cmap, # black or white
    cmap='viridis',# jet or viridis
    vmin=0,
    vmax=heatmap.max()
)
cbar = plt.colorbar(im_lin, ax=ax)
cbar.set_label('Connection Count')

ax.set_xlabel('Postsynaptic Dorsal–Ventral Position (mm)')
ax.set_ylabel('Presynaptic Dorsal–Ventral Position (mm)')
ax.set_title(f'Connectivity Density (DV): {pre_name} → {post_name}', fontsize=12)
plt.tight_layout()
plt.show()


# ----------------- Figure 2: Single Connectivity Scatter -----------------
fig2, ax2 = plt.subplots(figsize=(6, 6))

########################################################
## Convergence Plot ##
# ########################################################
# plot_cells(ax2, locs_pre[pre_IDs, 0], locs_pre[pre_IDs, 1], 1, 0.5, "blue", pre_name)
# plot_cells(ax2, [locs_post[post_ID, 0]], [locs_post[post_ID, 1]], 5, 1, "red", f"{post_name} {post_ID}")
# ax2.set_title(f'Connectivity Scatter: {pre_name} → {post_name}\n(Note: Blue for presynaptic, Red for selected postsynaptic)', fontsize=12)
########################################################
## Convergence Plot END ##
########################################################

########################################################
## Divergence Plot ##
########################################################
plot_cells(ax2, locs_post[post_IDs, 0], locs_post[post_IDs, 1], 1, 0.5, "blue", post_name)
plot_cells(ax2, [locs_pre[pre_ID, 0]], [locs_pre[pre_ID, 1]], 5, 1, "red", f"{pre_name} {pre_ID}")
ax2.set_title(f'Connectivity Scatter: {post_name} → {pre_name}\n(Note: Blue for postsynaptic, Red for selected presynaptic)', fontsize=12)
########################################################
## Divergence Plot END ##
########################################################

plt.show()

# ----------------- Figure 3: Combined Connectivity and Positions -----------------
celltype = pre_name  # Example label for presynaptic neuron type
IDstart, IDstop = IDranges[pre_name]
x_full = locs_pre[IDstart:IDstop + 1, 0] # transversal
y_full = locs_pre[IDstart:IDstop + 1, 1] # dorsal ventral

fig3, ax3 = plt.subplots(figsize=(10, 6))
# Plot all positions of presynaptic neurons in the background (low opacity)
ax3.scatter(x_full, y_full, s=0.5, color="gray", alpha=0.1, label=f'{celltype} General Position')
# Overlay connected presynaptic neurons and the selected postsynaptic neuron

########################################################
## Convergence Plot ##
########################################################
# plot_cells(ax3, locs_pre[pre_IDs, 0], locs_pre[pre_IDs, 1], 1, 0.5, "blue", f'{pre_name} to {post_name}')
# plot_cells(ax3, [locs_post[post_ID, 0]], [locs_post[post_ID, 1]], 5, 1, "red", f"{post_name} {post_ID}")
########################################################
## Convergence Plot END ##
########################################################

########################################################
## Divergence Plot ##
########################################################
plot_cells(ax3, locs_post[post_IDs, 0], locs_post[post_IDs, 1], 1, 0.5, "blue", f'{pre_name} to {post_name}')
plot_cells(ax3, [locs_pre[pre_ID, 0]], [locs_pre[pre_ID, 1]], 5, 1, "red", f"{pre_name} {pre_ID}")
########################################################
## Divergence Plot END ##
########################################################


ax3.set_title(f'Connectivity & Positions: {pre_name} → {post_name}\n(Note: Blue dots are connected presynaptic neurons)', fontsize=12)
ax3.set_xlabel("Transverse Position (mm)")
ax3.set_ylabel("Septo-Temporal Position (mm)")
ax3.axis("equal")
ax3.legend()
plt.show()



# ----------------- Figure 4: Density of Presynaptic Connections -----------------
########################################################
## Convergence Plot ##
########################################################
# x = locs_pre[pre_IDs, 0]
# y = locs_pre[pre_IDs, 1]
# x_min = np.min(x_full)
# x_max = np.max(x_full)
# y_min = np.min(y_full)
# y_max = np.max(y_full)
# bin_size = 0.15  # adjust bin size as needed
# num_bins_x = int(np.ceil((x_max - x_min) / bin_size))
# num_bins_y = int(np.ceil((y_max - y_min) / bin_size))
# histogram, x_edges, y_edges = np.histogram2d(locs_pre[pre_IDs, 0], y, 
#                                                 bins=[num_bins_x, num_bins_y], 
#                                                 range=[[x_min, x_max], [y_min, y_max]])

########################################################
## Convergence Plot END ##
########################################################


########################################################
## Divergence Plot ##
########################################################
x = locs_post[post_IDs, 0]
y = locs_post[post_IDs, 1]
x_min = np.min(x_full)
post_x_full = locs_post[post_start:post_end + 1, 0]
post_y_full = locs_post[post_start:post_end + 1, 1]
x_min = np.min(post_x_full)
x_max = np.max(post_x_full)
y_min = np.min(post_y_full)
y_max = np.max(post_y_full)
bin_size = 0.15  # adjust bin size as needed
num_bins_x = int(np.ceil((x_max - x_min) / bin_size))
num_bins_y = int(np.ceil((y_max - y_min) / bin_size))
histogram, x_edges, y_edges = np.histogram2d(locs_post[post_IDs, 0], y,
                                              bins=[num_bins_x, num_bins_y],
                                              range=[[x_min, x_max], [y_min, y_max]])
########################################################
## Divergence Plot END ##
########################################################

fig4 = plt.figure(figsize=(10, 8))
plt.imshow(histogram.T, origin='lower', extent=[x_min, x_max, y_min, y_max], aspect='equal', cmap='viridis')
cb4 = plt.colorbar(label='Number of Connections')
plt.xlabel('Transverse Position (mm)')
plt.ylabel('Septo-Temporal Position (mm)')
plt.title(f'Density of Presynaptic Connections: {pre_name} → {post_name}\n(Note: Heatmap of connection density)', fontsize=12)
plt.show()

# ----------------- Figure 4b: DV distribution of connections -----------------
post_bin_centres = 0.5 * (xedges[:-1] + xedges[1:])  # DV for PCs
conn_per_post_bin = heatmap.sum(axis=1)              # sum over presyn

fig_conn_post, ax_conn_post = plt.subplots(figsize=(10, 3))
bar_w = np.diff(xedges)[0]

ax_conn_post.bar(post_bin_centres, conn_per_post_bin, width=bar_w,
                 edgecolor='black', color='C2')
ax_conn_post.set_xlim(xedges[0], xedges[-1])
ax_conn_post.set_xlabel('Postsynaptic DV (mm)')
ax_conn_post.set_ylabel('Connection count')
ax_conn_post.set_title(f'Global DV distribution of {pre_name} → {post_name} connections')

plt.tight_layout()
plt.show()

# ----------------- Figure 5: Full DV-distribution of presynaptic population -----------------
#
#  • we plot the entire y_full array (all presynaptic neurons of that type)
#  • a thin Gaussian filter makes the curve look smooth
#
from scipy.ndimage import gaussian_filter1d           # <- add once at the top

fig5, ax5 = plt.subplots(figsize=(10, 3))

# plain histogram → smooth counts
BIN_CENTRES = 0.5 * (y_edges[1:] + y_edges[:-1])
raw_counts, _ = np.histogram(y_full, bins=y_edges)
smooth_counts = gaussian_filter1d(raw_counts.astype(float), sigma=2)

ax5.plot(BIN_CENTRES, smooth_counts, lw=2)
ax5.set_xlim(y_edges[0], y_edges[-1])
ax5.set_xlabel('Dorsal–Ventral Position (mm)')
ax5.set_ylabel('Neuron count')
ax5.set_title(f'DV distribution of all {pre_name} neurons', fontsize=12)

plt.tight_layout()
plt.show()


# ----------------- Figure 6: 2-D spatial density of the presynaptic population -----------------
#
#  identical to your old “Figure 6” (x = transverse, y = DV) — linear scale
#
NX = NY = 30                                          # adjust if you like
xedges_full = np.linspace(x_full.min(), x_full.max(), NX + 1)
yedges_full = np.linspace(y_full.min(), y_full.max(), NY + 1)

heatmap_full, _, _ = np.histogram2d(
    x_full, y_full, bins=[xedges_full, yedges_full]
)

fig6, ax6 = plt.subplots(figsize=(8, 6))



im6 = ax6.imshow(
    heatmap_full.T,
    origin='lower',
    aspect='equal',
    extent=[xedges_full[0], xedges_full[-1],
            yedges_full[0], yedges_full[-1]],
    cmap='jet',#'jet'
    vmin=0,
    vmax=heatmap_full.max()
)
cbar6 = plt.colorbar(im6, ax=ax6)
cbar6.set_label('Number of neurons')

ax6.set_xlabel('Transverse Position (mm)')
ax6.set_ylabel('Dorsal–Ventral Position (mm)')
ax6.set_title(f'Spatial density of all {pre_name} neurons', fontsize=12)

plt.tight_layout()
plt.show()



# ================= Figure 7  – DV-only (“stripe”) density  =================
#
# Idea:  collapse the transverse (x) direction so that the map shows
#        only how neuron density varies along dorsal-ventral (y).  
#        Each y-bin is replicated across the full x-extent → horizontal stripes.

# (re-use NY and yedges_full that were just defined for Figure 6)

# 1) count neurons per y-bin
y_bin_counts, _ = np.histogram(y_full, bins=yedges_full)          # shape = (NY,)
# 2) convert to a 2-D “stripe map” by tiling along x
stripe_map = np.tile(y_bin_counts[:, None], (1, NX))              # (NY, NX)

fig7, ax7 = plt.subplots(figsize=(8, 6))
im7 = ax7.imshow(
    stripe_map,
    origin='lower',
    aspect='equal',
    extent=[xedges_full[0], xedges_full[-1],
            yedges_full[0], yedges_full[-1]],
    cmap='jet',
    vmin=0,
    vmax=stripe_map.max()
)
cbar7 = plt.colorbar(im7, ax=ax7)
cbar7.set_label('Number of neurons (collapsed-x)')

ax7.set_xlabel('Transverse Position (mm)')
ax7.set_ylabel('Dorsal–Ventral Position (mm)')
ax7.set_title(f'DV-only density of {pre_name} population (horizontal stripes)',
              fontsize=12)
plt.tight_layout()
plt.show()


# =============== Figure 8 & 9  – DV histograms of the number of neurons of pre & post ===============
#
# We use simple bar histograms (no smoothing) so you can directly see the
# raw distribution difference between the two populations.

# ------- Figure 8  (pre-synaptic) ------------------------------------------
fig8, ax8 = plt.subplots(figsize=(10, 3))

NBIN_DV = 30
pre_hist, pre_edges = np.histogram(y_full, bins=NBIN_DV)
pre_centres = 0.5 * (pre_edges[:-1] + pre_edges[1:])
bar_w = np.diff(pre_edges)[0]

ax8.bar(pre_centres, pre_hist, width=bar_w, color='C0', edgecolor='black')
ax8.set_xlim(pre_edges[0], pre_edges[-1])
ax8.set_xlabel('Dorsal–Ventral Position (mm)')
ax8.set_ylabel('Pre neuron count')
ax8.set_title(f'{pre_name}: DV distribution (histogram)',
              fontsize=12)
plt.tight_layout()
plt.show()

# ------- Figure 9  (post-synaptic) -----------------------------------------
post_start, post_end = IDranges[post_name]
y_post_full = locs_post[post_start:post_end + 1, 1]

post_hist, post_edges = np.histogram(y_post_full, bins=NBIN_DV)
post_centres = 0.5 * (post_edges[:-1] + post_edges[1:])

fig9, ax9 = plt.subplots(figsize=(10, 3))
ax9.bar(post_centres, post_hist, width=bar_w, color='C1', edgecolor='black')
ax9.set_xlim(post_edges[0], post_edges[-1])
ax9.set_xlabel('Dorsal–Ventral Position (mm)')
ax9.set_ylabel('Post neuron count')
ax9.set_title(f'{post_name}: DV distribution (histogram)',
              fontsize=12)
plt.tight_layout()
plt.show()
