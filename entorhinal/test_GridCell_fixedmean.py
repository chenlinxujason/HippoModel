# -*- coding: utf-8 -*-
"""
Created on Thu Mar 21 08:30:37 2024

@author: Chenlin Xu (Jason)
"""

# Testing ECcell_class_v5 to make sure it is generating spikes correctly
import numpy as np
import pylab as plt
from GridCell import GridCell
from RatMovement import RatMovement
import pickle
from scipy.interpolate import interp1d
import struct
import h5py
from os.path import join

#############
# Load data #
#############
with open("gridMapCoefficients.pickle", "rb") as f:
	gridMapCoeffs = pickle.load(f, encoding="latin1")

with open("gridCellTopography.pickle", "rb") as f:
	gridMapTopography = pickle.load(f, encoding="latin1")

# load pickle file, old
#with open("EC_locs_112000.pickle", "rb") as f:
# 	EC_locs = pickle.load(f, encoding="latin1")
    
#ys = np.array(list(EC_locs.values()))[:, 1] # dorsal-ventral location of MEC

## load updated connectivity file  
import os
#fname_con = os.path.expanduser("~/CARLsim/projects/largescalemodel/connectivity/CA1EC_scale2_DGMC_scale5_data_divergence_scale10.h5")
#fname_con = os.path.expanduser("~/CARLsim/projects/largescalemodel/connectivity/CA1_ECscale2_data_divergence_scale500.h5")
fname_con = os.path.expanduser("~/CARLsim/projects/largescalemodel/connectivity/CA1_ECscale2_data_divergence_scale100.h5")

with h5py.File(fname_con, "r") as dset:
    
    locs_HC = dset["Locs"]["EC"][:]  # load all EC positions. Need to use EC instead of HC since EC location determines the properties of grid field
    
    IDrange_EC_MEC = dset["IDranges"]["EC"]["MEC"][:] # select MEC layer II location - 66000, 2 and half days
    #IDrange_EC_MEC = dset["IDranges"]["EC"]["MEC3"][:] # select MEC layer III location - 128000, 5 and half days
    mec_start, mec_end = int(IDrange_EC_MEC[0]), int(IDrange_EC_MEC[1])
    locs_MEC = locs_HC[mec_start:mec_end+1, :]  # Only MEC cells
    
    ys = locs_MEC[:, 1]  # correct, dorsal-ventral axis for MEC
    # ys = locs_HC[:, 1]  # also ok, this is dorsal-ventral axis for MEC+LEC


#########################
# Simulate rat movement #
#########################
## 20mins, 80x80cm, cv(min) = 0.6311, seed = 18275

seed = 1760 # 1760, cv=0.4593(60x60cm,20mins); 185903, cv=0.5996 (80x80cm, 20mins); 
tstop = 1200000 # ms 1200000 = 20mins; 900000 = 15mins
tres = 1 # ms
sres = 2.0 # cm; 2.0
xlim = 60.0 # cm # 80; can make xlim and ylim smaller (60cm), so that we can have more evenly distributed grid field
ylim = 60.0 # cm # 80; can make xlim and ylim smaller (60cm), so that we can have more evenly distributed grid field
## find best one for 80cm and 60cm respectively
topspeed = 0.03 # cm/ms
max_interval = 500.0 # ms
print("Creating rat movements")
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
rat.compute_position_density(sres=sres) ## Can also compute coefficient of variation of space
print("Rat movements finished")

## only need this part to generate trajectory
## Can also compute

###############################
# Generate grid cell activity #
###############################
print("Instantiating grid cell activity")
N_MEC = 66000 ## 66000 II; 128000 III
# # neuron index match with dorsal ventral: neuron ID 0,1,2...should be ventral (y<=0.5mm), larger neuron ID should be dorsal (y>=1.5mm)

## mean firing rate has nothing to do with N_MEC!! But it depends on y_max
## ysig(uniform): max=8Hz - mean=2.1Hz, y_max=2.4,60x60cm; firing rate depends on y_max, not N_MEC!)
## y(disable ysig): max=11.7 - mean=2.15Hz, y_max=2.4; probably 11Hz for MEC mean 2.1Hz

firing_rate_max = 7.28 # Hz, 14 Initial guess ; 7.3Hz for avg 2.1Hz at CARLsim
targeted_mean = 2.56 # Hz 2.56Hz for avg 2.2Hz in CARLsim, seems okay as MEC firing range from 1.55-2.55
step_size = 1 # Step size will be equal to the difference between measured and target firing rate
max_iter = 120 # 120 works; 
e_threshold = 0.01 # 1% difference seems fine

## Just swap the number if we want dorsal firing is minimal and ventral firing is maximal
## ! maximal firing rate (the peak firing rate at the grid field’s center) does not affect grid field size or spacing. 

base_rate = 5  # Ventral minimal firing rate (Hz), 5 works; 25 
k = 4;# 4 works; -3
firing_rate_max_vec = base_rate + k * (ys - ys.min())

## 3.25, 5.47
## 7.4 7.6

tau_refractory = 35 # ms
EC_locs = np.linspace(min(ys), max(ys), N_MEC)
freqs = []
MECCells = []
input_type_list = [gridMapCoeffs['area coeffs'],gridMapCoeffs['dist coeffs']]
for ID in range(N_MEC):
    location = (0, EC_locs[ID])

    # Instantiate class
    MECCells.append(GridCell(
        ID, 
        location, 
        tau_refractory, 
        gridMapCoeffs['area coeffs'],
        gridMapCoeffs['dist coeffs']
    ))

    # Create grid field
    MECCells[-1].make_gridmap_topographic(rat.position, gridMapTopography)

    # Calculate firing rate based on position and grid field
    MECCells[-1].calc_firing_rate(rat.position, firing_rate_max)# fixed firing rate
    #MECCells[-1].calc_firing_rate(rat.position, firing_rate_max_vec[ID])# varied firing rate
    
    ## Adaptive tuning of firing_rate_max
    #print("ID:", ID)
    
    #this_iter = 0
    #while True:
        # # Compute firing rate
     #   MECCells[-1].calc_firing_rate(rat.position, firing_rate_max)
     #   avg_firing_rate = MECCells[-1].firing_rates.mean() # mean firing rate
     #   diff = avg_firing_rate - targeted_mean
        
        ##### Comment out start #####
        ## Compute firing rate based on actual Poisson spikes train that consider refractory period
        # MECCells[-1].calc_firing_rate(rat.position, firing_rate_max)
        # MECCells[-1].hetero_poisson(tstop, tres)  # Generate spike times
        # avg_firing_rate2 = len(MECCells[-1].spike_times) / (tstop / 1000) # actual firing rate considering refractory period
        # diff = avg_firing_rate2 - targeted_mean
        # print("\tFiring_rate_mean:", avg_firing_rate)
        # print("\tMean spikes:", avg_firing_rate2, "\n")
        ##### Comment out END #####

        # # Compute relative error
      #  e = diff / targeted_mean
        
      #  if abs(e) < e_threshold:
      #      break
            
        # # Step based on difference
      #  firing_rate_max -= step_size * diff
        
      #  this_iter += 1
      #  if this_iter > max_iter:
            #print(f"Warning: Cell {ID} did not converge (rate={avg_firing_rate:.2f}Hz), using firing_rate_max={firing_rate_max:.2f}")
      #      break

    #print("\tFinal", avg_firing_rate, avg_firing_rate2, firing_rate_max)
    ## can remove if we only want spike trains, but we need this if we want to do some analysis
    #freqs.append(MECCells[-1].firing_rates) # can remove if we only want spike trains

    # # Generate spike times
    MECCells[-1].hetero_poisson(tstop, tres) ## comment out this if we generate possion for each cell
    
    del MECCells[-1].firing_rates  # free memory

# MECCells is a list of grid cells
# MECCell[0] is a grid cell
# MECCell[0].ID is the grid cell ID
# MECCell[0].spike_times is a list of spike times based on the grid field and rat position

print("Grid cells finished")

##################################################
# Bin spiking activity and calculate firing rate #
##################################################
tres_grid = 1000.0
spikeBin = np.zeros((N_MEC, int(tstop / tres_grid)))
for ii in range(N_MEC):
    for spike in MECCells[ii].spike_times:
        if spike < tstop:
            spikeBin[ii][int(spike/tres_grid)] += 1

################################################################################
# Create a spike_map that contains where the "animal" was when that particular #
# neuron fired                                                                 #
################################################################################
spike_maps = {}
for ii in range(len(MECCells)):
    spike_maps[ii] = np.zeros((int(ylim/sres), int(xlim/sres)))
    spikes = np.array(list(MECCells[ii].spike_times))

    time_idx = (spikes/tres).astype(int)
    x_ind = (rat.position['x'][time_idx] / sres).astype(int)
    y_ind = (rat.position['y'][time_idx] / sres).astype(int)
    for idx in zip(y_ind,x_ind):
        spike_maps[ii][idx] += 1

#############################################################
# Create a map of where the "animal" had been over all time #
#############################################################
## Divide spike_map by time_map to calculate firing probability
time_map = rat.position_density.copy()

## Prevent division by zero
time_map[time_map == 0] = 1

#############################################################
# Plot data #
#############################################################
# Plot rat positions
#fig_trajectory = rat.plot_trajectory()



#############################################################
## save data 
#############################################################
N_MEC_str = str(N_MEC)
tstop_str = str(tstop)
fr_str = str(firing_rate_max)

base_str = str(base_rate)
k_str = str(k)

## save trajectory
#trajectory_png_name = 'trajectory_MEC_' + N_MEC_str + 'cells_' + tstop_str + 'sec(max='+ fr_str + 'Hz,ymax=2.4)_SimData.png'
#trajectory_eps_name = 'trajectory_MEC_' + N_MEC_str + 'cells_' + tstop_str + 'sec(max='+ fr_str + 'Hz,ymax=2.4)_SimData.eps'
#fig_trajectory.savefig(trajectory_png_name, format='png', dpi=800)
#fig_trajectory.savefig(trajectory_eps_name, format='eps')

# Extract 'spike_times' from each dictionary
spike_times_list = [cell.spike_times for cell in MECCells]

# Lars advice (f.write - write down the data file)
tstop_str = str(tstop/1000)
N_MEC_str = str(N_MEC)


file_name = 'MEC_' + N_MEC_str + 'cells_' + tstop_str + 'sec(max='+ fr_str + 'Hz,scale100_Model.dat'


#with open('MEC_66000cells_10sec.dat','wb') as f: # 'wb' save data; 'rb' load data
with open(file_name ,'wb') as f: # 'wb' save data; 'rb' load data
    
# Write header using 'struct.pack' function that convert Python data to C-style binary file
    f.write(struct.pack('if',0,0.0)) # Arbitrary int32 and float values, set them to 0; 

# Write 3D neuron grid info. For simiplicity, we set it (Total number of Neurons,1,1)
    numNeurons = len(spike_times_list)
    f.write(struct.pack('iii', numNeurons, 1, 1))

# Write <time, neuron_id> pairs
#    for neuron_id, spike_times in enumerate(spike_times_list, start=1): # 1-based indexing, wrong! (only works when N=6)
    for neuron_id, spike_times in enumerate(spike_times_list):  # 0-based indexing(Python default), correct! (div) 
       for time in spike_times:
            f.write(struct.pack('ii', int(time), neuron_id))
            
            

#############################################################
## Plot rate maps
#############################################################

# fig_rate_maps = []
# x_plot = np.linspace(0, rat.xlim, rat.position_density.shape[1] + 1)
# y_plot = np.linspace(0, rat.ylim, rat.position_density.shape[0] + 1)
# for ID in spike_maps:
#     rate_map = spike_maps[ID] / time_map
#     vmax = 0.25 * rate_map.max()
#     fig_rate_maps.append(plt.figure())
#     ax = plt.pcolormesh(x_plot, y_plot, rate_map, vmax=vmax)
#     ax.axes.set_aspect("equal")
#     _=plt.xlabel("x-position (cm)")
#     _=plt.ylabel("y-position (cm)")

# # Plot firing rates and spike times
# fig_firing_rates = plt.figure()
# for ii in range(N_MEC):
#     _=plt.plot(
#         rat.position["time"], 
#         MECCells[ii].firing_rates / firing_rate_max + ii,
#         color="C{}".format(ii)
#     )

# # Plot raster activity
# for ii in range(N_MEC):
#     spike_times = []
#     cell_IDs = []
#     for spike in MECCells[ii].spike_times:
#         spike_times.append(spike)
#         cell_IDs.append(MECCells[ii].ID + 0.5)
    
#     _=plt.scatter(spike_times, cell_IDs, 0.5, color="C{}".format(ii))

# _=plt.xlim(0, 10000)
# _=plt.xlabel("Time (ms)")
# _=plt.ylabel("Cell ID")
# plt.show()


