#############################
# DETERMINE SYNAPSE NUMBERS #
#############################
import numpy as np

num_syn = {}
num_syn['CA1'] = {}

exc_type = {}
exc_type['CA1'] = {}
exc_type['CA1']['PC'] = "Exc"
exc_type['CA1']['BC'] = "Inh"
exc_type['CA1']['AAC'] = "Inh"
exc_type['CA1']['BCCCK'] = "Inh"
exc_type['CA1']['Bistratified'] = "Inh"
exc_type['CA1']['OLM'] = "Inh"
exc_type['CA1']['Trilaminar'] = "Inh"
exc_type['CA1']['Neurogliaform'] = "Inh"

dend_dist = {}
dend_dist['CA1'] = {}

axon_total = {}
axon_total['CA1'] = {}

axon_dist = {}
axon_dist['CA1'] = {}

con_celltypes = {}
con_celltypes['CA1'] = {}
con_celltypes['CA1']['Exc'] = {}
con_celltypes['CA1']['Exc']['oriensDistal'] = ['CA3-PC', 'CA1-PC']
con_celltypes['CA1']['Exc']['oriensProximal'] = ['CA3-PC', 'CA1-PC']
con_celltypes['CA1']['Exc']['pyramidale'] = []# CA3-PC not presented at Pyramidate! Just in case, we may consider put CA3-PC in SP
con_celltypes['CA1']['Exc']['radiatum'] = ['CA3-PC']
con_celltypes['CA1']['Exc']['lacunosum_moleculare'] = ['EC-MEC3', 'EC-LEC3']

con_celltypes['CA1']['Inh'] = {}
con_celltypes['CA1']['Inh']['oriensDistal'] = ['CA1-Bistratified', 'CA1-Trilaminar']
con_celltypes['CA1']['Inh']['oriensProximal'] = ['CA1-Bistratified', 'CA1-Trilaminar']
con_celltypes['CA1']['Inh']['pyramidale'] = ['CA1-BC', 'CA1-AAC', 'CA1-BCCCK', 'CA1-Bistratified', 'CA1-Trilaminar']
con_celltypes['CA1']['Inh']['radiatum'] = ['CA1-Bistratified', 'CA1-Trilaminar']
con_celltypes['CA1']['Inh']['lacunosum_moleculare'] = ['CA1-OLM', 'CA1-Neurogliaform']

## From Cell-Type-Specific Circuit Connectivity of Hippocampal CA1 Revealed through Cre-Dependent Rabies Tracing, Table S1A, around 70% of SR,SO from CA3PC, with 30% from CA2
comm_assoc_ratio_CA1 = 0.7 
## Gene: I would keep comm_assoc_ratio only for self-connection (CA3PC-CA3PC, CA1PC-CA1PC), but remove this parameter for other connections. 
## Only apply this ratio for Exc-CA1

## Interneurons ratio
## CA1 interneuron ratio is based on paper 'Quantitative assessment of CA1 local circuits: knowledge base for interneuron-pyramidal cell connectivity' and normalized
## Normalize interneuron ratio for limited interneurons (i.e, less than full scale interneuron type, such as 40 interneurons)
#sum_interneuron = np.sum([0.144,0.038,0.094,0.057,0.043,0.057,0.093])
#ratio_BC = 0.144 / sum_interneuron # 0.144
#ratio_AAC = 0.038 / sum_interneuron # 0.038
#ratio_BCCCK = 0.094 / sum_interneuron# 0.094
#ratio_BisC = 0.057 / sum_interneuron# 0.057
#ratio_OLM = 0.043 / sum_interneuron# 0.043
#ratio_TL = 0.057 / sum_interneuron# 0.057, use the same number as BisC
#ratio_NG = 0.093 / sum_interneuron# 0.093
# ratio_Ivy = 0.229 # 0.229

#sum_interneuron = np.sum([5636,1409,3600,2348,1640,977,3580]) # new, 19190
#ratio_BC = 5636 / sum_interneuron # 29.37%
#ratio_AAC = 1409 / sum_interneuron # 7.34%
#ratio_BCCCK = 3600 / sum_interneuron# 18.76%
#ratio_BisC = 2348 / sum_interneuron# 12.24%
#ratio_OLM = 1640 / sum_interneuron# 8.55%
#ratio_TL = 977 / sum_interneuron# 5.09%
#ratio_NG = 3580 / sum_interneuron# 18.66%

## Excitatory : Inhibitory input to PV+ cell = 19 ('Total number and ratio of excitatory and inhibitory synapses converging onto single interneurons of different types in the CA1 area of the rat hippocampus.', figure7B; Also 'Microcircuit of Hippocampus, chapter 1 'Connectivity of the hippocampus', table 1); or 9.5 or 4; 19 is more accurate as most interneuron synapse number match this ratio
## On PV+ soma, 28.8% are inhibitory (around 2.47), which is higher than overall ratio 95:5 ('Total number and ratio of excitatory and inhibitory synapses converging onto single interneurons of different types in the CA1 area of the rat hippocampus.', figure 8)

## For PV+ soma layer (BC,AAC,BisC), use ratio 2.47; For PV+ other layers, use ratio of 14
## For other neurons and layers, use estimated ratio of 9.5 (ratio 19 too large!)
ratioCA1_Exc_Inh = 19 

#############################
# CA1 Pyramidal Cells
#############################

## CA1 PC need 0.1 and 0.9 for oriensDis and oriensPro

# Computing weighted average of spine density
# From 'Megias, et.al 2001, Total number and distribution of inhibitory and excitatory synapses on hippocampal CA1 pyramidal cells'
density_radiatum = np.array([0.03,2.37,6.98,3.52])
L_radiatum = np.array([114.2,117.4,311.3,4095.])
avesyn_radiatum = np.sum(L_radiatum * density_radiatum) # 16868

density_CA1PC_SLM = np.array([1.72,0.69,0.48])#2.48
L_CA1PC_SLM = np.array([283.0,610.2,1818]) # 2711.2
avesyn_SLM = np.sum(L_CA1PC_SLM * density_CA1PC_SLM) # 1780

# L_CA1PC_SOPro and Dis is from 'Megias, et.al 2001, Total number and distribution of inhibitory and excitatory synapses on hippocampal CA1 pyramidal cells'
L_CA1PC_SODis = 3815
L_CA1PC_SOPro = 382.8
L_CA1PC_SP = 643.79 # Hippocampome.org

dend_dist['CA1']['PC'] = {}
dend_dist['CA1']['PC']['oriens'] = L_CA1PC_SODis + L_CA1PC_SOPro
dend_dist['CA1']['PC']['pyramidale'] = L_CA1PC_SP
dend_dist['CA1']['PC']['radiatum'] = np.sum(L_radiatum)
dend_dist['CA1']['PC']['lacunosum_moleculare'] = np.sum(L_CA1PC_SLM)

# Ratio of oriens distal vs oriens proximal computed based on CA1 pyramidal cell
proportion_distal = L_CA1PC_SODis / (L_CA1PC_SODis + L_CA1PC_SOPro)
proportion_proximal = L_CA1PC_SOPro / (L_CA1PC_SODis + L_CA1PC_SOPro)

## sum, CA1 PC total dendritic length = 12188 um
## 'A quantitative analysis of the dendritic organization of pyramidal cells in the rat hippocampus, 1995', CA1 PC total dendritic length = 13424 um, a little bit higher

## Spine density 
## From Srinivas KV, Buss EW, Sun Q, Santoro B, Takahashi H, Nicholson DA, Siegelbaum SA. The Dendrites of CA2 and CA1 Pyramidal Neurons Differentially Regulate Information Flow in the Cortico-Hippocampal Circuit. J Neurosci. 2017 Mar 22;37(12):3276-3293.
## Excitatory input that CA1 PC receive from other principale neurons
density_CA1PCexc_SP = 3.8 # 
density_CA1PCexc_SOPro = 0.64 # 
density_CA1PCexc_SODis = 3.08 # 

## Inhibitory input that CA1 PC received from other interneurons
density_CA1PCinh_SP = density_CA1PCexc_SP / ratioCA1_Exc_Inh
density_CA1PCinh_SOPro = density_CA1PCexc_SOPro / ratioCA1_Exc_Inh
density_CA1PCinh_SODis = density_CA1PCexc_SODis / ratioCA1_Exc_Inh

# Hippocampome.org - synapse probabilities - dendritic and axon lengths
axon_dist['CA1']['PC'] = {}
axon_dist['CA1']['PC']['oriensDistal'] = 2575.28 * proportion_distal
axon_dist['CA1']['PC']['oriensProximal'] = 2575.28 * proportion_proximal
axon_dist['CA1']['PC']['pyramidale'] = 0
axon_dist['CA1']['PC']['radiatum'] = 0
axon_dist['CA1']['PC']['lacunosum_moleculare'] = 0

## Transverse morphological differences
# A quantitative analysis of the dendritic organization of pyramidal cells in the rat
# hippocampus, 1995
# CA1 pyramidal cells are fairly homogeneous in the transverse direction!
# Total dendritic length of 13424 +- 1034 microns

# Septo-temporal morphological differences
# Intrinsic excitability of CA1 pyramidal neurons from the rat dorsal and ventral hippocampus
# Dorsal are larger than ventral!
# 3 mm per 198 pixels
L_dorsal = 3./198*194 + 5 # 7939 microns
L_ventral = 3./198*78 + 5 # 6182 microns
L_ave = 0.5*(L_dorsal+L_ventral) # 7061 microns
percent_diff = (L_dorsal-L_ave)/L_ave # 0.124

## Test scale down EC projection such that it won't exceed maximal GPU MEM
## SCALE 2 for EC projection to *every neuron works; scale 2 to only CA1PC doesn't work
test_scale = 2

###########################################
## CA1 PC # exc and # inh - direct count
## Paper source: Megias, et.al 2001, Total number and distribution of inhibitory and excitatory synapses on hippocampal CA1 pyramidal cells
## Exc ratio is around 95%
###########################################

## Exc: GABA(-) synapses

## "On average ~30,600 terminals converge and form asymmetrical, putative excitatroy synapses onto a single CA1 Pyramidal cell - Megias, et al. 2001, table2"
num_CA1PCexc_SLM = 1776 / test_scale # 1776 +/- 613 ; or 1780 (L*density)
num_CA1PCexc_SR = 16868 # 16878 +/- 3964 or 16868 (L*density)
num_CA1PCexc_SP = 0 # Soma layer
num_CA1PCexc_SO = 11982 # 11982 +/- 3164 ; or 11750 Dis + 245 Pro=11995

## Inh: GABA(+) synapses
num_CA1PCinh_SLM = 334 # 334 +/- 113
num_CA1PCinh_SR = 741 # 741 +/- 126
num_CA1PCinh_SP = 116 # Soma+AIS(axon initial segment), (92+/-12) + (24+/-2) = 116 +/- 14
num_CA1PCinh_SO = 639 # 639 +/- 147

num_syn['CA1']['PC'] = {}
num_syn['CA1']['PC']['Exc'] = {}
num_syn['CA1']['PC']['Exc']['oriensDistal'] = {}
num_syn['CA1']['PC']['Exc']['oriensProximal'] = {}
num_syn['CA1']['PC']['Exc']['pyramidale'] = {}
num_syn['CA1']['PC']['Exc']['radiatum'] = {}
num_syn['CA1']['PC']['Exc']['lacunosum_moleculare'] = {}

num_syn['CA1']['PC']['Inh'] = {}
num_syn['CA1']['PC']['Inh']['oriensDistal'] = {}
num_syn['CA1']['PC']['Inh']['oriensProximal'] = {}
num_syn['CA1']['PC']['Inh']['pyramidale'] = {}
num_syn['CA1']['PC']['Inh']['radiatum'] = {}
num_syn['CA1']['PC']['Inh']['lacunosum_moleculare'] = {}

def CA1_pyramidalcells(num_syn, IDs, Locs, map_x_bounds, res):
    _ymax = np.max(Locs[:,1])   # [fast] loop-invariant, computed once (same value)
    for ID in IDs:
        ynorm = Locs[ID][1] / _ymax
        factor = 1 + percent_diff * (ynorm - 0.5) / 0.5
        
        
        ## CA1 PC synapses based on total dendritic length * spine density
        #num_syn['CA1']['PC']['Exc']['oriensDistal'][ID] = int(np.round(factor *  L_CA1PC_SODis * density_CA1PCexc_SODis))# 11751
        #num_syn['CA1']['PC']['Exc']['oriensProximal'][ID] = int(np.round(factor *  L_CA1PC_SOPro * density_CA1PCexc_SOPro))# 245
        #num_syn['CA1']['PC']['Exc']['pyramidale'][ID] = int(np.round(factor *  L_CA1PC_SP * density_CA1PCexc_SP))# 2446
        #num_syn['CA1']['PC']['Exc']['radiatum'][ID] = int(np.round(factor *  avesyn_radiatum))# 16870
        #num_syn['CA1']['PC']['Exc']['lacunosum_moleculare'][ID] = int(np.round(factor * avesyn_SLM))# 1780
          
        #num_syn['CA1']['PC']['Inh']['oriensDistal'][ID] = int(np.round(factor * L_CA1PC_SODis * density_CA1PCinh_SODis))# 618
        #num_syn['CA1']['PC']['Inh']['oriensProximal'][ID] = int(np.round(factor * L_CA1PC_SOPro * density_CA1PCinh_SOPro))# 13
        #num_syn['CA1']['PC']['Inh']['pyramidale'][ID] = int(np.round(factor * L_CA1PC_SP * density_CA1PCinh_SP))# 129
        #num_syn['CA1']['PC']['Inh']['radiatum'][ID] = int(np.round(factor * avesyn_radiatum / ratioCA1_Exc_Inh))# 888
        #num_syn['CA1']['PC']['Inh']['lacunosum_moleculare'][ID] = int(np.round(factor * avesyn_SLM / ratioCA1_Exc_Inh))# 94
        
        ## CA1 PC synapses based on direct counted synapse number
        num_syn['CA1']['PC']['Exc']['oriensDistal'][ID] = int(np.round(factor * num_CA1PCexc_SO * proportion_distal * comm_assoc_ratio_CA1)) # Dis: around 0.9, 10902
        num_syn['CA1']['PC']['Exc']['oriensProximal'][ID] = int(np.round(factor * num_CA1PCexc_SO * proportion_proximal * comm_assoc_ratio_CA1))# Pro: around 0.1, 1080
        num_syn['CA1']['PC']['Exc']['pyramidale'][ID] = 0 #int(np.round(factor * num_CA1PCexc_SP))# 0
        num_syn['CA1']['PC']['Exc']['radiatum'][ID] = int(np.round(factor * num_CA1PCexc_SR * comm_assoc_ratio_CA1))# 16878
        num_syn['CA1']['PC']['Exc']['lacunosum_moleculare'][ID] = int(np.round(factor * num_CA1PCexc_SLM))# 1776/3
          
        num_syn['CA1']['PC']['Inh']['oriensDistal'][ID] = int(np.round(factor * num_CA1PCinh_SO * proportion_distal))# Dis: around 0.9, 582
        num_syn['CA1']['PC']['Inh']['oriensProximal'][ID] = int(np.round(factor * num_CA1PCinh_SO * proportion_proximal))# Pro: around 0.1, 57
        num_syn['CA1']['PC']['Inh']['pyramidale'][ID] = int(np.round(factor * num_CA1PCinh_SP))# 116
        num_syn['CA1']['PC']['Inh']['radiatum'][ID] = int(np.round(factor * num_CA1PCinh_SR))# 741/2
        num_syn['CA1']['PC']['Inh']['lacunosum_moleculare'][ID] = int(np.round(factor * num_CA1PCinh_SLM))# 334
        
#############################
# CA1 Basket Cells
#############################

# Recurrent CA1 collaterals:
# Axonal Sprouting of CA1 Pyramidal Cells in Hyperexcitable Hippocampal
# Slices of Kainate-treated Rats
# Shows that axon collaterals remain very close to pyramidal cell
# Perhaps only expanding as far as a typical basal dendritic tree


## When CA1 BC as input
# Divided axon morphology by segment order
# Varicosities suggest that axons are en passant (varicosities per micron)
density_CA1_BC = np.array([4.12/100, 11.04/100, 17.08/100])
L_CA1_BC = np.array([296, 63, 14])

## From 'Gulyas, et.al, 1999, Total number and ratio of excitatory and inhibitory synapses converging onto single interneurons of different types in the CA1 area of the rat hippocampus', table 4, PV

# Dendritic lengths - Hippocampome.org
L_CA1BC_SR = 4479.84 # np.array([255.27,1712.61,401.36]) # SR
L_CA1BC_SO = 2116.37 # np.array([21.13,685.81,367.63]) # SO
L_CA1BC_SLM = 1283.76 # np.array([213.92, 441.74])
L_CA1BC_SP = 669.80
# sumL = 8549.77 

dend_dist['CA1']['BC'] = {}
dend_dist['CA1']['BC']['oriens'] = np.sum(L_CA1BC_SO)
dend_dist['CA1']['BC']['pyramidale'] = L_CA1BC_SP
dend_dist['CA1']['BC']['radiatum'] = np.sum(L_CA1BC_SR)
dend_dist['CA1']['BC']['lacunosum_moleculare'] = L_CA1BC_SLM


## CA1 BC spine density, from Gulyas, et.al, 1999, Total number and ratio of excitatory and inhibitory synapses converging onto single interneurons of different types in the CA1 area of the rat hippocampus', table 4
## Exc ratio is around 94%
 
#density_CA1BCexc_SR = 9.9419 # np.array([444.68,416.01,133.5])/100 # table 4, excitatory. This number is the synpatic input BC received
#density_CA1BCexc_SO = 12.3848 # np.array([568.45,344.95,325.08])/100 # table 4, excitatory
#density_CA1BCexc_SLM = 2.7019 # np.array([143.44,126.75])/100 # lacunosum layer, could be SLM and MEC/LEC
#density_CA1BCexc_SP = 3.4495 # Gulyas, et.al, 1999 use stratum oriens medium value to represent the missing 'Pyr M' value which is SP 

## Inh: direct reported from Gulyas 1999 paper
#density_CA1BCinh_SR = 0.6794 # np.array([39.13,16.67,12.14])/100
#density_CA1BCinh_SO = 0.8378 # np.array([44.19,16.13,23.46])/100
#density_CA1BCinh_SLM = 0.5686 # np.array([27.89,28.97])/100
#density_CA1BCinh_SP = 0.1613 # Gulyas, et.al, 1999 use stratum oriens medium value to represent the missing 'Pyr M' value which is SP 

## CA1 BC direct counted inputs, from Gulyas, et.al, 1999, Total number and ratio of excitatory and inhibitory synapses converging onto single interneurons of different types in the CA1 area of the rat hippocampus', table 5 total number of synapses include shaft, maybe more accurate, and use proportion of dendritic length as ratio to estimate the number with each layer

## PV: numEXC = 15238; numINH = 1055

## From Total number and distributino of inhibitory and excitatory synapses on hippocampal CA1 pyramidal cells, 2001, the number of PC-BC input (SO,SR layers) is between 77 to 103
num_CA1BCexc_SR = 7984 # 15238 * (4479.84/8549.77)
num_CA1BCexc_SO = 3772 # 15238 * (2116.37/8549.77)
num_CA1BCexc_SLM = 2288 / test_scale # 15238 * (1283.76/8549.77)
num_CA1BCexc_SP = 1194 # 15238 * (669.80/8549.77)

num_CA1BCinh_SR = 553 # 1055 * (4479.84/8549.77)
num_CA1BCinh_SO = 261 # 1055 * (2116.37/8549.77)
num_CA1BCinh_SLM = 158 # 1055 * (1283.76/8549.77)
num_CA1BCinh_SP = 83 # 1055 * (669.80/8549.77)

# Hippocampome.org - synapse probabilities - dendritic and axon lengths
axon_dist['CA1']['BC'] = {}
axon_dist['CA1']['BC']['oriensDistal'] = 0
axon_dist['CA1']['BC']['oriensProximal'] = 0
axon_dist['CA1']['BC']['pyramidale'] = 20453.80
axon_dist['CA1']['BC']['radiatum'] = 0
axon_dist['CA1']['BC']['lacunosum_moleculare'] = 0

num_syn['CA1']['BC'] = {}
num_syn['CA1']['BC']['Exc'] = {}
num_syn['CA1']['BC']['Exc']['oriensDistal'] = {}
num_syn['CA1']['BC']['Exc']['oriensProximal'] = {}
num_syn['CA1']['BC']['Exc']['pyramidale'] = {}
num_syn['CA1']['BC']['Exc']['radiatum'] = {}
num_syn['CA1']['BC']['Exc']['lacunosum_moleculare'] = {}

num_syn['CA1']['BC']['Inh'] = {}
num_syn['CA1']['BC']['Inh']['oriensDistal'] = {}
num_syn['CA1']['BC']['Inh']['oriensProximal'] = {}
num_syn['CA1']['BC']['Inh']['pyramidale'] = {}
num_syn['CA1']['BC']['Inh']['radiatum'] = {}
num_syn['CA1']['BC']['Inh']['lacunosum_moleculare'] = {}

def CA1_basketcells(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
    
        ## CA1 BC synapses based on total dendritic length * spine density
        #num_syn['CA1']['BC']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * np.sum(L_CA1BC_SO * density_CA1BCexc_SO))) 
        #num_syn['CA1']['BC']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * np.sum(L_CA1BC_SO * density_CA1BCexc_SO))) 
        #num_syn['CA1']['BC']['Exc']['pyramidale'][ID] = int(np.round(np.sum(L_CA1BC_SP * density_CA1BCexc_SP))) 
        #num_syn['CA1']['BC']['Exc']['radiatum'][ID] = int(np.round(np.sum(L_CA1BC_SR * density_CA1BCexc_SR)))
        #num_syn['CA1']['BC']['Exc']['lacunosum_moleculare'][ID] = int(np.round(np.sum(L_CA1BC_SLM * density_CA1BCexc_SLM)))
        
        #num_syn['CA1']['BC']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * np.sum(L_CA1BC_SO * density_CA1BCinh_SO))) 
        #num_syn['CA1']['BC']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * np.sum(L_CA1BC_SO * density_CA1BCinh_SO))) 
        #num_syn['CA1']['BC']['Inh']['pyramidale'][ID] = int(np.round(np.sum(L_CA1BC_SP * density_CA1BCinh_SP))) 
        #num_syn['CA1']['BC']['Inh']['radiatum'][ID] = int(np.round(np.sum(L_CA1BC_SR * density_CA1BCinh_SR)))
        #num_syn['CA1']['BC']['Inh']['lacunosum_moleculare'][ID] = int(np.round(np.sum(L_CA1BC_SLM * density_CA1BCinh_SLM)))
        
        ## CA1 BC synapses based on direct counted number
        num_syn['CA1']['BC']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA1BCexc_SO)) 
        num_syn['CA1']['BC']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA1BCexc_SO)) 
        num_syn['CA1']['BC']['Exc']['pyramidale'][ID] = int(np.round(num_CA1BCexc_SP)) 
        num_syn['CA1']['BC']['Exc']['radiatum'][ID] = int(np.round(num_CA1BCexc_SR))
        num_syn['CA1']['BC']['Exc']['lacunosum_moleculare'][ID] = int(np.round(num_CA1BCexc_SLM))
        
        num_syn['CA1']['BC']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA1BCinh_SO)) 
        num_syn['CA1']['BC']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA1BCinh_SO)) 
        num_syn['CA1']['BC']['Inh']['pyramidale'][ID] = int(np.round(num_CA1BCinh_SP)) 
        num_syn['CA1']['BC']['Inh']['radiatum'][ID] = int(np.round(num_CA1BCinh_SR))
        num_syn['CA1']['BC']['Inh']['lacunosum_moleculare'][ID] = int(np.round(num_CA1BCinh_SLM))

#############################
# CA1 Axo axonic (AAC)
#############################

# Dendritic lengths in um, Hippocampome.org
L_CA1AAC_SLM = 3074.08
L_CA1AAC_SR = 2418.96
L_CA1AAC_SP = 936.84
L_CA1AAC_SO = 2530.93
# sumL = 8960.81

dend_dist['CA1']['AAC'] = {}
dend_dist['CA1']['AAC']['oriens'] = L_CA1AAC_SO
dend_dist['CA1']['AAC']['pyramidale'] = L_CA1AAC_SP
dend_dist['CA1']['AAC']['radiatum'] = L_CA1AAC_SR
dend_dist['CA1']['AAC']['lacunosum_moleculare'] = L_CA1AAC_SLM

## From Gulyas, et.al, 1999, Total number and ratio of excitatory and inhibitory synapses converging onto single interneurons of different types in the CA1 area of the rat hippocampus', table 4. Use PV data since AAC also express PV

## Excitatory input that CA1 AAC received from PC - Also using spine density changes based on DG GC data
#density_CA1AACexc_SO = (568.45*21.13 + 344.95*685.81 + 325.08*367.63)/(21.13 + 685.81 + 367.63)/100
#density_CA1AACexc_SP = 3.4495 # Gulyas, et.al, 1999 use stratum oriens medium value to represent the missing 'Pyr M' value which is SP 
#density_CA1AACexc_SR = (444.68 + 416.01 + 133.5)/100
#density_CA1AACexc_SLM = (143.44*213.92 + 126.75*441.74)/(213.92 + 441.74)/100

## Inh: direct reported from Gulyas 1999 paper - Also using spine density changes based on DG GC data
#density_CA1AACinh_SO = (44.49*21.13 + 16.13*685.81 + 23.46*367.63)/(21.13 + 685.81 + 367.63)/100 
#density_CA1AACinh_SP = 0.1613 # Gulyas, et.al, 1999 use stratum oriens medium value to represent the missing 'Pyr M' value which is SP 
#density_CA1AACinh_SR = (39.13 + 16.67 + 12.14)/100
#density_CA1AACinh_SLM = (27.89*213.92 + 28.97*441.74)/(213.92 + 441.74)/100

## CA1 AAC direct counted inputs, from Gulyas, et.al, 1999, Total number and ratio of excitatory and inhibitory synapses converging onto single interneurons of different types in the CA1 area of the rat hippocampus', table 5 total number of synapses include shaft, maybe more accurate, and use proportion of dendritic length as ratio to estimate the number with each layer

## PV: numEXC = 15238; numINH = 1055
## No spine density change for SO and SLM

num_CA1AACexc_SR = 4113 # 15238 * (2418.96/8960.81)
num_CA1AACexc_SO = 4304 # 15238 * (2530.93/8960.81)
num_CA1AACexc_SLM = 5228 / test_scale # 15238 * (3074.08/8960.81)
num_CA1AACexc_SP = 1593 # 15238 * (936.84/8960.81)

num_CA1AACinh_SR = 285 # 1055 * (2418.96/8960.81)
num_CA1AACinh_SO = 298 # 1055 * (2530.93/8960.81)
num_CA1AACinh_SLM = 362 # 1055 * (3074.08/8960.81)
num_CA1AACinh_SP = 110 # 1055 * (936.84/8960.81)


# Hippocampome.org - synapse probabilities - dendritic and axon lengths
axon_dist['CA1']['AAC'] = {}
axon_dist['CA1']['AAC']['oriensDistal'] = 0
axon_dist['CA1']['AAC']['oriensProximal'] = 0
axon_dist['CA1']['AAC']['pyramidale'] = 10890.68
axon_dist['CA1']['AAC']['radiatum'] = 0
axon_dist['CA1']['AAC']['lacunosum_moleculare'] = 0

num_syn['CA1']['AAC'] = {}
num_syn['CA1']['AAC']['Exc'] = {}
num_syn['CA1']['AAC']['Exc']['oriensDistal'] = {}
num_syn['CA1']['AAC']['Exc']['oriensProximal'] = {}
num_syn['CA1']['AAC']['Exc']['pyramidale'] = {}
num_syn['CA1']['AAC']['Exc']['radiatum'] = {}
num_syn['CA1']['AAC']['Exc']['lacunosum_moleculare'] = {}

num_syn['CA1']['AAC']['Inh'] = {}
num_syn['CA1']['AAC']['Inh']['oriensDistal'] = {}
num_syn['CA1']['AAC']['Inh']['oriensProximal'] = {}
num_syn['CA1']['AAC']['Inh']['pyramidale'] = {}
num_syn['CA1']['AAC']['Inh']['radiatum'] = {}
num_syn['CA1']['AAC']['Inh']['lacunosum_moleculare'] = {}

def CA1_AAC(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        ## CA1 AAC synapses based on total dendritic length * spine density
        #num_syn['CA1']['AAC']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * np.sum(L_CA1AAC_SO * density_CA1AACexc_SO))) 
        #num_syn['CA1']['AAC']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * np.sum(L_CA1AAC_SO * density_CA1AACexc_SO))) 
        #num_syn['CA1']['AAC']['Exc']['pyramidale'][ID] = int(np.round(np.sum(L_CA1AAC_SP * density_CA1AACexc_SP))) 
        #num_syn['CA1']['AAC']['Exc']['radiatum'][ID] = int(np.round(np.sum(L_CA1AAC_SR * density_CA1AACexc_SR)))
        #num_syn['CA1']['AAC']['Exc']['lacunosum_moleculare'][ID] = int(np.round(np.sum(L_CA1AAC_SLM * density_CA1AACexc_SLM)))
        
        #num_syn['CA1']['AAC']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * np.sum(L_CA1AAC_SO * density_CA1AACinh_SO))) 
        #num_syn['CA1']['AAC']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * np.sum(L_CA1AAC_SO * density_CA1AACinh_SO))) 
        #num_syn['CA1']['AAC']['Inh']['pyramidale'][ID] = int(np.round(np.sum(L_CA1AAC_SP * density_CA1AACinh_SP))) 
        #num_syn['CA1']['AAC']['Inh']['radiatum'][ID] = int(np.round(np.sum(L_CA1AAC_SR * density_CA1AACinh_SR)))
        #num_syn['CA1']['AAC']['Inh']['lacunosum_moleculare'][ID] = int(np.round(np.sum(L_CA1AAC_SLM * density_CA1AACinh_SLM)))
        
        ## CA1 AAC synapses based on direct count
        num_syn['CA1']['AAC']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA1AACexc_SO)) 
        num_syn['CA1']['AAC']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA1AACexc_SO)) 
        num_syn['CA1']['AAC']['Exc']['pyramidale'][ID] = int(np.round(num_CA1AACexc_SP)) 
        num_syn['CA1']['AAC']['Exc']['radiatum'][ID] = int(np.round(num_CA1AACexc_SR))
        num_syn['CA1']['AAC']['Exc']['lacunosum_moleculare'][ID] = int(np.round(num_CA1AACexc_SLM))
        
        num_syn['CA1']['AAC']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA1AACinh_SO)) 
        num_syn['CA1']['AAC']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA1AACinh_SO)) 
        num_syn['CA1']['AAC']['Inh']['pyramidale'][ID] = int(np.round(num_CA1AACinh_SP)) 
        num_syn['CA1']['AAC']['Inh']['radiatum'][ID] = int(np.round(num_CA1AACinh_SR))
        num_syn['CA1']['AAC']['Inh']['lacunosum_moleculare'][ID] = int(np.round(num_CA1AACinh_SLM))

#############################
# CA1 BCCCK (BCCCK)
#############################

## Data from 'Convergence of excitatory and inhibitory inputs onto CCK-containing basket cells in the CA1 area of the rat hippocampus, Matyas 2004', table 3. They already calculated total number of excitatory (GABA-) and inhibitory (GABA+) input across different layers. Although BCCCK total dendritic length is similar as BC, but the inhibitory synapse ratio is higher than BC

num_CA1BCCCKexc_SLM = 1656 / test_scale # 304+235+684+433, use SLM+RLM
num_CA1BCCCKexc_SR = 2348 # 301+1599+343+105, SR
num_CA1BCCCKexc_SP = 164 # 76+88, SP
num_CA1BCCCKexc_SO = 1024 # 17+115+407+485, SO

num_CA1BCCCKinh_SLM = 1018 # 462+297+159+100, use SLM+RLM
num_CA1BCCCKinh_SR = 1073 # 65+641+215+152, SR
num_CA1BCCCKinh_SP = 271 # 105+166, SP
num_CA1BCCCKinh_SO = 394 # 28+86+149+131, SO

dend_dist['CA1']['BCCCK'] = {}
dend_dist['CA1']['BCCCK']['oriens'] = np.sum(L_CA1BC_SO)
dend_dist['CA1']['BCCCK']['pyramidale'] = L_CA1BC_SP
dend_dist['CA1']['BCCCK']['radiatum'] = np.sum(L_CA1BC_SR)
dend_dist['CA1']['BCCCK']['lacunosum_moleculare'] = L_CA1BC_SLM

# Hippocampome.org - synapse probabilities - dendritic and axon lengths
axon_dist['CA1']['BCCCK'] = {}
axon_dist['CA1']['BCCCK']['oriensDistal'] = 0
axon_dist['CA1']['BCCCK']['oriensProximal'] = 0
axon_dist['CA1']['BCCCK']['pyramidale'] = 16677.08
axon_dist['CA1']['BCCCK']['radiatum'] = 0
axon_dist['CA1']['BCCCK']['lacunosum_moleculare'] = 0

num_syn['CA1']['BCCCK'] = {}
num_syn['CA1']['BCCCK']['Exc'] = {}
num_syn['CA1']['BCCCK']['Exc']['oriensDistal'] = {}
num_syn['CA1']['BCCCK']['Exc']['oriensProximal'] = {}
num_syn['CA1']['BCCCK']['Exc']['pyramidale'] = {}
num_syn['CA1']['BCCCK']['Exc']['radiatum'] = {}
num_syn['CA1']['BCCCK']['Exc']['lacunosum_moleculare'] = {}

num_syn['CA1']['BCCCK']['Inh'] = {}
num_syn['CA1']['BCCCK']['Inh']['oriensDistal'] = {}
num_syn['CA1']['BCCCK']['Inh']['oriensProximal'] = {}
num_syn['CA1']['BCCCK']['Inh']['pyramidale'] = {}
num_syn['CA1']['BCCCK']['Inh']['radiatum'] = {}
num_syn['CA1']['BCCCK']['Inh']['lacunosum_moleculare'] = {}

def CA1_BCCCK(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        num_syn['CA1']['BCCCK']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA1BCCCKexc_SO))
        num_syn['CA1']['BCCCK']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA1BCCCKexc_SO)) 
        num_syn['CA1']['BCCCK']['Exc']['pyramidale'][ID] = int(np.round(num_CA1BCCCKexc_SP))
        num_syn['CA1']['BCCCK']['Exc']['radiatum'][ID] = int(np.round(num_CA1BCCCKexc_SR))
        num_syn['CA1']['BCCCK']['Exc']['lacunosum_moleculare'][ID] = int(np.round(num_CA1BCCCKexc_SLM))
        
        num_syn['CA1']['BCCCK']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA1BCCCKinh_SO)) 
        num_syn['CA1']['BCCCK']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA1BCCCKinh_SO)) 
        num_syn['CA1']['BCCCK']['Inh']['pyramidale'][ID] = int(np.round(num_CA1BCCCKinh_SP))
        num_syn['CA1']['BCCCK']['Inh']['radiatum'][ID] = int(np.round(num_CA1BCCCKinh_SR))
        num_syn['CA1']['BCCCK']['Inh']['lacunosum_moleculare'][ID] = int(np.round(num_CA1BCCCKinh_SLM))

#############################
# CA1 Bistratified
#############################

# Dendritic lengths in um, Hippocampome.org
L_CA1BisC_SR = 1612.11
L_CA1BisC_SP = 599.2
L_CA1BisC_SO = 1459.03
# sumL = 3670.34

dend_dist['CA1']['BisC'] = {}
dend_dist['CA1']['BisC']['oriens'] = L_CA1BisC_SO
dend_dist['CA1']['BisC']['pyramidale'] = L_CA1BisC_SP
dend_dist['CA1']['BisC']['radiatum'] = L_CA1BisC_SR
dend_dist['CA1']['BisC']['lacunosum_moleculare'] = 0

## From Gulyas, et.al, 1999, Total number and ratio of excitatory and inhibitory synapses converging onto single interneurons of different types in the CA1 area of the rat hippocampus', table 4. Use PV data since BisC also express PV

## exc re-estimated based on directly reported INH synapse number. Using ratio of 14
#density_CA1BisCexc_SR = 9.5 #9.9419 #  
#density_CA1BisCexc_SP = 2.26 #3.4495 # Gulyas, et.al, 1999 use stratum oriens medium value to represent the missing 'Pyr M' value which is SP 
#density_CA1BisCexc_SO = 11.7 #12.3848 #  

## Inh: direct reported from Gulyas 1999 paper
#density_CA1BisCinh_SR = 0.6794
#density_CA1BisCinh_SP = 0.1613 # Gulyas, et.al, 1999 use stratum oriens medium value to represent the missing 'Pyr M' value which is SP 
#density_CA1BisCinh_SO = 0.8378

## CA1 BisC direct counted inputs, from Gulyas, et.al, 1999, Total number and ratio of excitatory and inhibitory synapses converging onto single interneurons of different types in the CA1 area of the rat hippocampus', table 5 total number of synapses include shaft, maybe more accurate, and use proportion of dendritic length as ratio to estimate the number with each layer

## PV: numEXC = 15238; numINH = 1055 

num_CA1BisCexc_SR = 6693 # 15238 * (1612.11/3670.34)
num_CA1BisCexc_SO = 6057 # 15238 * (1459.03/3670.34)
num_CA1BisCexc_SP = 2488 # 15238 * (599.2/3670.34)

num_CA1BisCinh_SR = 463 # 1055 * (1612.11/3670.34)
num_CA1BisCinh_SO = 419 # 1055 * (1459.03/3670.34)
num_CA1BisCinh_SP = 172 # 1055 * (599.2/3670.34)

## Or, From Total number and ratio of excitatory and inhibitory synapses converging onto single interneurons of different types in the CA1 area of the rat hippocampus, 1999. Borrow CA3 BC input as CA3 BisC input since AAC also PV+

# Hippocampome.org - synapse probabilities - dendritic and axon lengths
axon_dist['CA1']['Bistratified'] = {}
axon_dist['CA1']['Bistratified']['oriensDistal'] = 5895.54 * proportion_distal
axon_dist['CA1']['Bistratified']['oriensProximal'] = 5895.54 * proportion_proximal
axon_dist['CA1']['Bistratified']['pyramidale'] = 1060.23
axon_dist['CA1']['Bistratified']['radiatum'] = 16677.08
axon_dist['CA1']['Bistratified']['lacunosum_moleculare'] = 0

num_syn['CA1']['Bistratified'] = {}
num_syn['CA1']['Bistratified']['Exc'] = {}
num_syn['CA1']['Bistratified']['Exc']['oriensDistal'] = {}
num_syn['CA1']['Bistratified']['Exc']['oriensProximal'] = {}
num_syn['CA1']['Bistratified']['Exc']['pyramidale'] = {}
num_syn['CA1']['Bistratified']['Exc']['radiatum'] = {}
num_syn['CA1']['Bistratified']['Exc']['lacunosum_moleculare'] = {}

num_syn['CA1']['Bistratified']['Inh'] = {}
num_syn['CA1']['Bistratified']['Inh']['oriensDistal'] = {}
num_syn['CA1']['Bistratified']['Inh']['oriensProximal'] = {}
num_syn['CA1']['Bistratified']['Inh']['pyramidale'] = {}
num_syn['CA1']['Bistratified']['Inh']['radiatum'] = {}
num_syn['CA1']['Bistratified']['Inh']['lacunosum_moleculare'] = {}

def CA1_Bistratified(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        ## CA1 BisC synapses based on total dendritic length * spine density
        #num_syn['CA1']['Bistratified']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * L_CA1BisC_SO * density_CA1BisCexc_SO))
        #num_syn['CA1']['Bistratified']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * L_CA1BisC_SO * density_CA1BisCexc_SO)) 
        #num_syn['CA1']['Bistratified']['Exc']['pyramidale'][ID] = int(np.round(L_CA1BisC_SP * density_CA1BisCexc_SP))
        #num_syn['CA1']['Bistratified']['Exc']['radiatum'][ID] = int(np.round(L_CA1BisC_SR*density_CA1BisCexc_SR))
        #num_syn['CA1']['Bistratified']['Exc']['lacunosum_moleculare'][ID] = 0
        
        #num_syn['CA1']['Bistratified']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * L_CA1BisC_SO * density_CA1BisCinh_SO))
        #num_syn['CA1']['Bistratified']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * L_CA1BisC_SO * density_CA1BisCinh_SO)) 
        #num_syn['CA1']['Bistratified']['Inh']['pyramidale'][ID] = int(np.round(L_CA1BisC_SP * density_CA1BisCinh_SP))
        #num_syn['CA1']['Bistratified']['Inh']['radiatum'][ID] = int(np.round(L_CA1BisC_SR * density_CA1BisCinh_SR))
        #num_syn['CA1']['Bistratified']['Inh']['lacunosum_moleculare'][ID] = 0
        
        ## CA1 BisC synapses based on direct count
        num_syn['CA1']['Bistratified']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA1BisCexc_SO))
        num_syn['CA1']['Bistratified']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA1BisCexc_SO)) 
        num_syn['CA1']['Bistratified']['Exc']['pyramidale'][ID] = int(np.round(num_CA1BisCexc_SP))
        num_syn['CA1']['Bistratified']['Exc']['radiatum'][ID] = int(np.round(num_CA1BisCexc_SR))
        num_syn['CA1']['Bistratified']['Exc']['lacunosum_moleculare'][ID] = 0
        
        num_syn['CA1']['Bistratified']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA1BisCinh_SO))
        num_syn['CA1']['Bistratified']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA1BisCinh_SO)) 
        num_syn['CA1']['Bistratified']['Inh']['pyramidale'][ID] = int(np.round(num_CA1BisCinh_SP))
        num_syn['CA1']['Bistratified']['Inh']['radiatum'][ID] = int(np.round(num_CA1BisCinh_SR))
        num_syn['CA1']['Bistratified']['Inh']['lacunosum_moleculare'][ID] = 0

#############################
# CA1 OLM
#############################

# Dendritic lengths in um, Hippocampome.org
L_CA1OLM_SO = 4229.6

dend_dist['CA1']['OLM'] = {}
dend_dist['CA1']['OLM']['oriens'] = L_CA1OLM_SO
dend_dist['CA1']['OLM']['pyramidale'] = 0
dend_dist['CA1']['OLM']['radiatum'] = 0
dend_dist['CA1']['OLM']['lacunosum_moleculare'] = 0

## From Takács V, Bardóczi Z, Orosz Á, Major A, Tar L, Berki P, Papp P, Mayer MI, Sebők H, Zsolt L, Sos KE, Káli S, Freund TF, Nyiri G. Synaptic and dendritic architecture of different types of hippocampal somatostatin interneurons. PLoS Biol. 2024 Mar 12;22(3):e3002539. - OLM receive 8400 synaptic inputs and 16% are GABAergic. This paper is for mouse hippocampus, but they also mentioned this result can extend to rat.
num_CA1OLMexc_SO = 7056 # 8400*(1-16%)
num_CA1OLMinh_SO = 1344 # 8400*(1-16%)

#density_CA1OLMexc_SO = 1.0604 #  (54.56 + 51.48)/100
#density_CA1OLMinh_SO = 0.5916 # (38.19 + 20.97)/100


# Hippocampome.org - synapse probabilities - dendritic and axon lengths
axon_dist['CA1']['OLM'] = {}
axon_dist['CA1']['OLM']['oriensDistal'] = 0
axon_dist['CA1']['OLM']['oriensProximal'] = 0
axon_dist['CA1']['OLM']['pyramidale'] = 0
axon_dist['CA1']['OLM']['radiatum'] = 0
axon_dist['CA1']['OLM']['lacunosum_moleculare'] = 17555.95

num_syn['CA1']['OLM'] = {}
num_syn['CA1']['OLM']['Exc'] = {}
num_syn['CA1']['OLM']['Exc']['oriensDistal'] = {}
num_syn['CA1']['OLM']['Exc']['oriensProximal'] = {}
num_syn['CA1']['OLM']['Exc']['pyramidale'] = {}
num_syn['CA1']['OLM']['Exc']['radiatum'] = {}
num_syn['CA1']['OLM']['Exc']['lacunosum_moleculare'] = {}

num_syn['CA1']['OLM']['Inh'] = {}
num_syn['CA1']['OLM']['Inh']['oriensDistal'] = {}
num_syn['CA1']['OLM']['Inh']['oriensProximal'] = {}
num_syn['CA1']['OLM']['Inh']['pyramidale'] = {}
num_syn['CA1']['OLM']['Inh']['radiatum'] = {}
num_syn['CA1']['OLM']['Inh']['lacunosum_moleculare'] = {}

def CA1_OLM(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        num_syn['CA1']['OLM']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA1OLMexc_SO))
        num_syn['CA1']['OLM']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA1OLMexc_SO)) 
        num_syn['CA1']['OLM']['Exc']['pyramidale'][ID] = 0
        num_syn['CA1']['OLM']['Exc']['radiatum'][ID] = 0
        num_syn['CA1']['OLM']['Exc']['lacunosum_moleculare'][ID] = 0
        
        num_syn['CA1']['OLM']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA1OLMinh_SO))
        num_syn['CA1']['OLM']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA1OLMinh_SO)) 
        num_syn['CA1']['OLM']['Inh']['pyramidale'][ID] = 0
        num_syn['CA1']['OLM']['Inh']['radiatum'][ID] = 0
        num_syn['CA1']['OLM']['Inh']['lacunosum_moleculare'][ID] = 0

#############################
# CA1` Trilaminar
#############################
# Dendritic lengths in um, Hippocampome.org
L_CA1TL_SO = 6240.7

dend_dist['CA1']['TL'] = {}
dend_dist['CA1']['TL']['oriens'] = L_CA1TL_SO
dend_dist['CA1']['TL']['pyramidale'] = 0
dend_dist['CA1']['TL']['radiatum'] = 0
dend_dist['CA1']['TL']['lacunosum_moleculare'] = 0

## (1) We borrow SOM-HS data from Takács V, Bardóczi Z, Orosz Á, Major A, Tar L, Berki P, Papp P, Mayer MI, Sebők H, Zsolt L, Sos KE, Káli S, Freund TF, Nyiri G. Synaptic and dendritic architecture of different types of hippocampal somatostatin interneurons. PLoS Biol. 2024 Mar 12;22(3):e3002539. Reason: Trilaminar neurons’ dendritic pattern is more complex and widespread across hippocampal layers than OLM. HS cells have a larger total number of synapses (~15,600) compared to OLM (~8,400), reflecting their more extensive connectivity.

## (2) We do not have TL data, and simulation tells us TL is too 'excitated'. Perplexity suggest spine density <0.01/um which is too low, so we could make up a value, 0.5, and use ratio for inh

num_CA1TLexc_SO = 3120 # 6240.7*0.5
num_CA1TLinh_SO = 328 # 3120/9.5

# Hippocampome.org - synapse probabilities - dendritic and axon lengths
axon_dist['CA1']['Trilaminar'] = {}
axon_dist['CA1']['Trilaminar']['oriensDistal'] = 35285.20 * proportion_distal
axon_dist['CA1']['Trilaminar']['oriensProximal'] = 35285.20 * proportion_proximal
axon_dist['CA1']['Trilaminar']['pyramidale'] = 9099.54
axon_dist['CA1']['Trilaminar']['radiatum'] = 23662.37
axon_dist['CA1']['Trilaminar']['lacunosum_moleculare'] = 0

num_syn['CA1']['Trilaminar'] = {}
num_syn['CA1']['Trilaminar']['Exc'] = {}
num_syn['CA1']['Trilaminar']['Exc']['oriensDistal'] = {}
num_syn['CA1']['Trilaminar']['Exc']['oriensProximal'] = {}
num_syn['CA1']['Trilaminar']['Exc']['pyramidale'] = {}
num_syn['CA1']['Trilaminar']['Exc']['radiatum'] = {}
num_syn['CA1']['Trilaminar']['Exc']['lacunosum_moleculare'] = {}

num_syn['CA1']['Trilaminar']['Inh'] = {}
num_syn['CA1']['Trilaminar']['Inh']['oriensDistal'] = {}
num_syn['CA1']['Trilaminar']['Inh']['oriensProximal'] = {}
num_syn['CA1']['Trilaminar']['Inh']['pyramidale'] = {}
num_syn['CA1']['Trilaminar']['Inh']['radiatum'] = {}
num_syn['CA1']['Trilaminar']['Inh']['lacunosum_moleculare'] = {}

def CA1_Trilaminar(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        num_syn['CA1']['Trilaminar']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA1TLexc_SO))
        num_syn['CA1']['Trilaminar']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA1TLexc_SO)) 
        num_syn['CA1']['Trilaminar']['Exc']['pyramidale'][ID] = 0
        num_syn['CA1']['Trilaminar']['Exc']['radiatum'][ID] = 0
        num_syn['CA1']['Trilaminar']['Exc']['lacunosum_moleculare'][ID] = 0
        
        num_syn['CA1']['Trilaminar']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA1TLinh_SO))
        num_syn['CA1']['Trilaminar']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA1TLinh_SO)) 
        num_syn['CA1']['Trilaminar']['Inh']['pyramidale'][ID] = 0
        num_syn['CA1']['Trilaminar']['Inh']['radiatum'][ID] = 0
        num_syn['CA1']['Trilaminar']['Inh']['lacunosum_moleculare'][ID] = 0
        

#############################
# CA1 Neurogliaform
#############################

## modify

# Dendritic lengths in um, Hippocampome.org
L_CA1NG_SLM = 5468.07

dend_dist['CA1']['NG'] = {}
dend_dist['CA1']['NG']['oriens'] = 0
dend_dist['CA1']['NG']['pyramidale'] = 0
dend_dist['CA1']['NG']['radiatum'] = 0
dend_dist['CA1']['NG']['lacunosum_moleculare'] = L_CA1NG_SLM

## CA1 NG is known to expressed CR (https://hippocampome.org/php/property_page_markers.php?id_neuron=4012&val_property=CR&color=positive-negative&page=markers)
## From Gulyas, et.al, 1999, Total number and ratio of excitatory and inhibitory synapses converging onto single interneurons of different types in the CA1 area of the rat hippocampus', table 5. Use CR direct count data

## numEXC = 1682; numINH = 503

num_CA1NGexc_SLM = 1682 / test_scale
num_CA1NGinh_SLM = 503

# Hippocampome.org - synapse probabilities - dendritic and axon lengths
axon_dist['CA1']['Neurogliaform'] = {}
axon_dist['CA1']['Neurogliaform']['oriensDistal'] = 0
axon_dist['CA1']['Neurogliaform']['oriensProximal'] = 0
axon_dist['CA1']['Neurogliaform']['pyramidale'] = 0
axon_dist['CA1']['Neurogliaform']['radiatum'] = 0
axon_dist['CA1']['Neurogliaform']['lacunosum_moleculare'] = 19760.89

num_syn['CA1']['Neurogliaform'] = {}
num_syn['CA1']['Neurogliaform']['Exc'] = {}
num_syn['CA1']['Neurogliaform']['Exc']['oriensDistal'] = {}
num_syn['CA1']['Neurogliaform']['Exc']['oriensProximal'] = {}
num_syn['CA1']['Neurogliaform']['Exc']['pyramidale'] = {}
num_syn['CA1']['Neurogliaform']['Exc']['radiatum'] = {}
num_syn['CA1']['Neurogliaform']['Exc']['lacunosum_moleculare'] = {}

num_syn['CA1']['Neurogliaform']['Inh'] = {}
num_syn['CA1']['Neurogliaform']['Inh']['oriensDistal'] = {}
num_syn['CA1']['Neurogliaform']['Inh']['oriensProximal'] = {}
num_syn['CA1']['Neurogliaform']['Inh']['pyramidale'] = {}
num_syn['CA1']['Neurogliaform']['Inh']['radiatum'] = {}
num_syn['CA1']['Neurogliaform']['Inh']['lacunosum_moleculare'] = {}

def CA1_Neurogliaform(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        num_syn['CA1']['Neurogliaform']['Exc']['oriensDistal'][ID] = 0  #int(np.round(proportion_distal * L_CA1NG_SLM * density_CA1NGexc_SLM))
        num_syn['CA1']['Neurogliaform']['Exc']['oriensProximal'][ID] = 0 #int(np.round(proportion_proximal * L_CA1NG_SLM * density_CA1NGexc_SLM)) 
        num_syn['CA1']['Neurogliaform']['Exc']['pyramidale'][ID] = 0
        num_syn['CA1']['Neurogliaform']['Exc']['radiatum'][ID] = 0
        num_syn['CA1']['Neurogliaform']['Exc']['lacunosum_moleculare'][ID] = int(np.round(num_CA1NGexc_SLM))
        
        num_syn['CA1']['Neurogliaform']['Inh']['oriensDistal'][ID] = 0
        num_syn['CA1']['Neurogliaform']['Inh']['oriensProximal'][ID] = 0
        num_syn['CA1']['Neurogliaform']['Inh']['pyramidale'][ID] = 0
        num_syn['CA1']['Neurogliaform']['Inh']['radiatum'][ID] = 0
        num_syn['CA1']['Neurogliaform']['Inh']['lacunosum_moleculare'][ID] = int(np.round(num_CA1NGinh_SLM))
    
calc_num = {}

calc_num['CA1'] = {}
calc_num['CA1']['PC'] = CA1_pyramidalcells
calc_num['CA1']['BC'] = CA1_basketcells
calc_num['CA1']['AAC'] = CA1_AAC
calc_num['CA1']['BCCCK'] = CA1_BCCCK
calc_num['CA1']['Bistratified'] = CA1_Bistratified
calc_num['CA1']['OLM'] = CA1_OLM
calc_num['CA1']['Trilaminar'] = CA1_Trilaminar
calc_num['CA1']['Neurogliaform'] = CA1_Neurogliaform

# End of file
