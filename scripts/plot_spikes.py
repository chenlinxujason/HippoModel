import matplotlib.pyplot as plt
import matplotlib
from os.path import join
from SimulationData import SimulationData
#from SimulationData import SpikePlot
matplotlib.use("TkAgg")

import matplotlib as mpl
mpl.rcParams['figure.max_open_warning'] = 40

# Set to 1 to save plots, else set to 0
save_flag = 0

# Specify directories and file names for spike data
dir_spikes = "../results/"
#fname_spikes = ["spk_DG_GC.mat", "spk_DG_BC.mat"]
fname_spikes = ["spk_CA3_PC.mat", "spk_CA3_BC.mat"]

# Specify directories and file names for connectivity/positions
dir_con = "../connectivity/"
fname_con = "data_network_izhi_scale10_fix.h5"

# Specify start and end times for plotting
tstart = 9000  # [ms] 4000
tstop = 10000  # [ms] 6000

# Instantiate SimulationData class
spike_plot = SimulationData(
    dir_con,
    fname_con,
    tstart,
    tstop
)

# Load spikes, IDs, and positions
# Creates dictionaries with the following names:
#    spike_plot.spikes: spike times
#    spike_plot.IDs: IDs associated with each spike time
#    spike_plot.pos_y: y-position associated with each spike time
#    spike_plot.pos_x: x-position associated with each spike time
# Spikes are stored in spike_plot.spikes and organized in dictionaries.
# Dictionary keys are the cell names using the following convention:
#    cell_name = reg-cell
#    reg: "DG", "CA3", "CA1"
#    cell: Specific to each hippocampal region, such as "GC", "BC"

for fname in fname_spikes:
    fname_split = fname.split("_")
    reg = fname_split[1]
    cell = fname_split[2].split(".")[0]
    cell_type = reg + "-" + cell # DG-BC
    cell_DGGC = "DG-GC" # DG-GC
    cell_DGBC = "DG-BC" # DG-BC
    cell_CA3PC = "CA3-PC" # CA3-PC
    cell_CA3BC = "CA3-BC" # CA3-BC
    
    cell_plot = cell_CA3PC
    #cell_plot = cell_CA3BC
    #cell_plot = cell_DGGC
    #cell_plot = cell_DGBC
    
    
    spike_plot.load_spikes(dir_spikes, fname)
    
    
    # seperate data
    ##if cell_type == "DG-GC":
    #spike_plot.segregate_data_by_position(cell_GC)
    
    #spike_plot.load_ID_offset(reg,cell)
    

# Filtering exercise
# Use spike_plot.pos_x to identify the relevant indices and use the indices
# to obtain spike times and y-positions for only DG-GCs with a positive
# x-position. These are suprapyramidal granule cells. Repeat the same for
# infrapyramidal granule cells (x-pos < 0).

# Specify bin sizes for density-based plotting
tres = 1  # [ms]
sres = 0.01  # [mm]
num_bins = 20; # 50 bins for histogram; default: 30 bins

# Create spike density (matrix of spike counts)
# Stores spike densities in a dictionary called spike_plot.spike_density.
# Uses the same naming convention as spike_plot.spikes.
spike_plot.create_spike_density(tres, sres)

# Smooth the spike density with a gaussian
sigma_t = 2
sigma_y = 1
spike_plot.smooth_spike_density(sigma_t, sigma_y)

# Create plots
figsize = (12 * 1.2, 1.2 * 4)

# Spike raster
#spike_plot.plot_spike_raster()

# Spike raster - seperate data, only for DG GC
#for c_type in [cell_type, 'supra-' + cell_GC, 'infra-' + cell_GC]:
#    spike_plot.plot_spike_raster()

# Spike density
spike_plot.plot_spike_density()

# Spike density - seperate data
#for c_type in [cell_type, 'supra-' + cell_GC, 'infra-' + cell_GC]:
#    spike_plot.plot_spike_density()

# Plot firing rate histogram
spike_plot.plot_firing_rate_histogram(cell_plot,num_bins)


# Plot firing rate histogram - only for DG GC seperate position
#spike_plot.segregate_data_by_position(cell_plot)
#spike_plot.plot_position_segregated_histogram(cell_plot, num_bins)



## others
#for c_type in [cell_type, 'supra-' + cell_GC, 'infra-' + cell_GC]:
#    spike_plot.plot_firing_rate_histogram(c_type, num_bins)

#spike_plot.calculate_isi(cell_type)

#spike_plot.calculate_firing_rate(cell_type)


## save   
if save_flag:
    for cell_type in spike_plot.fig_spike_raster:
        spike_plot.fig_spike_raster[cell_type].savefig("fig_raster_{}.png".format(cell_type), dpi=600, bbox_inches="tight")
        spike_plot.fig_spike_density[cell_type].savefig("fig_spikedensity_{}.png".format(cell_type), dpi=600, bbox_inches="tight")

plt.show()
