#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Created on Mon Oct 30 14:50:42 2023

@author: song
"""
from scipy.io import loadmat
import numpy as np
import h5py
from os.path import join
from scipy.ndimage import gaussian_filter

import matplotlib as mpl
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
fname_spikes = ["spk_DG_GC.mat", "spk_DG_BC.mat"]

# Specify directories and file names for connectivity/positions
dir_con = "../connectivity/"
fname_con = "data_network_izhi_scale10_fix.h5"

# Specify start and end times for plotting
tstart = 4000  # [ms] 4000
tstop = 6000  # [ms] 6000
path_con = join(dir_con, fname_con)

with h5py.File(path_con, "r") as dset:
    locs = dset["Locs"]["HC"][:]
    
    fname_split = fname_spikes.split("_")
    reg = fname_split[1]
    cell = fname_split[2].split(".")[0]
    cell_type = reg + "-" + cell
    print("Loading: {}".format(cell_type))


    # Load data
    path_spikes[cell_type] = join(dir_spikes, fname_spikes)
    data = loadmat(path_spikes[cell_type])

    # Load ID offset because spike data starts IDs at 0
    ID_offset = load_ID_offset(reg, cell)

    # Separate data into spike times and IDs
    spikes[cell_type] = data["spike_data"][0]
    IDs[cell_type] = data["spike_data"][1] + ID_offset

    # Reference IDs to load locations
    pos_y[cell_type] = locs[IDs[cell_type]][:, 1]
    pos_x[cell_type] = locs[IDs[cell_type]][:, 0]
    
    with h5py.File(path_con, "r") as dset:
        ID_ranges = dset["IDranges"][reg][cell][()]
        #self.ID_ranges = dset["IDranges"][reg][cell][()]

     #return ID_ranges[0]