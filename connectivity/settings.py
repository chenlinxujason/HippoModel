from os.path import join
import numpy as np

########################
# SCALE AND FILE NAMES #
########################
#scale_N = 10000 
scale_N = 15

import os
# [fast] scale_N can be overridden without editing this file: CONN_SCALE_N=10 python generate_connectivity.py
scale_N = int(os.environ.get("CONN_SCALE_N", scale_N))

#######################
# [fast] SPEED / SIZE #
#######################
# Parallel runs use MPI, like the original code (the number of processes is set by mpirun):
#   mpirun -n 8 python generate_connectivity.py
# Post neurons per work chunk (does not change the result).
posts_per_chunk = 64
# Storage of the Div connectivity IDs:
#   32 -> uint32, file is byte-for-byte identical to the original code's file
#   24 -> 24-bit unsigned integers: identical ID values, ~25% less raw data.
#         HDF5/HighFive (C++) read them into int/uint32 unchanged. In h5py use
#         dset.astype("uint32")[()] (plain dset[()] cannot read 24-bit ints).
div_id_bits = int(os.environ.get("CONN_DIV_ID_BITS", 24))
# Optional HDF5 file-format bounds, e.g. ("v110", "v110"); None = h5py default (as original).
h5_libver = None
# Optional directory for temporary contact chunks (reduces RAM at large scale). None = keep in RAM.
spill_dir = os.environ.get("CONN_SPILL_DIR") or None
# Use the bit-identical fast path (any number of MPI processes). False = original generator loop/writer
# (the vectorised CA3/CA1 kernels, compiled sampler and mossy grid stay active; they are bit-identical).
# The original writer always writes uint32.
fast_mode = os.environ.get("CONN_FAST", "1") != "0"

con_type = "izhi"

dir_save = "."

conv_name = "data_convergence_scale{}.h5".format(scale_N)

div_name = "CA1_ECscale2_data_divergence_scale{}.h5".format(scale_N)


conv_path = join(dir_save, conv_name)
div_path = join(dir_save, div_name)

################
# CELL NUMBERS #
################
# Create cell number group
N = {}
N["EC"] = {}
N["DG"] = {}
N["CA3"] = {}
N["CA1"] = {}

# Neuron numbers in the presubiculum, parasubiculum, and entorhinal area of the rat, 1997
N['EC']['MEC'] = 66000 
N['EC']['LEC'] = 46000 
N['EC']['MEC3'] = 128000 
N['EC']['LEC3'] = 119000 

# Unbiased Stereological Estimation of the Total Number of Neurons in the Subdivisions
# of the Rat Hippocampus Using the Optical Fractionator, 1991
N['DG']['GC'] = 1200000 // scale_N
N['CA3']['PC'] = 250000 // scale_N
N['CA1']['PC'] = 380000 // scale_N # 380000(Unbiased...), or 311500(Quantitative assessment of CA1...)

# DG interneurons

# Basket cells
# Computed in advance from the BC:GC ratios
# Structure of the granular layer of the rat dentate gyrus. A light microscope
# and Golgi study

#N['DG']['BC'] = 8077 #// scale_N 

# Hippocampome neuron type census
N['DG']['BC'] = 1612 // scale_N
N['DG']['AAC'] = 235 // scale_N
N['DG']['HIPP'] = 6006 // scale_N
N['DG']['HICAP'] = 833 // scale_N
N['DG']['TML'] = 7989 // scale_N
N['DG']['MC'] = 25573 // scale_N #- MC scale 5 works for 1/10 scale
N['DG']['MOPP'] = 377 // scale_N
N['DG']['BCCCK'] = 128 // scale_N

# CA3/CA1 interneurons

# Basket cells
# Based on number of PV+ interneurons [1] and proportion that are basket cells [2]
# Other CA1 interneurons number are from [3]
# [1] Neurostereology protocol for unbiased quantification of neuronal injury
# [2] Immunoreactivity for the GABAA receptor a1 subunit distinguishes axoaxonic,
#     basket, and bistratified interneurons
# [3] Quantitative assessment of CA1 local circuits: Knowledge base for interneuron-pyramidal cell connectivity
# [4] Densities and numbers of calbindin and parvalbumin positive neurons across the rat and mouse brain


# There are 11% of CA1 and CA3 cells are GABAergic neuron(inhibitory)[3]. Based on the number of pyramidal neuron, we can estimate the total GABAergic inhibitory neuron of CA3 = 250000*0.11/0.89 = 30899; The total GABAergic neuron of CA1 = 380000*0.11/0.89 = 46966;

# Basket, AAC and BisC within all GABAergic interneurons in CA1 are 12%, 3% and 5% [2]. Use this ratio for both CA3 and CA1, we can estimate Basket, AAC and BisC number as: 30899*0.12, 30899*0.03, 30899*0.05

# Gene use PV+ number and ratio[2]: CA3 PV+ number = 18000; CA1 PV+ number = 23000, and the ratio for PV+: Basket, AAC and BisC within all GABAergic interneurons in CA1 are 60%, 15% and 25% in SP layers
 
#N['CA3']['BC'] = 10000 # 10000, Gene's number
#N['CA1']['BC'] = 10000 # 10000, Gene's number


N['CA3']['BC'] = 3708 // scale_N  # 10800(18000*0.6,around 10000); 3708(30899*0.12)
N['CA3']['AAC'] = 927 // scale_N  # 2700(18000*0.15); 927(30899*0.03); 340(Hippo.org)
N['CA3']['BCCCK'] = 2368 // scale_N  # 2817 or 2368(based on BC number on CA3 and BC:CCK ratio from CA1); 408(Hippo.org);
N['CA3']['Bistratified'] = 1545 // scale_N  # 4500(18000*0.25); 1545(30899*0.05); 483(Hippo.org)
N['CA3']['OLM'] = 2117 // scale_N # Hippo.org
N['CA3']['Trilaminar'] = 2117 // scale_N  # Hippo.org
N['CA3']['MFA'] = 443 // scale_N  # Hippo.org , or 443 + 68(MFA ORDEN)=511
# # N['CA3']['Ivy'] = 176 # Hippo.org


N['CA1']['BC'] = 5636 // scale_N # 13800(23000*0.6,around10000); 5636(46966*0.12); 5530[3]
N['CA1']['AAC'] = 1409 // scale_N # 3450(23000*0.15); 1409(46966*0.03); 1470[3]
N['CA1']['BCCCK'] = 3600 // scale_N # 3600[3]
N['CA1']['Bistratified'] = 2348 // scale_N #5750(23000*0.25); 2348(46966*0.05); 2210[3]
N['CA1']['OLM'] = 1640 // scale_N # 1640 [3]
N['CA1']['Trilaminar'] = 977 // scale_N # 977 Hippocampome.org
N['CA1']['Neurogliaform'] = 3580 // scale_N # 3580 [3]
#N['CA1']['SCA'] = 2740 #// scale_N # CCK_SCA is similar as CCK_BC, so could be "ignore" so far as long as we have BCCCK

#N['CA1']['BC'] = 2 # 13800(23000*0.6,around10000); 5636(46966*0.12); 5530[3]
#N['CA1']['AAC'] = 2 # 3450(23000*0.15); 1409(46966*0.03); 1470[3]
#N['CA1']['BCCCK'] = 2 # 3600[3]
#N['CA1']['Bistratified'] = 2 #5750(23000*0.25); 2348(46966*0.05); 2210[3]
#N['CA1']['OLM'] = 2 # 1640 [3]
#N['CA1']['Trilaminar'] = 2 # 977 Hippocampome.org
#N['CA1']['Neurogliaform'] = 2 # 3580 [3]

#N['CA1']['Ivy'] = 8810 # [3]


# for reg in N:
#     for celltype in N[reg]:
#         N[reg][celltype] //= scale_N

N_region = {}
N_total = 0
N_min = 10 # 100
regions_HC = []
for reg in N:
    N_region[reg] = 0
    for celltype in N[reg]:
        # Ensure that there are a minimum number of neurons after scaling
        if N[reg][celltype] < N_min:
            N[reg][celltype] = N_min
        N_total += N[reg][celltype]
        N_region[reg] += N[reg][celltype]

    if N_region[reg] > 0:
        if reg != "EC":
            regions_HC.append(reg)

######################################
# ANATOMICAL MAPS AND CELL LOCATIONS #
######################################

# regions = ["DG", "CA3", "CA1"]
# regions = ['DG']

# Septo-temporal length of hippocampus
septotemporal_length = 10.
septotemporal_divisions = np.linspace(0, septotemporal_length, 12)
n_interp = 1000
offset_interp = 1 / n_interp / 2
septotemporal_interp = np.linspace(offset_interp, septotemporal_length - offset_interp, n_interp)
res = septotemporal_length / n_interp
septotemporal_bounds = np.linspace(0, septotemporal_length, n_interp + 1)
