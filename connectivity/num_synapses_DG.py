#############################
# DETERMINE SYNAPSE NUMBERS #
#############################
import numpy as np

num_syn = {}
num_syn['DG'] = {}

exc_type = {}
exc_type['DG'] = {}
exc_type['DG']['GC'] = "Exc"
exc_type['DG']['MC'] = "Exc"
exc_type['DG']['BC'] = "Inh"
exc_type['DG']['AAC'] = "Inh"
exc_type['DG']['HIPP'] = "Inh"
exc_type['DG']['HICAP'] = "Inh"
exc_type['DG']['TML'] = "Inh"
exc_type['DG']['MOPP'] = "Inh"
exc_type['DG']['BCCCK'] = "Inh"

dend_total = {}
dend_total['DG'] = {}

dend_dist = {}
dend_dist['DG'] = {}

axon_total = {}
axon_total['DG'] = {}

axon_dist = {}
axon_dist['DG'] = {}

## Old DG axon distribution. Use 'axon_dist' variable from 'Interneuron diversity in the rat dentate gyrus: An unbiased in vitro classification' to constrain connectivity
#con_celltypes = {}
#con_celltypes['DG'] = {}
#con_celltypes['DG']['Exc'] = {}
#con_celltypes['DG']['Exc']['hilus'] = ['DG-GC', 'DG-MC']
#con_celltypes['DG']['Exc']['granulecelllayer'] = ['DG-GC', 'DG-MC']
#con_celltypes['DG']['Exc']['innerThird'] = ['DG-GC', 'DG-MC']
#con_celltypes['DG']['Exc']['middleThird'] = ['EC-MEC']
#con_celltypes['DG']['Exc']['outerThird'] = ['EC-LEC']

#con_celltypes['DG']['Inh'] = {}
#con_celltypes['DG']['Inh']['hilus'] = ['DG-BC', 'DG-AAC', 'DG-HIPP', 'DG-HICAP', 'DG-TML', 'DG-MOPP', 'DG-BCCCK']
#con_celltypes['DG']['Inh']['granulecelllayer'] = ['DG-BC', 'DG-AAC', 'DG-HIPP', 'DG-HICAP', 'DG-TML', 'DG-MOPP', 'DG-BCCCK']
#con_celltypes['DG']['Inh']['innerThird'] = ['DG-BC', 'DG-AAC', 'DG-HIPP', 'DG-HICAP', 'DG-TML', 'DG-MOPP', 'DG-BCCCK']
#con_celltypes['DG']['Inh']['middleThird'] = ['DG-BC', 'DG-AAC', 'DG-HIPP', 'DG-HICAP', 'DG-TML', 'DG-MOPP', 'DG-BCCCK']
#con_celltypes['DG']['Inh']['outerThird'] = ['DG-BC', 'DG-AAC', 'DG-HIPP', 'DG-HICAP', 'DG-TML', 'DG-MOPP', 'DG-BCCCK']

## DG axon distribution from Hippo.org
con_celltypes = {}
con_celltypes['DG'] = {}
con_celltypes['DG']['Exc'] = {}
con_celltypes['DG']['Exc']['hilus'] = ['DG-GC', 'DG-MC']
con_celltypes['DG']['Exc']['granulecelllayer'] = ['DG-GC']
con_celltypes['DG']['Exc']['innerThird'] = ['DG-MC']
con_celltypes['DG']['Exc']['middleThird'] = ['EC-MEC']
con_celltypes['DG']['Exc']['outerThird'] = ['EC-LEC']

con_celltypes['DG']['Inh'] = {}
con_celltypes['DG']['Inh']['hilus'] = ['DG-AAC', 'DG-TML']
con_celltypes['DG']['Inh']['granulecelllayer'] = ['DG-BC','DG-AAC', 'DG-BCCCK']
con_celltypes['DG']['Inh']['innerThird'] = ['DG-HICAP', 'DG-TML']
con_celltypes['DG']['Inh']['middleThird'] = ['DG-HIPP', 'DG-HICAP', 'DG-TML', 'DG-MOPP']
con_celltypes['DG']['Inh']['outerThird'] = ['DG-HIPP', 'DG-TML', 'DG-MOPP']

# Many dentate interneurons do not have measurements of dendritic length or synaptic density
# Using CA1 interneuron data instead from 
# Gulyas et al., 1999. Total number and ratio of excitatory and inhibitory synapses
# converging onto single interneurons of different types in the CA1 area of the rat 
# hippocampus. Journal of Neuroscience.

# Computing average ratio that has been weighted based on dendritic length
#                         LmM,    Lmt,    RadT,   RadM,    Radt,   PyrM,   OriT,  OriM,   Orit
L_dend_CA1_PV = np.array([213.92, 441.74, 255.27, 1712.61, 401.36, 248.28, 21.13, 685.81, 367.63])
L_dend_CA1_CB = np.array([0,      130.15, 647,    1159.85, 815.02, 184.00, 12.81, 211.86, 174.63])
L_dend_CA1_CR = np.array([0,      554.13, 377.19, 387.86,  118.06, 232.73, 86.87, 375.81, 146.82])
denexc_CA1_PV = np.array([143.44, 126.75, 444.68, 416.01,  133.50, 344.95, 568.45,344.95, 325.08])/100
denexc_CA1_CB = np.array([0,      61.01,  113.51, 75.44,   61.01,  54.56,  0,     54.56,  51.48])/100
denexc_CA1_CR = np.array([75.31,  75.31,  85.36,  93.93,   49.73,  42.53,  66.39, 61.36,  37.89])/100
deninh_CA1_PV = np.array([27.89,  28.97,  39.13,  16.67,   12.14,  16.13,  44.49, 16.13,  23.46])/100
deninh_CA1_CB = np.array([0,      23.36,  54.35,  27.97,   23.36,  20.97,  0,     38.19,  20.97])/100
deninh_CA1_CR = np.array([16.14,  16.14,  23,     18.04,   11.48,  28.36,  29.7,  20.06,  7.98])/100

# CCK data from
# Convergence of excitatory and inhibitory inputs onto CCK-containing basket cells in the CA1 
# area of the rat hippocampus
L_dend_CA1_CCK = np.array([
    803.47,  # LMt
    487.71,  # LMm
    375.68,  # RLMt
    271.12,  # RLMm
    466.02,  # Rt
    1821.76, # Rm
    477.03,  # RM
    110.99,  # RT
    155.77,  # PM
    154.84,  # PT
    20.16,   # OT
    137.36,  # OM
    521.48,  # Om
    534.92   # Ot
])

denexc_CA1_CCK = np.array([
    85.07,  # LMt
    88.78,  # LMm
    80.96,  # RLMt
    86.77,  # RLMm
    64.68,  # Rt
    87.76,  # Rm
    71.81,  # RM
    94.86,  # RT
    48.77,  # PM
    56.58,  # PT
    82.26,  # OT
    84.02,  # OM
    78.05,  # Om
    90.61   # Ot
]) / 100

deninh_CA1_CCK = np.array([
    57.55,  # LMt
    60.81,  # LMm
    42.24,  # RLMt
    36.71,  # RLMm
    13.92,  # Rt
    35.21,  # Rm
    45.11,  # RM
    137.03, # RT
    67.68,  # PM
    107.20, # PT
    140.52, # OT
    62.24,  # OM
    28.67,  # Om
    24.51   # Ot
]) / 100

# Dentate Granule Cells (DG GC)

# Not all synapses on the granule cell dendrites are asymmetric
# Numbers from Crain et al., 1973
# Multiply innerThird number by 0.89 +- 0.04
# Multiply middleThird number by 0.89 +- 0.02
# Multiply outerThird number by 0.86 +- 0.02
# Using innerThird for granulecelllayer
proportion_asymmetric_granulecelllayer= 0.89
proportion_asymmetric_innerThird = 0.89
proportion_asymmetric_middleThird = 0.89
proportion_asymmetric_outerThird = 0.86

# Spine density in middle and outer thirds of molecular layer
# From Desmond and Levy, 1985
# Supra
# outer layer: 1.52 +- 0.39 spines/um
# middle layer: 1.66 +- 0.48 spines/um
# inner layer: 1.57 +- 0.69 spines/um

# Infra
# outer layer: 1.16 +- 0.40 spines/um
# middle layer: 1.22 +- 0.45 spines/um
# inner layer: 1.35 +- 0.57 spines/um

# Alternate spine density numbers
# From Hama, 1989
# Only recorded from suprapyramidal blade
# outer layer: 2.02 +- 0.28
# middle layer: 2.28 +- 0.33
# inner layer: 3.36 +- 0.35

# Extrapolating to infrapyramidal densities using ratios from Desmond and Levy
# outer layer: 1.54 +- 0.3
# middle layer: 1.68 +- 0.3
# inner layer: 2.98 +- 0.3
syn_density_supra_granulecelllayer = 3.36
syn_density_supra_inner = 3.36
syn_density_supra_middle = 2.28
syn_density_supra_outer = 2.02

syn_density_infra_granulecelllayer = 2.98
syn_density_infra_inner = 2.98
syn_density_infra_middle = 1.68
syn_density_infra_outer = 1.54

# Total dendritic lengths
# From Claiborne et al., 1990
# Supra: 3478 +- 88 um
# Infra: 2793 +- 74 um
# Get length by linearly interpolating between supra and infra values
intercept = 0.5 * (3478 + 2793)
slope_infra = 2793 - intercept
slope_supra = 3478 - intercept
dend_total["DG"]["GC"] = 0.5 * (2793 + 3478)

# Distribution of dendritic lengths
# From Interneuron diversity in the rat dentate gyrus: An unbiased in vitro classification
# 2022
dend_dist['DG']['GC'] = {}
dend_dist['DG']['GC']['hilus'] = 0.003
dend_dist['DG']['GC']['granulecelllayer'] = 0.04
dend_dist['DG']['GC']['innerThird'] = 0.24
dend_dist['DG']['GC']['middleThird'] = 0.3
dend_dist['DG']['GC']['outerThird'] = 0.42

# Distribution of axons from same ref as above
# Need to normalize by a factor to only consider dendrites in DG vs CA3
axon_total['DG']['GC'] = 2870 # microns
axon_dist['DG']['GC'] = {}
axon_dist['DG']['GC']['hilus'] = 0.792 / 0.873 * axon_total['DG']['GC']
axon_dist['DG']['GC']['granulecelllayer'] = 0.073 / 0.873 * axon_total['DG']['GC']
axon_dist['DG']['GC']['innerThird'] = 0.008 / 0.873 * axon_total['DG']['GC']
axon_dist['DG']['GC']['middleThird'] = 0
axon_dist['DG']['GC']['outerThird'] = 0

# Parvalbumin basket cell to granule cell numbers
# 7-8% of synapses on granule cell dendrites are GABA-immunopositive in molecular layer
# Molecular layer synapses account for 75% of inhibitory synapses with the remaining 25%
# in the granule cell layer (Halasy and Somogyi, 1993)

# Total spine counts of 8695 and 5533 for supra and infrapyramidal granule cells
# Number of synapses in granule cell layer are 217 and 138

# Basket cells and chandelier cells provide 11400 and 3800 boutons to granule cell layer
# so 75% are due to basket cells (Sik et al., 1997)

# 62% of basket cells are parvalbumin-positive (Buckmaster and Dudek 1997)
num_syn['DG']['GC'] = {}
num_syn['DG']['GC']['Exc'] = {}
num_syn['DG']['GC']['Exc']['hilus'] = {}
num_syn['DG']['GC']['Exc']['granulecelllayer'] = {}
num_syn['DG']['GC']['Exc']['innerThird'] = {}
num_syn['DG']['GC']['Exc']['middleThird'] = {}
num_syn['DG']['GC']['Exc']['outerThird'] = {}

num_syn['DG']['GC']['Inh'] = {}
num_syn['DG']['GC']['Inh']['hilus'] = {}
num_syn['DG']['GC']['Inh']['granulecelllayer'] = {}
num_syn['DG']['GC']['Inh']['innerThird'] = {}
num_syn['DG']['GC']['Inh']['middleThird'] = {}
num_syn['DG']['GC']['Inh']['outerThird'] = {}

def DG_granulecells(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        yind = int((Locs[ID][1])/res)
        if Locs[ID][0] < 0:
            blade = map_x_bounds['infra'][-(yind+1)]
            slope = slope_infra
            syn_density_granulecelllayer = syn_density_infra_granulecelllayer
            syn_density_innerThird = syn_density_infra_inner
            syn_density_middleThird = syn_density_infra_middle
            syn_density_outerThird = syn_density_infra_outer
        else:
            blade = map_x_bounds['supra'][-(yind+1)]
            slope = slope_supra
            syn_density_granulecelllayer = syn_density_supra_granulecelllayer
            syn_density_innerThird = syn_density_supra_inner
            syn_density_middleThird = syn_density_supra_middle
            syn_density_outerThird = syn_density_supra_outer

        xnorm = np.abs(Locs[ID][0]/blade)
        L_dendrite = intercept+slope*xnorm
        num_syn['DG']['GC']['Exc']['hilus'][ID] = 0
        num_syn['DG']['GC']['Exc']['granulecelllayer'][ID] = int(np.round(L_dendrite * dend_dist['DG']['GC']['granulecelllayer'] * syn_density_granulecelllayer * proportion_asymmetric_granulecelllayer))
        num_syn['DG']['GC']['Exc']['innerThird'][ID] = int(np.round(L_dendrite * dend_dist['DG']['GC']['innerThird'] * syn_density_innerThird * proportion_asymmetric_innerThird))# scale innerThird 0.5 to reduce MC connection
        num_syn['DG']['GC']['Exc']['middleThird'][ID] = int(np.round(L_dendrite * dend_dist['DG']['GC']['middleThird'] * syn_density_middleThird * proportion_asymmetric_middleThird))
        num_syn['DG']['GC']['Exc']['outerThird'][ID] = int(np.round(L_dendrite * dend_dist['DG']['GC']['outerThird'] * syn_density_outerThird * proportion_asymmetric_outerThird))
        num_syn['DG']['GC']['Inh']['hilus'][ID] = 0
        num_syn['DG']['GC']['Inh']['granulecelllayer'][ID] = int(np.round(L_dendrite * dend_dist['DG']['GC']['granulecelllayer'] * syn_density_granulecelllayer * (1 - proportion_asymmetric_granulecelllayer)))
        num_syn['DG']['GC']['Inh']['innerThird'][ID] = int(np.round(L_dendrite * dend_dist['DG']['GC']['innerThird'] * syn_density_innerThird * (1 - proportion_asymmetric_innerThird)))
        num_syn['DG']['GC']['Inh']['middleThird'][ID] = int(np.round(L_dendrite * dend_dist['DG']['GC']['middleThird'] * syn_density_middleThird * (1 - proportion_asymmetric_middleThird)))
        num_syn['DG']['GC']['Inh']['outerThird'][ID] = int(np.round(L_dendrite * dend_dist['DG']['GC']['outerThird'] * syn_density_outerThird * (1 - proportion_asymmetric_outerThird)))

# Parvalbumin Basket Cells (DG BC)
# Total dendritic length estimated from Morpho-physiological critera divide dentate gyrus 
# interneurons into classes (2005)
# Supplemental Table 4
# M1 - basket cells and axo-axonic cells
L_DG_BC = 5423.3 # microns
dend_total["DG"]["BC"] = L_DG_BC

# Surface area from Morphology of hippocampal neurons, 2010
SA_apical = 7600. # microns^2
SA_basal = 2200. # microns^2
SA_total = SA_apical+SA_basal

# Percentage excitatory from Total number and ratio of excitatory and inhibitory synapses
# converging onto single interneurons of different types in the CA1 area of the rat hippocampus
ratio_DG_BC = 0.9

# Using CA1 PV+ interneuron estimates for spine density
syn_den_exc_DG_BC = np.sum(L_dend_CA1_PV * denexc_CA1_PV) / np.sum(L_dend_CA1_PV)
syn_den_inh_DG_BC = np.sum(L_dend_CA1_PV * deninh_CA1_PV) / np.sum(L_dend_CA1_PV)

# Distribution of dendritic lengths
# From Interneuron diversity in the rat dentate gyrus: An unbiased in vitro classification
# 2022
dend_dist['DG']['BC'] = {}
dend_dist['DG']['BC']['hilus'] = 0.35
dend_dist['DG']['BC']['granulecelllayer'] = 0.13
dend_dist['DG']['BC']['innerThird'] = 0.11
dend_dist['DG']['BC']['middleThird'] = 0.13
dend_dist['DG']['BC']['outerThird'] = 0.28

# Distribution of axons from same ref as above
axon_total['DG']['BC'] = 38179.46 # um
axon_dist['DG']['BC'] = {}
axon_dist['DG']['BC']['hilus'] = 0.058 * axon_total['DG']['BC']
axon_dist['DG']['BC']['granulecelllayer'] = 0.77 * axon_total['DG']['BC']
axon_dist['DG']['BC']['innerThird'] = 0.171 * axon_total['DG']['BC']
axon_dist['DG']['BC']['middleThird'] = 0.002 * axon_total['DG']['BC']
axon_dist['DG']['BC']['outerThird'] = 0 * axon_total['DG']['BC']

num_syn['DG']['BC'] = {}
num_syn['DG']['BC']['Exc'] = {}
num_syn['DG']['BC']['Exc']['hilus'] = {}
num_syn['DG']['BC']['Exc']['granulecelllayer'] = {}
num_syn['DG']['BC']['Exc']['innerThird'] = {}
num_syn['DG']['BC']['Exc']['middleThird'] = {}
num_syn['DG']['BC']['Exc']['outerThird'] = {}

num_syn['DG']['BC']['Inh'] = {}
num_syn['DG']['BC']['Inh']['hilus'] = {}
num_syn['DG']['BC']['Inh']['granulecelllayer'] = {}
num_syn['DG']['BC']['Inh']['innerThird'] = {}
num_syn['DG']['BC']['Inh']['middleThird'] = {}
num_syn['DG']['BC']['Inh']['outerThird'] = {}

def DG_basketcells(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        num_syn['DG']['BC']['Exc']['hilus'][ID] = int(np.round(L_DG_BC * dend_dist['DG']['BC']['hilus'] * syn_den_exc_DG_BC))
        num_syn['DG']['BC']['Exc']['granulecelllayer'][ID] = int(np.round(L_DG_BC * dend_dist['DG']['BC']['granulecelllayer'] * syn_den_exc_DG_BC))
        num_syn['DG']['BC']['Exc']['innerThird'][ID] = int(np.round(L_DG_BC * dend_dist['DG']['BC']['innerThird'] * syn_den_exc_DG_BC))
        num_syn['DG']['BC']['Exc']['innerThird'][ID] = int(np.round(L_DG_BC * dend_dist['DG']['BC']['innerThird'] * syn_den_exc_DG_BC))
        num_syn['DG']['BC']['Exc']['middleThird'][ID] = int(np.round(L_DG_BC * dend_dist['DG']['BC']['middleThird'] * syn_den_exc_DG_BC))
        num_syn['DG']['BC']['Exc']['outerThird'][ID] = int(np.round(L_DG_BC * dend_dist['DG']['BC']['outerThird'] * syn_den_exc_DG_BC))
        num_syn['DG']['BC']['Inh']['hilus'][ID] = int(np.round(L_DG_BC * dend_dist['DG']['BC']['granulecelllayer'] * syn_den_inh_DG_BC* (1 - proportion_asymmetric_granulecelllayer)))
        num_syn['DG']['BC']['Inh']['hilus'][ID] = int(np.round(L_DG_BC * dend_dist['DG']['BC']['hilus'] * syn_den_inh_DG_BC))
        num_syn['DG']['BC']['Inh']['granulecelllayer'][ID] = int(np.round(L_DG_BC * dend_dist['DG']['BC']['granulecelllayer'] * syn_den_inh_DG_BC))
        num_syn['DG']['BC']['Inh']['innerThird'][ID] = int(np.round(L_DG_BC * dend_dist['DG']['BC']['innerThird'] * syn_den_inh_DG_BC))
        num_syn['DG']['BC']['Inh']['middleThird'][ID] = int(np.round(L_DG_BC * dend_dist['DG']['BC']['middleThird'] * syn_den_inh_DG_BC))
        num_syn['DG']['BC']['Inh']['outerThird'][ID] = int(np.round(L_DG_BC * dend_dist['DG']['BC']['outerThird'] * syn_den_inh_DG_BC))

##########################
# Axo-axonic (AAC) cells #
##########################
# AAC cells have soma in the hilus, axons on the initial axon segment of granule cells, and 
# dendrites in all layers
# Using the same information as basket cells
# Total dendritic length estimated from Morpho-physiological critera divide dentate gyrus 
# interneurons into classes (2005)
# Supplemental Table 4
# M1 - basket cells and axo-axonic cells
L_DG_AAC = 5423.3 # microns
dend_total["DG"]["AAC"] = 5423.3

# Using CA1 PV+ interneuron estimates for spine density
syn_den_exc_DG_AAC = np.sum(L_dend_CA1_PV * denexc_CA1_PV) / np.sum(L_dend_CA1_PV)
syn_den_inh_DG_AAC = np.sum(L_dend_CA1_PV * deninh_CA1_PV) / np.sum(L_dend_CA1_PV)

# Distribution of dendritic lengths
# From Interneuron diversity in the rat dentate gyrus: An unbiased in vitro classification
# 2022
dend_dist['DG']['AAC'] = {}
dend_dist['DG']['AAC']['hilus'] = 0.2
dend_dist['DG']['AAC']['granulecelllayer'] = 0.17
dend_dist['DG']['AAC']['innerThird'] = 0.16
dend_dist['DG']['AAC']['middleThird'] = 0.13
dend_dist['DG']['AAC']['outerThird'] = 0.34

# Distribution of axons from same ref as above
axon_total['DG']['AAC'] = 35437.32 # um
axon_dist['DG']['AAC'] = {}
axon_dist['DG']['AAC']['hilus'] = 0.078 * axon_total['DG']['AAC']
axon_dist['DG']['AAC']['granulecelllayer'] = 0.697 * axon_total['DG']['AAC']
axon_dist['DG']['AAC']['innerThird'] = 0.199 * axon_total['DG']['AAC']
axon_dist['DG']['AAC']['middleThird'] = 0.025 * axon_total['DG']['AAC']
axon_dist['DG']['AAC']['outerThird'] = 0.001 * axon_total['DG']['AAC']

num_syn['DG']['AAC'] = {}
num_syn['DG']['AAC']['Exc'] = {}
num_syn['DG']['AAC']['Exc']['hilus'] = {}
num_syn['DG']['AAC']['Exc']['granulecelllayer'] = {}
num_syn['DG']['AAC']['Exc']['innerThird'] = {}
num_syn['DG']['AAC']['Exc']['middleThird'] = {}
num_syn['DG']['AAC']['Exc']['outerThird'] = {}

num_syn['DG']['AAC']['Inh'] = {}
num_syn['DG']['AAC']['Inh']['hilus'] = {}
num_syn['DG']['AAC']['Inh']['granulecelllayer'] = {}
num_syn['DG']['AAC']['Inh']['innerThird'] = {}
num_syn['DG']['AAC']['Inh']['middleThird'] = {}
num_syn['DG']['AAC']['Inh']['outerThird'] = {}

def DG_axoaxoniccells(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        num_syn['DG']['AAC']['Exc']['hilus'][ID] = int(np.round(L_DG_AAC * dend_dist['DG']['AAC']['hilus'] * syn_den_exc_DG_AAC))
        num_syn['DG']['AAC']['Exc']['granulecelllayer'][ID] = int(np.round(L_DG_AAC * dend_dist['DG']['AAC']['granulecelllayer'] * syn_den_exc_DG_AAC))
        num_syn['DG']['AAC']['Exc']['innerThird'][ID] = int(np.round(L_DG_AAC * dend_dist['DG']['AAC']['innerThird'] * syn_den_exc_DG_AAC))
        num_syn['DG']['AAC']['Exc']['middleThird'][ID] = int(np.round(L_DG_AAC * dend_dist['DG']['AAC']['middleThird'] * syn_den_exc_DG_AAC))
        num_syn['DG']['AAC']['Exc']['outerThird'][ID] = int(np.round(L_DG_AAC * dend_dist['DG']['AAC']['outerThird'] * syn_den_exc_DG_AAC))
        num_syn['DG']['AAC']['Inh']['hilus'][ID] = int(np.round(L_DG_AAC * dend_dist['DG']['AAC']['granulecelllayer'] * syn_den_inh_DG_AAC * (1 - proportion_asymmetric_granulecelllayer)))
        num_syn['DG']['AAC']['Inh']['hilus'][ID] = int(np.round(L_DG_AAC * dend_dist['DG']['AAC']['hilus'] * syn_den_inh_DG_AAC))
        num_syn['DG']['AAC']['Inh']['granulecelllayer'][ID] = int(np.round(L_DG_AAC * dend_dist['DG']['AAC']['granulecelllayer'] * syn_den_inh_DG_AAC))
        num_syn['DG']['AAC']['Inh']['innerThird'][ID] = int(np.round(L_DG_AAC * dend_dist['DG']['AAC']['innerThird'] * syn_den_inh_DG_AAC))
        num_syn['DG']['AAC']['Inh']['middleThird'][ID] = int(np.round(L_DG_AAC * dend_dist['DG']['AAC']['middleThird'] * syn_den_inh_DG_AAC))
        num_syn['DG']['AAC']['Inh']['outerThird'][ID] = int(np.round(L_DG_AAC * dend_dist['DG']['AAC']['outerThird'] * syn_den_inh_DG_AAC))

# Hilar in Perforant Path Cells (HIPP)
# HIPP have been reported to have axons in outer molecular layer with soma and dendrites 
# restricted to hilus
# HIPP cells may be identified using Somatostatin and NPY. However, no such spine density data has been found.

# Total dendritic length estimated from Morpho-physiological critera divide dentate gyrus 
# interneurons into classes (2005)
# Given total dendritic length of basket cells, use figure 3 to determine values for other 
# interneurons
# M1 - basket cells; M2 - HICAP; M4 - HIPP
# BC - 122.56; HICAP - 82.98; HIPP - 55.84
L_DG_HIPP = 2064 # microns
dend_total["DG"]["HIPP"] = L_DG_HIPP

# Using CA1 CB+ interneuron estimates for spine density
syn_den_exc_DG_HIPP = np.sum(L_dend_CA1_CB * denexc_CA1_CB) / np.sum(L_dend_CA1_CB)
syn_den_inh_DG_HIPP = np.sum(L_dend_CA1_CB * deninh_CA1_CB) / np.sum(L_dend_CA1_CB)

# Distribution of dendritic lengths
# From Interneuron diversity in the rat dentate gyrus: An unbiased in vitro classification
# 2022
dend_dist['DG']['HIPP'] = {}
dend_dist['DG']['HIPP']['hilus'] = 0.995
dend_dist['DG']['HIPP']['granulecelllayer'] = 0.005
dend_dist['DG']['HIPP']['innerThird'] = 0
dend_dist['DG']['HIPP']['middleThird'] = 0
dend_dist['DG']['HIPP']['outerThird'] = 0

# Distribution of axons from dend_distsame ref as above
axon_total['DG']['HIPP'] = 19927.1 # um
axon_dist['DG']['HIPP'] = {}
axon_dist['DG']['HIPP']['hilus'] = 0.038 * axon_total['DG']['HIPP']
axon_dist['DG']['HIPP']['granulecelllayer'] = 0.036 * axon_total['DG']['HIPP']
axon_dist['DG']['HIPP']['innerThird'] = 0.146 * axon_total['DG']['HIPP']
axon_dist['DG']['HIPP']['middleThird'] = 0.256 * axon_total['DG']['HIPP']
axon_dist['DG']['HIPP']['outerThird'] = 0.523 * axon_total['DG']['HIPP']

num_syn['DG']['HIPP'] = {}
num_syn['DG']['HIPP']['Exc'] = {}
num_syn['DG']['HIPP']['Exc']['hilus'] = {}
num_syn['DG']['HIPP']['Exc']['granulecelllayer'] = {}
num_syn['DG']['HIPP']['Exc']['innerThird'] = {}
num_syn['DG']['HIPP']['Exc']['middleThird'] = {}
num_syn['DG']['HIPP']['Exc']['outerThird'] = {}

num_syn['DG']['HIPP']['Inh'] = {}
num_syn['DG']['HIPP']['Inh']['hilus'] = {}
num_syn['DG']['HIPP']['Inh']['granulecelllayer'] = {}
num_syn['DG']['HIPP']['Inh']['innerThird'] = {}
num_syn['DG']['HIPP']['Inh']['middleThird'] = {}
num_syn['DG']['HIPP']['Inh']['outerThird'] = {}

def DG_hippcells(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        num_syn['DG']['HIPP']['Exc']['hilus'][ID] = int(np.round(L_DG_HIPP * dend_dist['DG']['HIPP']['hilus'] * syn_den_exc_DG_HIPP))
        num_syn['DG']['HIPP']['Exc']['granulecelllayer'][ID] = int(np.round(L_DG_HIPP * dend_dist['DG']['HIPP']['granulecelllayer'] * syn_den_exc_DG_HIPP))
        num_syn['DG']['HIPP']['Exc']['innerThird'][ID] = int(np.round(L_DG_HIPP * dend_dist['DG']['HIPP']['innerThird'] * syn_den_exc_DG_HIPP))
        num_syn['DG']['HIPP']['Exc']['middleThird'][ID] = int(np.round(L_DG_HIPP * dend_dist['DG']['HIPP']['middleThird'] * syn_den_exc_DG_HIPP))
        num_syn['DG']['HIPP']['Exc']['outerThird'][ID] = int(np.round(L_DG_HIPP * dend_dist['DG']['HIPP']['outerThird'] * syn_den_exc_DG_HIPP))
        num_syn['DG']['HIPP']['Inh']['hilus'][ID] = int(np.round(L_DG_HIPP * dend_dist['DG']['HIPP']['granulecelllayer'] * syn_den_inh_DG_HIPP * (1 - proportion_asymmetric_granulecelllayer)))
        num_syn['DG']['HIPP']['Inh']['hilus'][ID] = int(np.round(L_DG_HIPP * dend_dist['DG']['HIPP']['hilus'] * syn_den_inh_DG_HIPP))
        num_syn['DG']['HIPP']['Inh']['granulecelllayer'][ID] = int(np.round(L_DG_HIPP * dend_dist['DG']['HIPP']['granulecelllayer'] * syn_den_inh_DG_HIPP))
        num_syn['DG']['HIPP']['Inh']['innerThird'][ID] = int(np.round(L_DG_HIPP * dend_dist['DG']['HIPP']['innerThird'] * syn_den_inh_DG_HIPP))
        num_syn['DG']['HIPP']['Inh']['middleThird'][ID] = int(np.round(L_DG_HIPP * dend_dist['DG']['HIPP']['middleThird'] * syn_den_inh_DG_HIPP))
        num_syn['DG']['HIPP']['Inh']['outerThird'][ID] = int(np.round(L_DG_HIPP * dend_dist['DG']['HIPP']['outerThird'] * syn_den_inh_DG_HIPP))

###############
# HICAP Cells #
###############
# HICAP axons are in the inner third of the moleculary layer with
# soma in the hilus and dendrites spanning all layers
# Total dendritic length estimated from Morpho-physiological critera divide dentate gyrus 
# interneurons into classes (2005)
# Supplemental Table 4
# M2 - HICAP
L_DG_HICAP = 3877.2 # microns
dend_total["DG"]["HICAP"] = L_DG_HICAP

# Using CA1 CB+ interneuron estimates for spine density
syn_den_exc_DG_HICAP = np.sum(L_dend_CA1_CB * denexc_CA1_CB) / np.sum(L_dend_CA1_CB)
syn_den_inh_DG_HICAP = np.sum(L_dend_CA1_CB * deninh_CA1_CB) / np.sum(L_dend_CA1_CB)

# Distribution of dendritic lengths
# From Interneuron diversity in the rat dentate gyrus: An unbiased in vitro classification
# 2022
dend_dist['DG']['HICAP'] = {}
dend_dist['DG']['HICAP']['hilus'] = 0.601
dend_dist['DG']['HICAP']['granulecelllayer'] = 0.096
dend_dist['DG']['HICAP']['innerThird'] = 0.106
dend_dist['DG']['HICAP']['middleThird'] = 0.125
dend_dist['DG']['HICAP']['outerThird'] = 0.073

# Distribution of axons from same ref as above
axon_total['DG']['HICAP'] = 25417.57143 # um
axon_dist['DG']['HICAP'] = {}
axon_dist['DG']['HICAP']['hilus'] = 0.288 * axon_total['DG']['HICAP']
axon_dist['DG']['HICAP']['granulecelllayer'] = 0.106 * axon_total['DG']['HICAP']
axon_dist['DG']['HICAP']['innerThird'] = 0.305 * axon_total['DG']['HICAP']
axon_dist['DG']['HICAP']['middleThird'] = 0.203 * axon_total['DG']['HICAP']
axon_dist['DG']['HICAP']['outerThird'] = 0.096 * axon_total['DG']['HICAP']

num_syn['DG']['HICAP'] = {}
num_syn['DG']['HICAP']['Exc'] = {}
num_syn['DG']['HICAP']['Exc']['hilus'] = {}
num_syn['DG']['HICAP']['Exc']['granulecelllayer'] = {}
num_syn['DG']['HICAP']['Exc']['innerThird'] = {}
num_syn['DG']['HICAP']['Exc']['middleThird'] = {}
num_syn['DG']['HICAP']['Exc']['outerThird'] = {}

num_syn['DG']['HICAP']['Inh'] = {}
num_syn['DG']['HICAP']['Inh']['hilus'] = {}
num_syn['DG']['HICAP']['Inh']['granulecelllayer'] = {}
num_syn['DG']['HICAP']['Inh']['innerThird'] = {}
num_syn['DG']['HICAP']['Inh']['middleThird'] = {}
num_syn['DG']['HICAP']['Inh']['outerThird'] = {}

def DG_hicapcells(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        num_syn['DG']['HICAP']['Exc']['hilus'][ID] = int(np.round(L_DG_HICAP * dend_dist['DG']['HICAP']['hilus'] * syn_den_exc_DG_HICAP))
        num_syn['DG']['HICAP']['Exc']['granulecelllayer'][ID] = int(np.round(L_DG_HICAP * dend_dist['DG']['HICAP']['granulecelllayer'] * syn_den_exc_DG_HICAP))
        num_syn['DG']['HICAP']['Exc']['innerThird'][ID] = int(np.round(L_DG_HICAP * dend_dist['DG']['HICAP']['innerThird'] * syn_den_exc_DG_HICAP))
        num_syn['DG']['HICAP']['Exc']['middleThird'][ID] = int(np.round(L_DG_HICAP * dend_dist['DG']['HICAP']['middleThird'] * syn_den_exc_DG_HICAP))
        num_syn['DG']['HICAP']['Exc']['outerThird'][ID] = int(np.round(L_DG_HICAP * dend_dist['DG']['HICAP']['outerThird'] * syn_den_exc_DG_HICAP))
        num_syn['DG']['HICAP']['Inh']['hilus'][ID] = int(np.round(L_DG_HICAP * dend_dist['DG']['HICAP']['granulecelllayer'] * syn_den_inh_DG_HICAP * (1 - proportion_asymmetric_granulecelllayer)))
        num_syn['DG']['HICAP']['Inh']['hilus'][ID] = int(np.round(L_DG_HICAP * dend_dist['DG']['HICAP']['hilus'] * syn_den_inh_DG_HICAP))
        num_syn['DG']['HICAP']['Inh']['granulecelllayer'][ID] = int(np.round(L_DG_HICAP * dend_dist['DG']['HICAP']['granulecelllayer'] * syn_den_inh_DG_HICAP))
        num_syn['DG']['HICAP']['Inh']['innerThird'][ID] = int(np.round(L_DG_HICAP * dend_dist['DG']['HICAP']['innerThird'] * syn_den_inh_DG_HICAP))
        num_syn['DG']['HICAP']['Inh']['middleThird'][ID] = int(np.round(L_DG_HICAP * dend_dist['DG']['HICAP']['middleThird'] * syn_den_inh_DG_HICAP))
        num_syn['DG']['HICAP']['Inh']['outerThird'][ID] = int(np.round(L_DG_HICAP * dend_dist['DG']['HICAP']['outerThird'] * syn_den_inh_DG_HICAP))

#####################################
# Total Molecular Layer (TML) Cells #
#####################################
# Dendrites are all throughout molecular layer and hilus. Soma in granule cell layer.
# Total dendritic length estimated from Morpho-physiological critera divide dentate gyrus 
# interneurons into classes (2005)
# Supplemental Table 4
# M3 - total molecular layer cells
L_DG_TML = 4397.0 # microns
dend_total["DG"]["TML"] = L_DG_TML

# Using CA1 CB+ interneuron estimates for spine density
syn_den_exc_DG_TML = np.sum(L_dend_CA1_CB * denexc_CA1_CB) / np.sum(L_dend_CA1_CB)
syn_den_inh_DG_TML = np.sum(L_dend_CA1_CB * deninh_CA1_CB) / np.sum(L_dend_CA1_CB)

# Distribution of dendritic lengths
# From Interneuron diversity in the rat dentate gyrus: An unbiased in vitro classification
# 2022
dend_dist['DG']['TML'] = {}
dend_dist['DG']['TML']['hilus'] = 0.439
dend_dist['DG']['TML']['granulecelllayer'] = 0.093
dend_dist['DG']['TML']['innerThird'] = 0.148
dend_dist['DG']['TML']['middleThird'] = 0.163
dend_dist['DG']['TML']['outerThird'] = 0.156

# Distribution of axons from same ref as above
axon_total['DG']['TML'] = 27191.3 # um
axon_dist['DG']['TML'] = {}
axon_dist['DG']['TML']['hilus'] = 0.138 * axon_total['DG']['TML']
axon_dist['DG']['TML']['granulecelllayer'] = 0.108 * axon_total['DG']['TML']
axon_dist['DG']['TML']['innerThird'] = 0.372 * axon_total['DG']['TML']
axon_dist['DG']['TML']['middleThird'] = 0.292 * axon_total['DG']['TML']
axon_dist['DG']['TML']['outerThird'] = 0.089 * axon_total['DG']['TML']

num_syn['DG']['TML'] = {}
num_syn['DG']['TML']['Exc'] = {}
num_syn['DG']['TML']['Exc']['hilus'] = {}
num_syn['DG']['TML']['Exc']['granulecelllayer'] = {}
num_syn['DG']['TML']['Exc']['innerThird'] = {}
num_syn['DG']['TML']['Exc']['middleThird'] = {}
num_syn['DG']['TML']['Exc']['outerThird'] = {}

num_syn['DG']['TML']['Inh'] = {}
num_syn['DG']['TML']['Inh']['hilus'] = {}
num_syn['DG']['TML']['Inh']['granulecelllayer'] = {}
num_syn['DG']['TML']['Inh']['innerThird'] = {}
num_syn['DG']['TML']['Inh']['middleThird'] = {}
num_syn['DG']['TML']['Inh']['outerThird'] = {}

def DG_totalmolecularlayercells(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        num_syn['DG']['TML']['Exc']['hilus'][ID] = int(np.round(L_DG_TML * dend_dist['DG']['TML']['hilus'] * syn_den_exc_DG_TML))
        num_syn['DG']['TML']['Exc']['granulecelllayer'][ID] = int(np.round(L_DG_TML * dend_dist['DG']['TML']['granulecelllayer'] * syn_den_exc_DG_TML))
        num_syn['DG']['TML']['Exc']['innerThird'][ID] = int(np.round(L_DG_TML * dend_dist['DG']['TML']['innerThird'] * syn_den_exc_DG_TML))
        num_syn['DG']['TML']['Exc']['middleThird'][ID] = int(np.round(L_DG_TML * dend_dist['DG']['TML']['middleThird'] * syn_den_exc_DG_TML))
        num_syn['DG']['TML']['Exc']['outerThird'][ID] = int(np.round(L_DG_TML * dend_dist['DG']['TML']['outerThird'] * syn_den_exc_DG_TML))
        num_syn['DG']['TML']['Inh']['hilus'][ID] = int(np.round(L_DG_TML * dend_dist['DG']['TML']['granulecelllayer'] * syn_den_inh_DG_TML * (1 - proportion_asymmetric_granulecelllayer)))
        num_syn['DG']['TML']['Inh']['hilus'][ID] = int(np.round(L_DG_TML * dend_dist['DG']['TML']['hilus'] * syn_den_inh_DG_TML))
        num_syn['DG']['TML']['Inh']['granulecelllayer'][ID] = int(np.round(L_DG_TML * dend_dist['DG']['TML']['granulecelllayer'] * syn_den_inh_DG_TML))
        num_syn['DG']['TML']['Inh']['innerThird'][ID] = int(np.round(L_DG_TML * dend_dist['DG']['TML']['innerThird'] * syn_den_inh_DG_TML))
        num_syn['DG']['TML']['Inh']['middleThird'][ID] = int(np.round(L_DG_TML * dend_dist['DG']['TML']['middleThird'] * syn_den_inh_DG_TML))
        num_syn['DG']['TML']['Inh']['outerThird'][ID] = int(np.round(L_DG_TML * dend_dist['DG']['TML']['outerThird'] * syn_den_inh_DG_TML))

####################
# Mossy Cells (MC) #
####################
# From Mossy cell dendritic structure quantiﬁed and compared
# with other hippocampal neurons labeled in rats in vivo
# doi: 10.1111/j.1528-1167.2012.03470.x
L_dendrites_MC = [8184, 7827, 8326, 8244, 8521, 7815, 7631, 5808, 7428, 9501, 9304, 10924]
#L_DG_MC = np.mean(L_dendrites_MC) # microns, 8576.9 um - Gene
L_DG_MC = 4792.85 # Hippo.org: 4792.85 um
dend_total["DG"]["MC"] = L_DG_MC

# Mossy cells in mice are found to express calretinin.
# Distribution, ultrastructure, and connectivity of calretininimmunoreactive mossy cells of the mouse dentate gyrus
# https://doi.org/10.1002/(SICI)1098-1063(1997)7:3<307::AID-HIPO6>3.0.CO;2-H
# Using spine density of CR+ interneurons of CA1
syn_den_exc_DG_MC = np.sum(L_dend_CA1_CR * denexc_CA1_CR) / np.sum(L_dend_CA1_CR)
syn_den_inh_DG_MC = np.sum(L_dend_CA1_CR * deninh_CA1_CR) / np.sum(L_dend_CA1_CR)

# From Interneuron diversity in the rat dentate gyrus: An unbiased in vitro classification
# 2022
dend_dist['DG']['MC'] = {}
dend_dist['DG']['MC']['hilus'] = 0.92
dend_dist['DG']['MC']['granulecelllayer'] = 0.041
dend_dist['DG']['MC']['innerThird'] = 0.011
dend_dist['DG']['MC']['middleThird'] = 0.004
dend_dist['DG']['MC']['outerThird'] = 0.001

# Distribution of axons from same ref as above
axon_total['DG']['MC'] = 6977.233333 # um
axon_dist['DG']['MC'] = {}
axon_dist['DG']['MC']['hilus'] = 0.737 * axon_total['DG']['MC']
axon_dist['DG']['MC']['granulecelllayer'] = 0.076 * axon_total['DG']['MC']
axon_dist['DG']['MC']['innerThird'] = 0.07 * axon_total['DG']['MC']
axon_dist['DG']['MC']['middleThird'] = 0 * axon_total['DG']['MC']
axon_dist['DG']['MC']['outerThird'] = 0 * axon_total['DG']['MC']

num_syn['DG']['MC'] = {}
num_syn['DG']['MC']['Exc'] = {}
num_syn['DG']['MC']['Exc']['hilus'] = {}
num_syn['DG']['MC']['Exc']['granulecelllayer'] = {}
num_syn['DG']['MC']['Exc']['innerThird'] = {}
num_syn['DG']['MC']['Exc']['middleThird'] = {}
num_syn['DG']['MC']['Exc']['outerThird'] = {}

num_syn['DG']['MC']['Inh'] = {}
num_syn['DG']['MC']['Inh']['hilus'] = {}
num_syn['DG']['MC']['Inh']['granulecelllayer'] = {}
num_syn['DG']['MC']['Inh']['innerThird'] = {}
num_syn['DG']['MC']['Inh']['middleThird'] = {}
num_syn['DG']['MC']['Inh']['outerThird'] = {}

def DG_mossycells(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        num_syn['DG']['MC']['Exc']['hilus'][ID] = int(np.round(L_DG_MC * dend_dist['DG']['MC']['hilus'] * syn_den_exc_DG_MC)) # don't touch hilus as it also has GC connection
        num_syn['DG']['MC']['Exc']['granulecelllayer'][ID] = int(np.round(L_DG_MC * dend_dist['DG']['MC']['granulecelllayer'] * syn_den_exc_DG_MC))
        num_syn['DG']['MC']['Exc']['innerThird'][ID] = int(np.round(L_DG_MC * dend_dist['DG']['MC']['innerThird'] * syn_den_exc_DG_MC)) # scale innerThird synapse 0.5 for MC-MC
        num_syn['DG']['MC']['Exc']['middleThird'][ID] = int(np.round(L_DG_MC * dend_dist['DG']['MC']['middleThird'] * syn_den_exc_DG_MC))
        num_syn['DG']['MC']['Exc']['outerThird'][ID] = int(np.round(L_DG_MC * dend_dist['DG']['MC']['outerThird'] * syn_den_exc_DG_MC))
        num_syn['DG']['MC']['Inh']['hilus'][ID] = int(np.round(L_DG_MC * dend_dist['DG']['MC']['granulecelllayer'] * syn_den_inh_DG_MC * (1 - proportion_asymmetric_granulecelllayer)))
        num_syn['DG']['MC']['Inh']['hilus'][ID] = int(np.round(L_DG_MC * dend_dist['DG']['MC']['hilus'] * syn_den_inh_DG_MC))
        num_syn['DG']['MC']['Inh']['granulecelllayer'][ID] = int(np.round(L_DG_MC * dend_dist['DG']['MC']['granulecelllayer'] * syn_den_inh_DG_MC))
        num_syn['DG']['MC']['Inh']['innerThird'][ID] = int(np.round(L_DG_MC * dend_dist['DG']['MC']['innerThird'] * syn_den_inh_DG_MC))
        num_syn['DG']['MC']['Inh']['middleThird'][ID] = int(np.round(L_DG_MC * dend_dist['DG']['MC']['middleThird'] * syn_den_inh_DG_MC))
        num_syn['DG']['MC']['Inh']['outerThird'][ID] = int(np.round(L_DG_MC * dend_dist['DG']['MC']['outerThird'] * syn_den_inh_DG_MC))

##############
# MOPP Cells #
##############
# MOPP have been reported to have axons and dendrites in middle and outer molecular layer with
# soma in molecular layer
# Total dendritic length estimated from Morpho-physiological critera divide dentate gyrus interneurons into classes (2005)
# Supplemental Table 4
# M4 - HIPP or ML
L_DG_MOPP = 2477.6 # microns
dend_total["DG"]["MOPP"] = L_DG_MOPP

# Using CA1 CB+ interneuron estimates for spine density
syn_den_exc_DG_MOPP = np.sum(L_dend_CA1_CB * denexc_CA1_CB) / np.sum(L_dend_CA1_CB)
syn_den_inh_DG_MOPP = np.sum(L_dend_CA1_CB * deninh_CA1_CB) / np.sum(L_dend_CA1_CB)

# Distribution of dendritic lengths
# From Interneuron diversity in the rat dentate gyrus: An unbiased in vitro classification
# 2022
dend_dist['DG']['MOPP'] = {}
dend_dist['DG']['MOPP']['hilus'] = 0.008
dend_dist['DG']['MOPP']['granulecelllayer'] = 0.023
dend_dist['DG']['MOPP']['innerThird'] = 0.24
dend_dist['DG']['MOPP']['middleThird'] = 0.505
dend_dist['DG']['MOPP']['outerThird'] = 0.225

# Distribution of axons from same ref as above
axon_total['DG']['MOPP'] = 28425.86364 # um
axon_dist['DG']['MOPP'] = {}
axon_dist['DG']['MOPP']['hilus'] = 0.065 * axon_total['DG']['MOPP']
axon_dist['DG']['MOPP']['granulecelllayer'] = 0.028 * axon_total['DG']['MOPP']
axon_dist['DG']['MOPP']['innerThird'] = 0.266 * axon_total['DG']['MOPP']
axon_dist['DG']['MOPP']['middleThird'] = 0.448 * axon_total['DG']['MOPP']
axon_dist['DG']['MOPP']['outerThird'] = 0.181 * axon_total['DG']['MOPP']

num_syn['DG']['MOPP'] = {}
num_syn['DG']['MOPP']['Exc'] = {}
num_syn['DG']['MOPP']['Exc']['hilus'] = {}
num_syn['DG']['MOPP']['Exc']['granulecelllayer'] = {}
num_syn['DG']['MOPP']['Exc']['innerThird'] = {}
num_syn['DG']['MOPP']['Exc']['middleThird'] = {}
num_syn['DG']['MOPP']['Exc']['outerThird'] = {}

num_syn['DG']['MOPP']['Inh'] = {}
num_syn['DG']['MOPP']['Inh']['hilus'] = {}
num_syn['DG']['MOPP']['Inh']['granulecelllayer'] = {}
num_syn['DG']['MOPP']['Inh']['innerThird'] = {}
num_syn['DG']['MOPP']['Inh']['middleThird'] = {}
num_syn['DG']['MOPP']['Inh']['outerThird'] = {}

def DG_moppcells(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        num_syn['DG']['MOPP']['Exc']['hilus'][ID] = int(np.round(L_DG_MOPP * dend_dist['DG']['MOPP']['hilus'] * syn_den_exc_DG_MOPP))
        num_syn['DG']['MOPP']['Exc']['granulecelllayer'][ID] = int(np.round(L_DG_MOPP * dend_dist['DG']['MOPP']['granulecelllayer'] * syn_den_exc_DG_MOPP))
        num_syn['DG']['MOPP']['Exc']['innerThird'][ID] = int(np.round(L_DG_MOPP * dend_dist['DG']['MOPP']['innerThird'] * syn_den_exc_DG_MOPP))
        num_syn['DG']['MOPP']['Exc']['middleThird'][ID] = int(np.round(L_DG_MOPP * dend_dist['DG']['MOPP']['middleThird'] * syn_den_exc_DG_MOPP))
        num_syn['DG']['MOPP']['Exc']['outerThird'][ID] = int(np.round(L_DG_MOPP * dend_dist['DG']['MOPP']['outerThird'] * syn_den_exc_DG_MOPP))
        num_syn['DG']['MOPP']['Inh']['hilus'][ID] = int(np.round(L_DG_MOPP * dend_dist['DG']['MOPP']['granulecelllayer'] * syn_den_inh_DG_MOPP * (1 - proportion_asymmetric_granulecelllayer)))
        num_syn['DG']['MOPP']['Inh']['hilus'][ID] = int(np.round(L_DG_MOPP * dend_dist['DG']['MOPP']['hilus'] * syn_den_inh_DG_MOPP))
        num_syn['DG']['MOPP']['Inh']['granulecelllayer'][ID] = int(np.round(L_DG_MOPP * dend_dist['DG']['MOPP']['granulecelllayer'] * syn_den_inh_DG_MOPP))
        num_syn['DG']['MOPP']['Inh']['innerThird'][ID] = int(np.round(L_DG_MOPP * dend_dist['DG']['MOPP']['innerThird'] * syn_den_inh_DG_MOPP))
        num_syn['DG']['MOPP']['Inh']['middleThird'][ID] = int(np.round(L_DG_MOPP * dend_dist['DG']['MOPP']['middleThird'] * syn_den_inh_DG_MOPP))
        num_syn['DG']['MOPP']['Inh']['outerThird'][ID] = int(np.round(L_DG_MOPP * dend_dist['DG']['MOPP']['outerThird'] * syn_den_inh_DG_MOPP))

####################
# CCK Basket Cells #
####################
# Convergence of excitatory and inhibitory inputs onto CCK
# containing basket cells in the CA1 area of the rat hippocampus
# https://doi.org/10.1111/j.1460-9568.2004.03225.x
dend_ca1_cck_bc = 6338.32
# Total Number and Ratio of Excitatory and Inhibitory Synapses
# Converging onto Single Interneurons of Different Types in the CA1 Area of the Rat Hippocampus
# https://doi.org/10.1523/JNEUROSCI.19-22-10082.1999
dend_ca1_pv_bc = 4347.74

# Using ratio of pv vs cck and ca1 vs dg to estimate dendritic length of cck bc
L_DG_BCCCK = dend_ca1_cck_bc / dend_ca1_pv_bc * L_DG_BC
dend_total["DG"]["BCCCK"] = L_DG_BCCCK

# Using CA1 CCK+ interneuron estimates for spine density
syn_den_exc_DG_BCCCK = np.sum(L_dend_CA1_CCK * denexc_CA1_CCK) / np.sum(L_dend_CA1_CCK)
syn_den_inh_DG_BCCCK = np.sum(L_dend_CA1_CCK * deninh_CA1_CCK) / np.sum(L_dend_CA1_CCK)

# Distribution of dendritic lengths
# From Interneuron diversity in the rat dentate gyrus: An unbiased in vitro classification
# 2022
# Using DG BC PV+ distribution
dend_dist['DG']['BCCCK'] = {}
dend_dist['DG']['BCCCK']['hilus'] = 0.35
dend_dist['DG']['BCCCK']['granulecelllayer'] = 0.13
dend_dist['DG']['BCCCK']['innerThird'] = 0.11
dend_dist['DG']['BCCCK']['middleThird'] = 0.13
dend_dist['DG']['BCCCK']['outerThird'] = 0.28

# Distribution of axons from same ref as above
# Using DG BC PV+ distribution
axon_total['DG']['BCCCK'] = 38179.46 # um
axon_dist['DG']['BCCCK'] = {}
axon_dist['DG']['BCCCK']['hilus'] = 0.058 * axon_total['DG']['BCCCK']
axon_dist['DG']['BCCCK']['granulecelllayer'] = 0.77 * axon_total['DG']['BCCCK']
axon_dist['DG']['BCCCK']['innerThird'] = 0.171 * axon_total['DG']['BCCCK']
axon_dist['DG']['BCCCK']['middleThird'] = 0.002 * axon_total['DG']['BCCCK']
axon_dist['DG']['BCCCK']['outerThird'] = 0 * axon_total['DG']['BCCCK']

num_syn['DG']['BCCCK'] = {}
num_syn['DG']['BCCCK']['Exc'] = {}
num_syn['DG']['BCCCK']['Exc']['hilus'] = {}
num_syn['DG']['BCCCK']['Exc']['granulecelllayer'] = {}
num_syn['DG']['BCCCK']['Exc']['innerThird'] = {}
num_syn['DG']['BCCCK']['Exc']['middleThird'] = {}
num_syn['DG']['BCCCK']['Exc']['outerThird'] = {}

num_syn['DG']['BCCCK']['Inh'] = {}
num_syn['DG']['BCCCK']['Inh']['hilus'] = {}
num_syn['DG']['BCCCK']['Inh']['granulecelllayer'] = {}
num_syn['DG']['BCCCK']['Inh']['innerThird'] = {}
num_syn['DG']['BCCCK']['Inh']['middleThird'] = {}
num_syn['DG']['BCCCK']['Inh']['outerThird'] = {}

def DG_cckbasketcells(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        num_syn['DG']['BCCCK']['Exc']['hilus'][ID] = int(np.round(L_DG_BCCCK * dend_dist['DG']['BCCCK']['hilus'] * syn_den_exc_DG_BCCCK))
        num_syn['DG']['BCCCK']['Exc']['granulecelllayer'][ID] = int(np.round(L_DG_BCCCK * dend_dist['DG']['BCCCK']['granulecelllayer'] * syn_den_exc_DG_BCCCK))
        num_syn['DG']['BCCCK']['Exc']['innerThird'][ID] = int(np.round(L_DG_BCCCK * dend_dist['DG']['BCCCK']['innerThird'] * syn_den_exc_DG_BCCCK))
        num_syn['DG']['BCCCK']['Exc']['middleThird'][ID] = int(np.round(L_DG_BCCCK * dend_dist['DG']['BCCCK']['middleThird'] * syn_den_exc_DG_BCCCK))
        num_syn['DG']['BCCCK']['Exc']['outerThird'][ID] = int(np.round(L_DG_BCCCK * dend_dist['DG']['BCCCK']['outerThird'] * syn_den_exc_DG_BCCCK))
        num_syn['DG']['BCCCK']['Inh']['hilus'][ID] = int(np.round(L_DG_BCCCK * dend_dist['DG']['BCCCK']['granulecelllayer'] * syn_den_inh_DG_BCCCK * (1 - proportion_asymmetric_granulecelllayer)))
        num_syn['DG']['BCCCK']['Inh']['hilus'][ID] = int(np.round(L_DG_BCCCK * dend_dist['DG']['BCCCK']['hilus'] * syn_den_inh_DG_BCCCK))
        num_syn['DG']['BCCCK']['Inh']['granulecelllayer'][ID] = int(np.round(L_DG_BCCCK * dend_dist['DG']['BCCCK']['granulecelllayer'] * syn_den_inh_DG_BCCCK))
        num_syn['DG']['BCCCK']['Inh']['innerThird'][ID] = int(np.round(L_DG_BCCCK * dend_dist['DG']['BCCCK']['innerThird'] * syn_den_inh_DG_BCCCK))
        num_syn['DG']['BCCCK']['Inh']['middleThird'][ID] = int(np.round(L_DG_BCCCK * dend_dist['DG']['BCCCK']['middleThird'] * syn_den_inh_DG_BCCCK))
        num_syn['DG']['BCCCK']['Inh']['outerThird'][ID] = int(np.round(L_DG_BCCCK * dend_dist['DG']['BCCCK']['outerThird'] * syn_den_inh_DG_BCCCK))

calc_num = {}
calc_num['DG'] = {}
calc_num['DG']['GC'] = DG_granulecells
calc_num['DG']['BC'] = DG_basketcells
calc_num['DG']['AAC'] = DG_axoaxoniccells
calc_num['DG']['HIPP'] = DG_hippcells
calc_num['DG']['HICAP'] = DG_hicapcells
calc_num['DG']['TML'] = DG_totalmolecularlayercells
calc_num['DG']['MC'] = DG_mossycells
calc_num['DG']['MOPP'] = DG_moppcells
calc_num['DG']['BCCCK'] = DG_cckbasketcells

# End of file

