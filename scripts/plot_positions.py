# Plot connectivity and positions
import matplotlib
import matplotlib.pyplot as plt
import h5py
from os.path import join
import numpy as np
matplotlib.use("TkAgg")

# Specify directories and file names for connectivity/positions
dir_con = "../connectivity/"
#fname_con = "data_network_izhi_scale10_fix.h5"
fname_con = "data_networkizhi_scale10_includeAAC+BCCCK.h5"

# Load positions and ID ranges
with h5py.File(join(dir_con, fname_con), "r") as dset:
	locs = {}
	locs["HC"] = dset["Locs"]["HC"][:]
	locs["EC"] = dset["Locs"]["EC"][:]
	IDranges = {}
	for reg in dset["IDranges"]:
		IDranges[reg] = {}
		for cell in dset["IDranges"][reg]:
			IDranges[reg][cell] = dset["IDranges"][reg][cell][()]

# Plot hippocampal positions
fig_positions_HC = {}
for reg in IDranges:
	if reg != "EC":
		for cell in IDranges[reg]:
			celltype = reg + "-" + cell
			IDstart, IDstop = IDranges[reg][cell]
			x = locs["HC"][IDstart : IDstop + 1, 0]
			y = locs["HC"][IDstart : IDstop + 1, 1]
			fig_positions_HC[celltype] = plt.figure()
			plt.title(celltype)
			plt.scatter(x, y, 0.5, color="k", alpha=0.1)
			plt.xlabel("Transverse Position (mm)")
			plt.ylabel("Septo-Temporal Position (mm)")
			plt.axis("equal")

# Plot entorhinal positions
fig_positions_EC = {}
for reg in IDranges:
	if reg == "EC":
		for cell in IDranges[reg]:
			celltype = reg + "-" + cell
			IDstart, IDstop = IDranges[reg][cell]
			x = locs["EC"][IDstart : IDstop + 1, 0]
			y = locs["EC"][IDstart : IDstop + 1, 1]
			fig_positions_EC[celltype] = plt.figure()
			plt.title(celltype)
			plt.scatter(-x, -y, 0.5, color="k", alpha=0.1)
			plt.xlabel("Mediolateral Position (mm)")
			plt.ylabel("Dorso-Ventral Position (mm)")
			plt.axis("equal")
			plt.legend()

plt.show()
