# Class for loading and plotting spiking data from a .mat file
# converted using convert_dat_to_mat.m in MATLAB
import matplotlib.pyplot as plt
from scipy.io import loadmat
import numpy as np
import h5py
from os.path import join
from scipy.ndimage import gaussian_filter

import matplotlib as mpl
mpl.rcParams['figure.max_open_warning'] = 40


class SimulationData:
    def __init__(
        self,
        dir_con,
        fname_con,
        tstart,
        tstop
    ):
        self.path_con = join(dir_con, fname_con)
        self.path_spikes = {}

        self.tstart = tstart  # [ms]
        self.tstop = tstop  # [ms]

        self.spikes = {}  # [ms]
        self.IDs = {}
        self.pos_y = {}  # [mm]
        self.pos_x = {}  # [mm]
        self.spike_density = {}  # [mm / ms]

        self.load_positions()

    # Load positions of neurons
    def load_positions(self):
        with h5py.File(self.path_con, "r") as dset:
            self.locs = dset["Locs"]["HC"][:]

    # Load spiking activity
    def load_spikes(self, dir_spikes, fname_spikes):
        # Obtain cell type from file name
        fname_split = fname_spikes.split("_")
        reg = fname_split[1]
        cell = fname_split[2].split(".")[0]
        cell_type = reg + "-" + cell
        print("Loading: {}".format(cell_type))


        # Load data
        self.path_spikes[cell_type] = join(dir_spikes, fname_spikes)
        data = loadmat(self.path_spikes[cell_type])

        # Load ID offset because spike data starts IDs at 0
        ID_offset = self.load_ID_offset(reg, cell)

        # Separate data into spike times and IDs
        self.spikes[cell_type] = data["spike_data"][0]
        self.IDs[cell_type] = data["spike_data"][1] + ID_offset

        # Reference IDs to load locations
        self.pos_y[cell_type] = self.locs[self.IDs[cell_type]][:, 1]
        self.pos_x[cell_type] = self.locs[self.IDs[cell_type]][:, 0]

    # Load the starting ID of a cell type from the connectivity file
    def load_ID_offset(self, reg, cell):
        with h5py.File(self.path_con, "r") as dset:
            ID_ranges = dset["IDranges"][reg][cell][()]
            #self.ID_ranges = dset["IDranges"][reg][cell][()]

        return ID_ranges[0]

    # Represent spiking activity as a spike density
    # Different smoothing can be applied for visualization
    def create_spike_density(self, tres, sres):
        # Specify array dimensions
        twidth = self.tstop - self.tstart
        self.tbin = int(twidth / tres)
        self.sbin = int(10 / sres)

        # Create spike density (matrix of spike counts)
        for cell_type in self.spikes:
            self.spike_density[cell_type] = np.zeros((self.sbin, self.tbin))
            # Only process spikes that occur within time_window
            idx_spikes = np.all([
                self.spikes[cell_type] >= self.tstart,
                self.spikes[cell_type] < self.tstop
            ], axis=0)
            ind_spike = ((self.spikes[cell_type][idx_spikes] - self.tstart) / tres).astype(int)
            ind_pos = (self.pos_y[cell_type][idx_spikes] / sres).astype(int)
            for ii in range(len(ind_spike)):
                self.spike_density[cell_type][ind_pos[ii], ind_spike[ii]] += 1

    # Use gaussian filter to smooth spike density
    def smooth_spike_density(self, sigma_t, sigma_y):
        for cell_type in self.spike_density:
            self.spike_density[cell_type] = gaussian_filter(
                self.spike_density[cell_type],
                (sigma_t, sigma_y),
                mode="constant"
            )

    # Create spike raster figures
    def plot_spike_raster(
        self,
        figsize=(12, 4),
        markersize=0.1,
        alpha=0.5,
        color="k",
    ):
        self.fig_spike_raster = {}
        for cell_type in self.spikes:
            self.fig_spike_raster[cell_type] = plt.figure(figsize=figsize)
            plt.title("Spike Raster: {}".format(cell_type))
            plt.scatter(self.spikes[cell_type], self.pos_y[cell_type], markersize, color=color, alpha=alpha)
            plt.xlim(self.tstart, self.tstop)
            plt.ylim(0, 10)
            plt.xlabel('Time (ms)')
            plt.ylabel('Septo-Temporal Position (mm)')
            
            ## add neuron index plot
            #plt.title("Spike Raster(Neuron index): {}".format(cell_type))
            #plt.scatter(self.spikes[cell_type], self.IDs[cell_type], markersize, color=color, alpha=alpha)
            #plt.xlim(self.tstart, self.tstop)
            #plt.ylim(0, 4000)
            #plt.xlabel('Time (ms)')
            #plt.ylabel('Neuron Index')

    # Create spike density figures
    def plot_spike_density(
        self,
        figsize=(12, 4),
        vmax="mean",
        cmap="binary",
    ):
        y_grid = np.linspace(0, 10, self.sbin + 1)
        t_grid = np.linspace(self.tstart, self.tstop, self.tbin + 1)
        self.fig_spike_density = {}
        for cell_type in self.spike_density:
            self.fig_spike_density[cell_type] = plt.figure(figsize=figsize)
            if vmax == "mean":
                spike_max = self.spike_density[cell_type].mean()
                spike_max += self.spike_density[cell_type].std()
            else:
                spike_max = self.spike_density[cell_type].max()
            plt.title("Spike Density: {}".format(cell_type))
            plt.pcolormesh(t_grid, y_grid, self.spike_density[cell_type], vmax=spike_max, cmap=cmap)
            plt.xlabel('Time (ms)')
            plt.ylabel('Septo-Temporal Position (mm)')

################# update ######################

# Calculate ISI for each neuron
    def calculate_isi(self, cell_type):
        unique_neurons = np.unique(self.IDs[cell_type])
        neuron_isi = {}
       # for neuron in unique_neurons: # plot all neurons
        for neuron in unique_neurons[:5]:  # Limiting to first 5 neurons
            neuron_spikes = self.spikes[cell_type][self.IDs[cell_type] == neuron]
            isi_values = np.diff(neuron_spikes)
        return neuron_isi


    # Calculate firing rate for each neuron
    def calculate_firing_rate(self, cell_type):
        unique_neurons = np.unique(self.IDs[cell_type])
        #unique_neurons = self.IDs[cell_type]
        neuron_firing_rate = {}
        for neuron in unique_neurons: # plot all neurons
        #for neuron in unique_neurons[:1000]:  # Limiting to first 5 neurons
            neuron_spikes = self.spikes[cell_type][self.IDs[cell_type] == neuron]
            
            # Filter the spikes to include only those within the range
            valid_spikes = neuron_spikes[(neuron_spikes >= self.tstart) & (neuron_spikes <= self.tstop)]
            firing_rate = len(valid_spikes) / (self.tstop - self.tstart) * 1000  # in Hz
            #firing_rate = len(neuron_spikes) / (self.tstop - self.tstart) * 1000  # in Hz
            
            neuron_firing_rate[neuron] = firing_rate
        return neuron_firing_rate
     
      # Plot histogram of firing rates
    def plot_firing_rate_histogram(self, cell_type, bins):
        neuron_firing_rates = self.calculate_firing_rate(cell_type)
        rates = list(neuron_firing_rates.values())
        plt.figure()
        plt.hist(rates, bins=bins, edgecolor='black')
        plt.title(f'Firing Rate Histogram: {cell_type}')
        plt.xlabel('Firing Rate (Hz)')
        plt.ylabel('Number of Neurons')
        plt.show()
    
        bin_size = (max(rates) - min(rates)) / bins
        print(f"Bin size: {bin_size} Hz")


     # Seperate data by position (x_pos)
    def segregate_data_by_position(self, cell_type):
        indices_supra = np.where(self.pos_x[cell_type] > 0)[0] # supra, x_pos > 0
        indices_infra = np.where(self.pos_x[cell_type] < 0)[0] # infra, x_pos < 0

        self.spikes['supra-' + cell_type] = self.spikes[cell_type][indices_supra]
        self.spikes['infra-' + cell_type] = self.spikes[cell_type][indices_infra]

        self.IDs['supra-' + cell_type] = self.IDs[cell_type][indices_supra]
        self.IDs['infra-' + cell_type] = self.IDs[cell_type][indices_infra]

        self.pos_y['supra-' + cell_type] = self.pos_y[cell_type][indices_supra]
        self.pos_y['infra-' + cell_type] = self.pos_y[cell_type][indices_infra]

        self.pos_x['supra-' + cell_type] = self.pos_x[cell_type][indices_supra]
        self.pos_x['infra-' + cell_type] = self.pos_x[cell_type][indices_infra]
        
        
     # plot_position_segregated_histogram
     
    def plot_position_segregated_histogram(self, cell_type, bins):
        # Segregate the data by position if not already done
        if 'supra-' + cell_type not in self.spikes or 'infra-' + cell_type not in self.spikes:
            self.segregate_data_by_position(cell_type)

        # Calculate firing rates for supra GC
        supra_rates = list(self.calculate_firing_rate('supra-' + cell_type).values())
        plt.figure()
        plt.hist(supra_rates, bins=bins, edgecolor='black', alpha=0.5, label='Supra GC')
        
        # Calculate firing rates for infra GC
        infra_rates = list(self.calculate_firing_rate('infra-' + cell_type).values())
        plt.hist(infra_rates, bins=bins, edgecolor='black', alpha=0.5, label='Infra GC')
        
        plt.title(f'Firing Rate Histogram for {cell_type}')
        plt.xlabel('Firing Rate (Hz)')
        plt.ylabel('Number of Neurons')
        plt.legend()
        plt.show()

        supra_bin_size = (max(supra_rates) - min(supra_rates)) / bins
        infra_bin_size = (max(infra_rates) - min(infra_rates)) / bins
        print(f"Supra GC Bin size: {supra_bin_size} Hz")
        print(f"Infra GC Bin size: {infra_bin_size} Hz")
        

    
