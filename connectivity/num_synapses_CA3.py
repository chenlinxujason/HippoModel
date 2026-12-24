#############################
# DETERMINE SYNAPSE NUMBERS #
#############################
import numpy as np

### Find the intersection between postsynaptic dendritic and presynaptic axon

num_syn = {}
num_syn['CA3'] = {}

exc_type = {}
exc_type['CA3'] = {}
exc_type['CA3']['PC'] = 'Exc'
exc_type['CA3']['BC'] = 'Inh'
exc_type['CA3']['AAC'] = 'Inh'
exc_type['CA3']['BCCCK'] = 'Inh'
exc_type['CA3']['Bistratified'] = 'Inh'
exc_type['CA3']['OLM'] = 'Inh'
exc_type['CA3']['Trilaminar'] = 'Inh'
exc_type['CA3']['MFA'] = 'Inh'

dend_dist = {}
dend_dist['CA3'] = {}

axon_dist = {}
axon_dist['CA3'] = {}

con_celltypes = {}
con_celltypes['CA3'] = {}
con_celltypes['CA3']['Exc'] = {}
con_celltypes['CA3']['Exc']['oriensDistal'] = ['CA3-PC']
con_celltypes['CA3']['Exc']['oriensProximal'] = ['CA3-PC']
con_celltypes['CA3']['Exc']['pyramidale'] = []
con_celltypes['CA3']['Exc']['lucidum'] = []
con_celltypes['CA3']['Exc']['radiatum'] = ['CA3-PC']
con_celltypes['CA3']['Exc']['lacunosumProximal'] = ['EC-MEC']
con_celltypes['CA3']['Exc']['lacunosumDistal'] = ['EC-LEC']

con_celltypes['CA3']['Inh'] = {}
con_celltypes['CA3']['Inh']['oriensDistal'] = ['CA3-Bistratified', 'CA3-OLM', 'CA3-Trilaminar']
con_celltypes['CA3']['Inh']['oriensProximal'] = ['CA3-Bistratified', 'CA3-OLM', 'CA3-Trilaminar']
con_celltypes['CA3']['Inh']['pyramidale'] = ['CA3-BC', 'CA3-AAC', 'CA3-BCCCK', 'CA3-Bistratified', 'CA3-Trilaminar', 'CA3-MFA']
con_celltypes['CA3']['Inh']['lucidum'] = ['CA3-Bistratified', 'CA3-Trilaminar', 'CA3-MFA']
con_celltypes['CA3']['Inh']['radiatum'] = ['CA3-Bistratified', 'CA3-OLM', 'CA3-Trilaminar', 'CA3-MFA']
con_celltypes['CA3']['Inh']['lacunosumProximal'] = ['CA3-OLM']
con_celltypes['CA3']['Inh']['lacunosumDistal'] = ['CA3-OLM']

receives_mossy_fibers = ["PC", "BC", "AAC", "BCCCK", "Bistratified", "MFA"]

## CA3 interneuron ratio is based on the number of different neuron: Bezaire MJ, Soltesz I. Quantitative assessment of CA1 local circuits: knowledge base for interneuron-pyramidal cell connectivity. Hippocampus. 2013 Sep;23(9):751-85. Use CA1 interneuron number ratio to estimate CA3 synapse ratio
#sum_interneuron = np.sum([3708,927,2368,1545,2117,2117,443]) # 13225
#ratio_BC = 3708 / sum_interneuron # 28%
#ratio_AAC = 927 / sum_interneuron # 7%
#ratio_BCCCK = 2368 / sum_interneuron# 17.9%
#ratio_BisC = 1545 / sum_interneuron# 11.68%
#ratio_OLM = 2117 / sum_interneuron# 16%
#ratio_TL = 2117 / sum_interneuron# 16%
#ratio_MFA = 443 / sum_interneuron# 3.34%

## Excitatory : Inhibitory input to PV+ cell = 88:12, around 7.33 (Microcircuit of Hippocampus, chapter 1 'Connectivity of the hippocampus', table 1); 
ratio_Exc_Inh = 7.33 # use this number instead of ratio of each layer from CA1. Based on CA1 data, the overall ratio within CA1 region is similar as the ratio in each layer. Therefore, we can estimate that each layer in CA3 also similar as 7.33, instead of CA1 (95:5, around 19)


###########################
# CA3 Pyramidal Cells
###########################

# From Cox, B.M., Cox, C.D., Gunn, B.G. et al. Acquisition of temporal order requires an intact CA3 commissural/associational (C/A) feedback system in mice. Commun Biol 2, 251 (2019):
## After 'Unilateral CA3 silencing and temporal order acquisition', it says CA3 receives ~50% of its PC input from the contralateral side via the massive commissural system, (and commissural connections are all generated in SO and SR layers), meaning CA3 → CA3 (commissural) projections (SO, SR layers) only account for 50%.
comm_assoc_ratio = 0.5 
## 10/17/2025 updates: If we include other Exc neuron in SO and SR layer in addition to CA3PC, then we could remove comm_assoc_ratio
## Only apply this ratio for Exc-CA3PC
## Gene: I would keep comm_assoc_ratio only for self-connection (CA3PC-CA3PC, CA1PC-CA1PC), but remove this parameter for other connections. 


# Computing weighted average of spine density
# From A Quantitative Analysis of the Dendritic Organization of Pyramidal Cells in the Rat Hippocampus, 1995;
density_LM = np.array([0.4,0.8,1.72])
percent_LM = np.array([15.7,5.3,2.5])
ave_density_LM = np.sum(density_LM*percent_LM/np.sum(percent_LM)) # 0.63. lacunosum layer, could be SLM and MEC/LEC

density_radiatum = np.array([6.9,2.3,0.03,3.5])
percent_radiatum = np.array([2.7,1.,1.,35.5])
ave_density_radiatum = np.sum(density_radiatum*percent_radiatum/np.sum(percent_radiatum)) # SR = 3.61

density_oriens = np.array([0.64,3.4])
percent_oriens = np.array([3.3,33.])
ave_density_oriens = np.sum(density_oriens*percent_oriens/np.sum(percent_oriens)) # SO = 3.15

# Dendritic length in different strata changes as a function of transverse location
# Data from A quantitative analysis of the dendritic organization of pyramidal cells in the rat hippocampus, 1995
slope_oriens = 4874.8
intercept_oriens = 3242.5 # SO

slope_lucidum = -489.7
intercept_lucidum = 715.6 # SL

slope_radiatum = 15.71
intercept_radiatum = 4445.75 # SR

slope_LM = 4675.37
intercept_LM = -294.58 # SLM, lacunosum layer, could be both SLM and MEC/LEC

## Add CA3 PC SL and SP data
## CA3 dendritic length values are from Hippocampome.org
L_PC_SP = 510.75 

## Spine density 
## Excitatory input that CA3 PC receive from other principale neurons
## SP and SL density are average of SLM, SR, and SO (2.46)
density_PCexc_SP = 2.46 # SP density are average of SLM, SR and SO;   0.7 (perplexity)
density_PCexc_SL = 3.0 # SL density are average of SP and SR;         1.0 (perplexity)

## Inhibitory input that CA3 AAC received from other interneurons
density_PCinh_SP = density_PCexc_SP / ratio_Exc_Inh
density_PCinh_SL = density_PCexc_SL / ratio_Exc_Inh 

# L_CA1PC_SOPro and Dis is from 'Total number and distribution of inhibitory and excitatory synapses on hippocampal CA1 pyramidal cells, 2001'
L_CA1PC_SOPro = 382.8
L_CA1PC_SODis = 3815

# Ratio of oriens distal vs oriens proximal computed based on CA1 pyramidal cell
proportion_distal = L_CA1PC_SODis / (L_CA1PC_SODis + L_CA1PC_SOPro)
proportion_proximal = L_CA1PC_SOPro / (L_CA1PC_SODis + L_CA1PC_SOPro)

dend_dist["CA3"]["PC"] = {}
dend_dist["CA3"]["PC"]['oriensDistal'] = proportion_distal * (intercept_oriens + slope_oriens * 0.5)
dend_dist["CA3"]["PC"]['oriensProximal'] = proportion_proximal * (intercept_oriens + slope_oriens * 0.5)
dend_dist["CA3"]["PC"]['lucidum'] = intercept_lucidum + slope_lucidum * 0.5
dend_dist["CA3"]["PC"]['radiatum'] = intercept_radiatum + slope_radiatum * 0.5
dend_dist["CA3"]["PC"]['lacunosumProximal'] = 0.589 * (intercept_LM + slope_LM * 0.5)
dend_dist["CA3"]["PC"]['lacunosumDistal'] = 0.411 * (intercept_LM + slope_LM * 0.5)

## post - pre - presynaptic layer
## Don't know total dendritic length and spine density of CA3 PC on SLM and LM layers

# Hippocampome.org - synapse probabilities - dendritic and axon lengths
axon_dist['CA3']['PC'] = {}
axon_dist['CA3']['PC']['oriensDistal'] = 5649.89 * proportion_distal
axon_dist['CA3']['PC']['oriensProximal'] = 5649.89 * proportion_proximal
axon_dist['CA3']['PC']['pyramidale'] = 0
axon_dist['CA3']['PC']['lucidum'] = 0
axon_dist['CA3']['PC']['radiatum'] = 4080.88
axon_dist['CA3']['PC']['lacunosumProximal'] = 0
axon_dist['CA3']['PC']['lacunosumDistal'] = 0

num_syn['CA3']['PC'] = {}
num_syn['CA3']['PC']['Exc'] = {}
num_syn['CA3']['PC']['Exc']['oriensDistal'] = {}
num_syn['CA3']['PC']['Exc']['oriensProximal'] = {}
num_syn['CA3']['PC']['Exc']['pyramidale'] = {}
num_syn['CA3']['PC']['Exc']['lucidum'] = {}
num_syn['CA3']['PC']['Exc']['radiatum'] = {}
num_syn['CA3']['PC']['Exc']['lacunosumProximal'] = {}
num_syn['CA3']['PC']['Exc']['lacunosumDistal'] = {}

num_syn['CA3']['PC']['Inh'] = {}
num_syn['CA3']['PC']['Inh']['oriensDistal'] = {}
num_syn['CA3']['PC']['Inh']['oriensProximal'] = {}
num_syn['CA3']['PC']['Inh']['pyramidale'] = {}
num_syn['CA3']['PC']['Inh']['lucidum'] = {}
num_syn['CA3']['PC']['Inh']['radiatum'] = {}
num_syn['CA3']['PC']['Inh']['lacunosumProximal'] = {}
num_syn['CA3']['PC']['Inh']['lacunosumDistal'] = {}

def CA3_pyramidalcells(num_syn, IDs, Locs, map_x_bounds,res):
    for key in map_x_bounds:
        res = len(map_x_bounds[key])
        break

    for ID in IDs:
        yind = int((Locs[ID][1])/res)
        blade = map_x_bounds['map'][-(yind+1)]
        xnorm = 1-np.abs(Locs[ID][0]/blade)

        L_dendrite = {}
        L_dendrite['SLM'] = intercept_LM + slope_LM * xnorm
        L_dendrite['SR'] = intercept_radiatum + slope_radiatum * xnorm
        L_dendrite['SO'] = intercept_oriens + slope_oriens * xnorm
        L_dendrite['SL'] = intercept_lucidum + slope_lucidum * xnorm
        for layer in L_dendrite:
            if L_dendrite[layer] < 0:
                L_dendrite[layer] = 0

        # Gene: Assume equal numbers of LEC and MEC synapses, always 0.5 and 0.5
        # Chenlin: we may also use MEC number and LEC number as ratio (66000/(66000+46000)=0.589, 46000/(66000+46000)=0.411)
        # EC - CA3PC only present at SLM
        num_syn['CA3']['PC']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * L_dendrite['SO'] * ave_density_oriens * comm_assoc_ratio))
        num_syn['CA3']['PC']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * L_dendrite['SO'] * ave_density_oriens * comm_assoc_ratio))
        num_syn['CA3']['PC']['Exc']['pyramidale'][ID] = 0
        num_syn['CA3']['PC']['Exc']['lucidum'][ID] = 0 # DG-GC input calculated separately
        num_syn['CA3']['PC']['Exc']['radiatum'][ID] = int(np.round(L_dendrite['SR'] * ave_density_radiatum * comm_assoc_ratio))
        num_syn['CA3']['PC']['Exc']['lacunosumProximal'][ID] = int(np.round(L_dendrite['SLM'] * ave_density_LM * 0.589))
        num_syn['CA3']['PC']['Exc']['lacunosumDistal'][ID] = int(np.round(L_dendrite['SLM'] * ave_density_LM * 0.411))
        
        num_syn['CA3']['PC']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * L_dendrite['SO'] * ave_density_oriens / ratio_Exc_Inh))
        num_syn['CA3']['PC']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * L_dendrite['SO'] * ave_density_oriens / ratio_Exc_Inh))
        num_syn['CA3']['PC']['Inh']['pyramidale'][ID] = int(np.round(L_PC_SP * density_PCinh_SP))
        num_syn['CA3']['PC']['Inh']['lucidum'][ID] = int(np.round(L_dendrite['SL'] * density_PCinh_SL))
        num_syn['CA3']['PC']['Inh']['radiatum'][ID] = int(np.round(L_dendrite['SR'] * ave_density_radiatum / ratio_Exc_Inh))
        num_syn['CA3']['PC']['Inh']['lacunosumProximal'][ID] = int(np.round(L_dendrite['SLM'] * ave_density_LM / ratio_Exc_Inh * 0.589))
        num_syn['CA3']['PC']['Inh']['lacunosumDistal'][ID] = int(np.round(L_dendrite['SLM'] * ave_density_LM / ratio_Exc_Inh * 0.411))

## --------------------------------------------------------------
## Estimate CA3 PV input
## --------------------------------------------------------------
## Estimate CA3 INs by fixed INH and multiply ratio for Exc.
## From Yao ZB, Li X, Xu ZC. GABAergic and asymmetrical synapses on somata of GABAergic neurons in CA1 and CA3 regions of rat hippocampus. A quantitative electron microscopic analysis. Stroke. 1996 Aug;27(8):1411-5; discussion 1415-6. - On the Soma: CA1 interneurons receive a higher density of excitatory synapses than CA3 interneurons.N_CA1 = 15238 + 1055 = 16293
## From Total number and distributino of inhibitory and excitatory synapses on hippocampal CA1 pyramidal cells, 2001, 

## For CA3, we borrow N_CA1 = 15238 + 1055 = 16293. And, CA3 Exc/Inh ratio R = 7.33; Therefore, the fraction of excitatory vs inhibitory contacts is: 
## pE = R/(1+R) = 0.88; pI = 1/(1+R)=0.12
## Then Exc ≈ 0.88*16293 = 14337; Inh = 0.12*16293 = 1956

#############################
# CA3 Basket Cells
#############################

## Gene: Dendritic lengths, table 3 and 4 from 'Total number and ratio of excitatory and inhibitory synapses converging onto single interneurons of different types in the CA1 area of the rat hippocampus, 1999'
L_BC_MEC = 213.92 # use SLM layer data
L_BC_LEC = 441.74 # use SLM layer data
#L_BC_SR = np.array([255.27,1712.61,401.36])# CA1 number: 2369.24
#L_BC_SO = np.array([21.13,685.81,367.63])# CA1 number: 1074.57

L_BC_SR = 2472.85 # Hippocampome.org
L_BC_SO = 1837.55 # Hippocampome.org
L_BC_SLM = 2535.34 # Hippocampome.org
L_BC_SP = 1052.15 # Hippocampome.org
L_BC_SL = 1494.61 # Hippocampome.org
# sumL = 9392.5

dend_dist["CA3"]["BC"] = {}
dend_dist["CA3"]["BC"]['oriensDistal'] = proportion_distal * np.sum(L_BC_SO)
dend_dist["CA3"]["BC"]['oriensProximal'] = proportion_proximal * np.sum(L_BC_SO)
dend_dist["CA3"]["BC"]['lucidum'] = L_BC_SL
dend_dist["CA3"]["BC"]['radiatum'] = np.sum(L_BC_SR)
dend_dist["CA3"]["BC"]['lacunosumProximal'] = 0.589 * (L_BC_MEC + L_BC_LEC)
dend_dist["CA3"]["BC"]['lacunosumDistal'] = 0.411 * (L_BC_MEC + L_BC_LEC)

## Excitatory input that CA3 BC received from MEC, LEC
## **these unusually high spine densities only occur in a minority of morphologically "spiny" PV cells - 1999 paper
density_BCexc_MEC = 143.44/100 # 1.4344; LM m, lacunosum layer, could be SLM and MEC/LEC
density_BCexc_LEC = 126.75/100 # 1.2675; LM t, lacunosum layer, could be SLM and MEC/LEC

density_BCinh_MEC = 0.1957 # 1.4344 / 7.33; LM m, lacunosum layer, could be SLM and MEC/LEC
density_BCinh_LEC = 0.1729 # 1.2675 / 7.33; LM t, lacunosum layer, could be SLM and MEC/LEC

## Excitatory input that CA3 BC received from PC
#density_BCexc_SR = np.array([444.68,416.01,133.5])/100 # 9.9419
#density_BCexc_SO = np.array([568.45,344.95,325.08])/100 # 12.3848
#density_BCexc_SP = 3.4495 # Gulyas, et.al, 1999 use stratum oriens medium value to represent the missing 'Pyr M' value which is SP 
#density_BCexc_SL = 5.17 # average SR and SP: SO(basal extent)-SP(soma present)-SL(Only specific to CA3)-SR(apical)-SLM
#density_BCexc_SLM = np.array([143.44,126.75])/100 # lacunosum layer, could be SLM and MEC/LEC

## Inhibitory input: direct reported from Gulyas 1999 paper, borrowed from CA1
#density_BCinh_SR = 0.6794
#density_BCinh_SP = 0.1613 # Gulyas, et.al, 1999 use stratum oriens medium value to represent the missing 'Pyr M' value which is SP 
#density_BCinh_SO = 0.8378
#density_BCinh_SL = 0.42 # average SR and SP
#density_BCinh_SLM = 0.5686 # lacunosum layer, could be SLM and MEC/LEC, np.array([27.89,28.97])/100


## ## PV: numEXC = 14337; numINH = 1956

num_CA3BCexc_SR = 3775 # 14337 * (2472.85/9392.5) = 3775
num_CA3BCexc_SO = 2805 # 14337 * (1837.55/9392.5) = 2805
num_CA3BCexc_SP = 1606 # 14337 * (1052.15/9392.5) = 1605
num_CA3BCexc_SL = 2281 # 14337 * (1494.61/9392.5) = 2281
num_CA3BCexc_SLM = 3870 # 14337 * (2535.34/9392.5) = 3868

num_CA3BCinh_SR = 515 # 1956 * (2472.85/9392.5) = 514
num_CA3BCinh_SO = 383 # 1956 * (1837.55/9392.5) = 383
num_CA3BCinh_SP = 219 # 1956 * (1052.15/9392.5) = 219
num_CA3BCinh_SL = 311 # 1956 * (1494.61/9392.5) = 311
num_CA3BCinh_SLM = 528 # 1956 * (2535.34/9392.5) = 528

# Hippocampome.org - synapse probabilities - dendritic and axon lengths
axon_dist['CA3']['BC'] = {}
axon_dist['CA3']['BC']['oriensDistal'] = 0
axon_dist['CA3']['BC']['oriensProximal'] = 0
axon_dist['CA3']['BC']['pyramidale'] =  12728.14
axon_dist['CA3']['BC']['lucidum'] = 0
axon_dist['CA3']['BC']['radiatum'] = 0
axon_dist['CA3']['BC']['lacunosumProximal'] = 0
axon_dist['CA3']['BC']['lacunosumDistal'] = 0

# post(CA3BC) - pre
## Find the intersection between postsynaptic dendritic and presynaptic axon

num_syn['CA3']['BC'] = {}
num_syn['CA3']['BC']['Exc'] = {}
num_syn['CA3']['BC']['Exc']['oriensDistal'] = {}
num_syn['CA3']['BC']['Exc']['oriensProximal'] = {}
num_syn['CA3']['BC']['Exc']['pyramidale'] = {}
num_syn['CA3']['BC']['Exc']['lucidum'] = {}
num_syn['CA3']['BC']['Exc']['radiatum'] = {}
num_syn['CA3']['BC']['Exc']['lacunosumProximal'] = {}
num_syn['CA3']['BC']['Exc']['lacunosumDistal'] = {}

num_syn['CA3']['BC']['Inh'] = {}
num_syn['CA3']['BC']['Inh']['oriensDistal'] = {}
num_syn['CA3']['BC']['Inh']['oriensProximal'] = {}
num_syn['CA3']['BC']['Inh']['pyramidale'] = {}
num_syn['CA3']['BC']['Inh']['lucidum'] = {}
num_syn['CA3']['BC']['Inh']['radiatum'] = {}
num_syn['CA3']['BC']['Inh']['lacunosumProximal'] = {}
num_syn['CA3']['BC']['Inh']['lacunosumDistal'] = {}

def CA3_basketcells(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
    
        ## CA3 BC synapses based on total dendritic length * spine density
        #num_syn['CA3']['BC']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * np.sum(L_BC_SO * density_BCexc_SO)))
        #num_syn['CA3']['BC']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * np.sum(L_BC_SO * density_BCexc_SO)))
        #num_syn['CA3']['BC']['Exc']['pyramidale'][ID] = 0
        #num_syn['CA3']['BC']['Exc']['lucidum'][ID] = 0 # DG-GC input calculated separately
        #num_syn['CA3']['BC']['Exc']['radiatum'][ID] = int(np.round(np.sum(L_BC_SR * density_BCexc_SR)))
        #num_syn['CA3']['BC']['Exc']['lacunosumProximal'][ID] = int(np.round(L_BC_MEC * density_BCexc_MEC * 0.589))# L_BC_MEC(Gene) or L_BC_SLM
        #num_syn['CA3']['BC']['Exc']['lacunosumDistal'][ID] = int(np.round(L_BC_LEC * density_BCexc_LEC * 0.411))# L_BC_LEC(Gene) or L_BC_SLM
        
        #num_syn['CA3']['BC']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * np.sum(L_BC_SO * density_BCinh_SO)))
        #num_syn['CA3']['BC']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * np.sum(L_BC_SO * density_BCinh_SO)))
        #num_syn['CA3']['BC']['Inh']['pyramidale'][ID] = int(np.round(L_BC_SP * density_BCinh_SP))
        #num_syn['CA3']['BC']['Inh']['lucidum'][ID] = int(np.round(L_BC_SL * density_BCinh_SL))
        #num_syn['CA3']['BC']['Inh']['radiatum'][ID] = int(np.round(np.sum(L_BC_SR * density_BCinh_SR)))
        #num_syn['CA3']['BC']['Inh']['lacunosumProximal'][ID] = int(np.round(L_BC_MEC * density_BCinh_MEC * 0.589))# L_BC_MEC(Gene) or L_BC_SLM
        #num_syn['CA3']['BC']['Inh']['lacunosumDistal'][ID] = int(np.round(L_BC_LEC * density_BCinh_LEC * 0.411))# L_BC_LEC(Gene) or L_BC_SLM
        
        ## CA3 BC synapses based on direct counted number
        num_syn['CA3']['BC']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA3BCexc_SO)) # Not need to include comm_ratio as this is directly reported number
        num_syn['CA3']['BC']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA3BCexc_SO))# Not need to include comm_ratio as this is directly reported number
        num_syn['CA3']['BC']['Exc']['pyramidale'][ID] = 0
        num_syn['CA3']['BC']['Exc']['lucidum'][ID] = 0 # DG-GC input calculated separately
        num_syn['CA3']['BC']['Exc']['radiatum'][ID] = int(np.round(num_CA3BCexc_SR))# PC-BC then take ratio by dendritic length. Not need to include comm_ratio as this is directly reported number
        #num_syn['CA3']['BC']['Exc']['lacunosumProximal'][ID] = int(np.round(num_CA3BCexc_SLM * 0.589))# x direct number - over estimated
        #num_syn['CA3']['BC']['Exc']['lacunosumDistal'][ID] = int(np.round(num_CA3BCexc_SLM * 0.411))# x dirct number - over estimated
        num_syn['CA3']['BC']['Exc']['lacunosumProximal'][ID] = int(np.round(L_BC_SLM * density_BCexc_MEC * 0.589))# L*spine, or L_BC_MEC
        num_syn['CA3']['BC']['Exc']['lacunosumDistal'][ID] = int(np.round(L_BC_SLM * density_BCexc_LEC * 0.411))# L*spine, or L_BC_LEC
        
        num_syn['CA3']['BC']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA3BCinh_SO))
        num_syn['CA3']['BC']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA3BCinh_SO))
        num_syn['CA3']['BC']['Inh']['pyramidale'][ID] = int(np.round(num_CA3BCinh_SP))
        num_syn['CA3']['BC']['Inh']['lucidum'][ID] = int(np.round(num_CA3BCinh_SL))
        num_syn['CA3']['BC']['Inh']['radiatum'][ID] = int(np.round(num_CA3BCinh_SR))
        #num_syn['CA3']['BC']['Inh']['lacunosumProximal'][ID] = int(np.round(num_CA3BCinh_SLM * 0.589))# direct number
        #num_syn['CA3']['BC']['Inh']['lacunosumDistal'][ID] = int(np.round(num_CA3BCinh_SLM* 0.411))# direct number
        num_syn['CA3']['BC']['Inh']['lacunosumProximal'][ID] = int(np.round(L_BC_SLM * density_BCinh_MEC * 0.589))# L*spine, or L_BC_MEC
        num_syn['CA3']['BC']['Inh']['lacunosumDistal'][ID] = int(np.round(L_BC_SLM * density_BCinh_LEC * 0.411))# L*spine, or L_BC_LEC
        
##################################
# CA3 Axo axonic
##################################

## These data are all AAC, but majority part of AAC are Horizontal AAC. In the furture, we may include both Horizontal AAC and AAC in the connectivity matrix

## From Network state-dependent inhibition of identified hippocampal CA3 axo-axonic cells in vivo, 2013, Supplemental data for Figure 1
#Total_L_AAC = 7941 # microns
#L_AAC_SLM = Total_L_AAC * 0.3466
#L_AAC_SR = Total_L_AAC * 0.01177
#L_AAC_SL = Total_L_AAC * 0.0195
#L_AAC_SP = Total_L_AAC * 0.0492
#L_AAC_SO = Total_L_AAC * 0.4670

## From Hippo.org
L_AAC_SLM = 2011.47
L_AAC_SR = 2010.98
L_AAC_SL = 1855.63
L_AAC_SP = 935.78
L_AAC_SO = 2839.14
#sumL = 9653

dend_dist["CA3"]["AAC"] = {}
dend_dist["CA3"]["AAC"]['oriensDistal'] = proportion_distal * L_AAC_SO
dend_dist["CA3"]["AAC"]['oriensProximal'] = proportion_proximal * L_AAC_SO
dend_dist["CA3"]["AAC"]['lucidum'] = L_AAC_SL
dend_dist["CA3"]["AAC"]['radiatum'] = L_AAC_SR
dend_dist["CA3"]["AAC"]['lacunosumProximal'] = 0.589 * L_AAC_SLM
dend_dist["CA3"]["AAC"]['lacunosumDistal'] = 0.411 * L_AAC_SLM

## CA3 AAC direct counted inputs, from Gulyas, et.al, 1999, Total number and ratio of excitatory and inhibitory synapses converging onto single interneurons of different types in the CA1 area of the rat hippocampus', table 5 total number of synapses include shaft, maybe more accurate, and use proportion of dendritic length as ratio to estimate the number with each layer

## PV: numEXC = 15238; numINH is estimated based on ratio of 7.33 instead of 1055, so numINH = 15238/7.33 = 2078
num_CA3AACexc_SR = 2987 # 14337 * (2010.98/9653)
num_CA3AACexc_SO = 4217 # 14337 * (2839.14/9653)
num_CA3AACexc_SP = 1389 # 14337 * (935.78/9653)
num_CA3AACexc_SL = 2756 # 14337 * (1855.63/9653)
num_CA3AACexc_SLM = 2988 # 14337 * (2011.47/9653)

num_CA3AACinh_SR = 407 # 1956 * (2010.98/9653)
num_CA3AACinh_SO = 575 # 1956 * (2839.14/9653)
num_CA3AACinh_SP = 190 # 1956 * (935.78/9653)
num_CA3AACinh_SL = 376 # 1956 * (1855.63/9653)
num_CA3AACinh_SLM = 408 # 1956 * (2011.47/9653)


## From Total number and ratio of excitatory and inhibitory synapses converging onto single interneurons of different types in the CA1 area of the rat hippocampus, 1999. table 4. We borrow CA1 number for CA3, and use PV(BC) data for AAC since AAC also express PV+. Also using spine density changes based on DG GC data

## Excitatory input that CA3 AAC received from PC
## **these unusually high spine densities only occur in a minority of morphologically "spiny" PV cells - 1999 paper
#density_AACexc_SO = (568.45*21.13 + 344.95*685.81 + 325.08*367.63)/(21.13 + 685.81 + 367.63)/100 # 3.425
#density_AACexc_SP = 3.4495 # Gulyas, et.al, 1999 use stratum oriens medium value to represent the missing 'Pyr M' value which is SP 
#density_AACexc_SR = (444.68 + 416.01 + 133.5)/100
#density_AACexc_SL = 5.17 # average SR and SP: SO(basal extent)-SP(soma present)-SL(Only specific to CA3)-SR(apical)-SLM
#density_AACexc_SLM = (143.44*213.92 + 126.75*441.74)/(213.92 + 441.74)/100

## Inhibitory input that CA3 AAC received from other interneurons
## CA3 AAC soma span across SP and SO ('Interneurons of the hippocampus.Freund TF, Buzsaki G', fig 2)
#density_AACinh_SR = density_AACexc_SR / ratio_Exc_Inh
#density_AACinh_SO = density_AACexc_SO / ratio_Exc_Inh
#density_AACinh_SP = 0.1613 # Gulyas, et.al, 1999 use stratum oriens medium value to represent the missing 'Pyr M' value which is SP 
#density_AACinh_SL = density_AACexc_SL / ratio_Exc_Inh
#density_AACinh_SLM = density_AACexc_SLM / ratio_Exc_Inh

## *Excitatory inputs are estimated based on directly reported INH synapse number. Using ratio of 7.3
#density_AACexc_SR = 4.95 #9.9419 #  BC SR data; 2 (perplexity make up number)
#density_AACexc_SO = 6.12 #12.3848 # BC SO data; 1.5 (perplexity make up number)
#density_AACexc_SP = 1.17 #3.4495 # Gulyas, et.al, 1999 use stratum oriens medium value to represent the missing 'Pyr M' value which is SP 
#density_AACexc_SL = 3.0
#density_AACexc_SLM = 4.15

## Inhibitory input: direct reported from Gulyas 1999 paper, borrowed from CA1
#density_AACinh_SR = 0.6794
#density_AACinh_SP = 0.1613 # Gulyas, et.al, 1999 use stratum oriens medium value to represent the missing 'Pyr M' value which is SP 
#density_AACinh_SO = 0.8378
#density_AACinh_SL = 0.42 # average SR and SP
#density_AACinh_SLM = 0.5686 # lacunosum layer, could be SLM and MEC/LEC, np.array([27.89,28.97])/100

# Hippocampome.org - synapse probabilities - dendritic and axon lengths
axon_dist['CA3']['AAC'] = {}
axon_dist['CA3']['AAC']['oriensDistal'] = 0
axon_dist['CA3']['AAC']['oriensProximal'] = 0
axon_dist['CA3']['AAC']['pyramidale'] =  9800.52
axon_dist['CA3']['AAC']['lucidum'] = 0
axon_dist['CA3']['AAC']['radiatum'] = 0
axon_dist['CA3']['AAC']['lacunosumProximal'] = 0
axon_dist['CA3']['AAC']['lacunosumDistal'] = 0

# post(AAC) - pre
## Find the intersection between postsynaptic dendritic and presynaptic axon

num_syn['CA3']['AAC'] = {}
num_syn['CA3']['AAC']['Exc'] = {}
num_syn['CA3']['AAC']['Exc']['oriensDistal'] = {}
num_syn['CA3']['AAC']['Exc']['oriensProximal'] = {}
num_syn['CA3']['AAC']['Exc']['pyramidale'] = {}
num_syn['CA3']['AAC']['Exc']['lucidum'] = {}
num_syn['CA3']['AAC']['Exc']['radiatum'] = {}
num_syn['CA3']['AAC']['Exc']['lacunosumProximal'] = {}
num_syn['CA3']['AAC']['Exc']['lacunosumDistal'] = {}

num_syn['CA3']['AAC']['Inh'] = {}
num_syn['CA3']['AAC']['Inh']['oriensDistal'] = {}
num_syn['CA3']['AAC']['Inh']['oriensProximal'] = {}
num_syn['CA3']['AAC']['Inh']['pyramidale'] = {}
num_syn['CA3']['AAC']['Inh']['lucidum'] = {}
num_syn['CA3']['AAC']['Inh']['radiatum'] = {}
num_syn['CA3']['AAC']['Inh']['lacunosumProximal'] = {}
num_syn['CA3']['AAC']['Inh']['lacunosumDistal'] = {}

def CA3_AAC(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        ## CA3 AAC synapses based on total dendritic length * spine density
        #num_syn['CA3']['AAC']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * np.sum(L_AAC_SO * density_AACexc_SO)))
        #num_syn['CA3']['AAC']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * np.sum(L_AAC_SO * density_AACexc_SO)))
        #num_syn['CA3']['AAC']['Exc']['pyramidale'][ID] = 0
        #num_syn['CA3']['AAC']['Exc']['lucidum'][ID] = 0 # DG-GC input calculated separately
        #num_syn['CA3']['AAC']['Exc']['radiatum'][ID] = int(np.round(L_AAC_SR * density_AACexc_SR))
        #num_syn['CA3']['AAC']['Exc']['lacunosumProximal'][ID] = int(np.round(L_AAC_SLM * density_BCexc_MEC * 0.589))# L*spine,borrow BC number
        #num_syn['CA3']['AAC']['Exc']['lacunosumDistal'][ID] = int(np.round(L_AAC_SLM * density_BCexc_MEC * 0.411))# L*spine,borrow BC number
        
        #num_syn['CA3']['AAC']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * L_AAC_SO * density_AACinh_SO))
        #num_syn['CA3']['AAC']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * L_AAC_SO * density_AACinh_SO))
        #num_syn['CA3']['AAC']['Inh']['pyramidale'][ID] = int(np.round(L_AAC_SP * density_AACinh_SP))
        #num_syn['CA3']['AAC']['Inh']['lucidum'][ID] = int(np.round(L_AAC_SL * density_AACinh_SL))
        #num_syn['CA3']['AAC']['Inh']['radiatum'][ID] = int(np.round(L_AAC_SR * density_AACinh_SR))
        #num_syn['CA3']['AAC']['Inh']['lacunosumProximal'][ID] = int(np.round(L_AAC_SLM * density_BCinh_MEC * 0.589))# L*spine,borrow BC number
        #num_syn['CA3']['AAC']['Inh']['lacunosumDistal'][ID] = int(np.round(L_AAC_SLM * density_BCinh_LEC * 0.411))# L*spine,borrow BC number
        
        ## CA3 AAC synapses based on direct count
        num_syn['CA3']['AAC']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA3AACexc_SO))
        num_syn['CA3']['AAC']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA3AACexc_SO))
        num_syn['CA3']['AAC']['Exc']['pyramidale'][ID] = 0
        num_syn['CA3']['AAC']['Exc']['lucidum'][ID] = 0 # DG-GC input calculated separately
        num_syn['CA3']['AAC']['Exc']['radiatum'][ID] = int(np.round(num_CA3AACexc_SR))
        #num_syn['CA3']['AAC']['Exc']['lacunosumProximal'][ID] = int(np.round(num_CA3AACexc_SLM * 0.589))# direct number
        #num_syn['CA3']['AAC']['Exc']['lacunosumDistal'][ID] = int(np.round(num_CA3AACexc_SLM * 0.411))# direct number
        num_syn['CA3']['AAC']['Exc']['lacunosumProximal'][ID] = int(np.round(L_AAC_SLM * density_BCexc_MEC * 0.589))# L*spine,borrow BC number
        num_syn['CA3']['AAC']['Exc']['lacunosumDistal'][ID] = int(np.round(L_AAC_SLM * density_BCexc_LEC * 0.411))# L*spine,borrow BC number

        
        num_syn['CA3']['AAC']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA3AACinh_SO))
        num_syn['CA3']['AAC']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA3AACinh_SO))
        num_syn['CA3']['AAC']['Inh']['pyramidale'][ID] = int(np.round(num_CA3AACinh_SP))
        num_syn['CA3']['AAC']['Inh']['lucidum'][ID] = int(np.round(num_CA3AACinh_SL))
        num_syn['CA3']['AAC']['Inh']['radiatum'][ID] = int(np.round(num_CA3AACinh_SR))
        #num_syn['CA3']['AAC']['Inh']['lacunosumProximal'][ID] = int(np.round(num_CA3AACinh_SLM * 0.589))# direct number
        #num_syn['CA3']['AAC']['Inh']['lacunosumDistal'][ID] = int(np.round(num_CA3AACinh_SLM * 0.411))# direct number
        num_syn['CA3']['AAC']['Inh']['lacunosumProximal'][ID] = int(np.round(L_AAC_SLM * density_BCinh_MEC * 0.589))# L*spine,borrow BC number
        num_syn['CA3']['AAC']['Inh']['lacunosumDistal'][ID] = int(np.round(L_AAC_SLM * density_BCinh_LEC * 0.411))# L*spine,borrow BC number

#############################
# CA3 BCCCK (BCCCK)
#############################

## From 'Convergence of excitatory and inhibitory inputs onto CCK-containing basket cells in the CA1 area of the rat hippocampus, Matyas 2004', table 3. They already calculated total number of excitatory (GABA-) and inhibitory (GABA+) input across different layers. Although BCCCK total dendritic length is similar as BC, but the inhibitory synapse ratio is higher than BC

num_CA3BCCCKexc_SLM = 1117 # 684+433
num_CA3BCCCKexc_SR = 2348 # 301+1599+343+105, SR
num_CA3BCCCKexc_SP = 164 # 76+88, SP
num_CA3BCCCKexc_SL = 1256 # average SP and SR
num_CA3BCCCKexc_SO = 1024 # 17+115+407+485, SO

num_CA3BCCCKinh_SLM = 759 # 462+297
num_CA3BCCCKinh_SR = 1073 # 65+641+215+152, SR
num_CA3BCCCKinh_SP = 271 # 105+166, SP
num_CA3BCCCKinh_SL = 672 # average SP and SR
num_CA3BCCCKinh_SO = 394 # 28+86+149+131, SO

# Hippocampome.org - synapse probabilities - dendritic and axon lengths
axon_dist['CA3']['BCCCK'] = {}
axon_dist['CA3']['BCCCK']['oriensDistal'] = 0
axon_dist['CA3']['BCCCK']['oriensProximal'] = 0
axon_dist['CA3']['BCCCK']['pyramidale'] =  23482.04
axon_dist['CA3']['BCCCK']['lucidum'] = 0
axon_dist['CA3']['BCCCK']['radiatum'] = 0
axon_dist['CA3']['BCCCK']['lacunosumProximal'] = 0
axon_dist['CA3']['BCCCK']['lacunosumDistal'] = 0

num_syn['CA3']['BCCCK'] = {}
num_syn['CA3']['BCCCK']['Exc'] = {}
num_syn['CA3']['BCCCK']['Exc']['oriensDistal'] = {}
num_syn['CA3']['BCCCK']['Exc']['oriensProximal'] = {}
num_syn['CA3']['BCCCK']['Exc']['pyramidale'] = {}
num_syn['CA3']['BCCCK']['Exc']['lucidum'] = {}
num_syn['CA3']['BCCCK']['Exc']['radiatum'] = {}
num_syn['CA3']['BCCCK']['Exc']['lacunosumProximal'] = {}
num_syn['CA3']['BCCCK']['Exc']['lacunosumDistal'] = {}

num_syn['CA3']['BCCCK']['Inh'] = {}
num_syn['CA3']['BCCCK']['Inh']['oriensDistal'] = {}
num_syn['CA3']['BCCCK']['Inh']['oriensProximal'] = {}
num_syn['CA3']['BCCCK']['Inh']['pyramidale'] = {}
num_syn['CA3']['BCCCK']['Inh']['lucidum'] = {}
num_syn['CA3']['BCCCK']['Inh']['radiatum'] = {}
num_syn['CA3']['BCCCK']['Inh']['lacunosumProximal'] = {}
num_syn['CA3']['BCCCK']['Inh']['lacunosumDistal'] = {}

def CA3_BCCCK(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        num_syn['CA3']['BCCCK']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA3BCCCKexc_SO))
        num_syn['CA3']['BCCCK']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA3BCCCKexc_SO))
        num_syn['CA3']['BCCCK']['Exc']['pyramidale'][ID] = 0
        num_syn['CA3']['BCCCK']['Exc']['lucidum'][ID] = 0 # DG-GC input calculated separately
        num_syn['CA3']['BCCCK']['Exc']['radiatum'][ID] = int(np.round(num_CA3BCCCKexc_SR))
        num_syn['CA3']['BCCCK']['Exc']['lacunosumProximal'][ID] = 0
        num_syn['CA3']['BCCCK']['Exc']['lacunosumDistal'][ID] = 0
        
        num_syn['CA3']['BCCCK']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA3BCCCKinh_SO))
        num_syn['CA3']['BCCCK']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA3BCCCKinh_SO))
        num_syn['CA3']['BCCCK']['Inh']['pyramidale'][ID] = num_CA3BCCCKinh_SP
        num_syn['CA3']['BCCCK']['Inh']['lucidum'][ID] = num_CA3BCCCKinh_SL
        num_syn['CA3']['BCCCK']['Inh']['radiatum'][ID] = int(np.round(num_CA3BCCCKexc_SR))
        num_syn['CA3']['BCCCK']['Inh']['lacunosumProximal'][ID] = int(np.round(num_CA3BCCCKinh_SLM * 0.589))
        num_syn['CA3']['BCCCK']['Inh']['lacunosumDistal'][ID] = int(np.round(num_CA3BCCCKinh_SLM * 0.411))

#############################
# CA3 Bistratified
#############################

# Dendritic lengths in um, Hippocampome.org
L_BisC_SR = 2975.28
L_BisC_SO = 1773.22
L_BisC_SP = 709.58
L_BisC_SL = 2072.96
#sumL = 7531.04

dend_dist["CA3"]["BisC"] = {}
dend_dist["CA3"]["BisC"]['oriensDistal'] = proportion_distal * L_BisC_SO
dend_dist["CA3"]["BisC"]['oriensProximal'] = proportion_proximal * L_BisC_SO
dend_dist["CA3"]["BisC"]['lucidum'] = L_BisC_SL
dend_dist["CA3"]["BisC"]['radiatum'] = L_BisC_SR
dend_dist["CA3"]["BisC"]['lacunosumDistal'] = 0
dend_dist["CA3"]["BisC"]['lacunosumProximal'] = 0

## From Total number and ratio of excitatory and inhibitory synapses converging onto single interneurons of different types in the CA1 area of the rat hippocampus, 1999, table 4. We borrow CA1 number for CA3, use PV data since BisC also express PV

## Excitatory inputs are estimated based on directly reported INH synapse number. Using ratio of 7.3
#density_BisCexc_SR = 4.95 #9.9419 #  BC SR data; 2 (perplexity make up number)
#density_BisCexc_SO = 6.12 #12.3848 # BC SO data; 1.5 (perplexity make up number)
#density_BisCexc_SP = 1.17 #3.4495 # Gulyas, et.al, 1999 use stratum oriens medium value to represent the missing 'Pyr M' value which is SP 
#density_BisCexc_SL = 3.0 #5.17 # average SR and SP from BC data;  0.6 (perplexity make up number)

## Inh: direct reported from Gulyas 1999 paper, borrowed from CA1
#density_BisCinh_SR = 0.6794
#density_BisCinh_SP = 0.1613 # Gulyas, et.al, 1999 use stratum oriens medium value to represent the missing 'Pyr M' value which is SP 
#density_BisCinh_SO = 0.8378
#density_BisCinh_SL = 0.42 # average SR and SP

## CA3 BisC direct counted inputs, from Gulyas, et.al, 1999, Total number and ratio of excitatory and inhibitory synapses converging onto single interneurons of different types in the CA1 area of the rat hippocampus', table 5 total number of synapses include shaft, maybe more accurate, and use proportion of dendritic length as ratio to estimate the number with each layer

## PV: numEXC = 15238; numINH is estimated based on ratio of 7.33 instead of 1055, so numINH = 15238/7.33 = 2078

num_CA3BisCexc_SR = 5664 # 14337 * (2975.28/7531.04)
num_CA3BisCexc_SO = 3376 # 14337 * (1773.22/7531.04)
num_CA3BisCexc_SP = 1350 # 14337 * (709.58/7531.04)
num_CA3BisCexc_SL = 3946 # 14337 * (2072.96/7531.04)

num_CA3BisCinh_SR = 773 # 1956 * (2975.28/7531.04)
num_CA3BisCinh_SO = 461 # 1956 * (1773.22/7531.04)
num_CA3BisCinh_SP = 184 # 1956 * (709.58/7531.04)
num_CA3BisCinh_SL = 538 # 1956 * (2072.96/7531.04)

# Hippocampome.org - synapse probabilities - dendritic and axon lengths
axon_dist['CA3']['Bistratified'] = {}
axon_dist['CA3']['Bistratified']['oriensDistal'] = 15365.97 * proportion_distal
axon_dist['CA3']['Bistratified']['oriensProximal'] = 15365.97 * proportion_proximal
axon_dist['CA3']['Bistratified']['pyramidale'] =  9798.97
axon_dist['CA3']['Bistratified']['lucidum'] = 4748.53
axon_dist['CA3']['Bistratified']['radiatum'] = 5885.90
axon_dist['CA3']['Bistratified']['lacunosumProximal'] = 0
axon_dist['CA3']['Bistratified']['lacunosumDistal'] = 0

## post - pre - presynaptic layer
## Find the intersection between postsynaptic dendritic and presynaptic axon

num_syn['CA3']['Bistratified'] = {}
num_syn['CA3']['Bistratified']['Exc'] = {}
num_syn['CA3']['Bistratified']['Exc']['oriensDistal'] = {}
num_syn['CA3']['Bistratified']['Exc']['oriensProximal'] = {}
num_syn['CA3']['Bistratified']['Exc']['pyramidale'] = {}
num_syn['CA3']['Bistratified']['Exc']['lucidum'] = {}
num_syn['CA3']['Bistratified']['Exc']['radiatum'] = {}
num_syn['CA3']['Bistratified']['Exc']['lacunosumProximal'] = {}
num_syn['CA3']['Bistratified']['Exc']['lacunosumDistal'] = {}

num_syn['CA3']['Bistratified']['Inh'] = {}
num_syn['CA3']['Bistratified']['Inh']['oriensDistal'] = {}
num_syn['CA3']['Bistratified']['Inh']['oriensProximal'] = {}
num_syn['CA3']['Bistratified']['Inh']['pyramidale'] = {}
num_syn['CA3']['Bistratified']['Inh']['lucidum'] = {}
num_syn['CA3']['Bistratified']['Inh']['radiatum'] = {}
num_syn['CA3']['Bistratified']['Inh']['lacunosumProximal'] = {}
num_syn['CA3']['Bistratified']['Inh']['lacunosumDistal'] = {}

def CA3_Bistratified(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        ## CA3 BisC synapses based on total dendritic length * spine density
        #num_syn['CA3']['Bistratified']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * L_BisC_SO * density_BisCexc_SO))
        #num_syn['CA3']['Bistratified']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * L_BisC_SO * density_BisCexc_SO))
        #num_syn['CA3']['Bistratified']['Exc']['pyramidale'][ID] = 0
        #num_syn['CA3']['Bistratified']['Exc']['lucidum'][ID] = 0 # DG-GC input calculated separately
        #num_syn['CA3']['Bistratified']['Exc']['radiatum'][ID] = int(np.round(L_BisC_SR * density_BisCexc_SR))
        #num_syn['CA3']['Bistratified']['Exc']['lacunosumProximal'][ID] = 0
        #num_syn['CA3']['Bistratified']['Exc']['lacunosumDistal'][ID] = 0
        
        #num_syn['CA3']['Bistratified']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * L_BisC_SO * density_BisCinh_SO))
        #num_syn['CA3']['Bistratified']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * L_BisC_SO * density_BisCinh_SO))
        #num_syn['CA3']['Bistratified']['Inh']['pyramidale'][ID] = int(np.round(L_BisC_SP * density_BisCinh_SP))
        #num_syn['CA3']['Bistratified']['Inh']['lucidum'][ID] = int(np.round(L_BisC_SL * density_BisCinh_SL))
        #num_syn['CA3']['Bistratified']['Inh']['radiatum'][ID] = int(np.round(L_BisC_SR * density_BisCinh_SR))
        #num_syn['CA3']['Bistratified']['Inh']['lacunosumProximal'][ID] = 0
        #num_syn['CA3']['Bistratified']['Inh']['lacunosumDistal'][ID] = 0
        
        ## CA3 BisC synapses based on direct counted number
        num_syn['CA3']['Bistratified']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA3BisCexc_SO))
        num_syn['CA3']['Bistratified']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA3BisCexc_SO))
        num_syn['CA3']['Bistratified']['Exc']['pyramidale'][ID] = 0
        num_syn['CA3']['Bistratified']['Exc']['lucidum'][ID] = 0 # DG-GC input calculated separately
        num_syn['CA3']['Bistratified']['Exc']['radiatum'][ID] = int(np.round(num_CA3BisCexc_SR))
        num_syn['CA3']['Bistratified']['Exc']['lacunosumProximal'][ID] = 0
        num_syn['CA3']['Bistratified']['Exc']['lacunosumDistal'][ID] = 0
        
        num_syn['CA3']['Bistratified']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA3BisCinh_SO))
        num_syn['CA3']['Bistratified']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA3BisCinh_SO))
        num_syn['CA3']['Bistratified']['Inh']['pyramidale'][ID] = int(np.round(num_CA3BisCinh_SP))
        num_syn['CA3']['Bistratified']['Inh']['lucidum'][ID] = int(np.round(num_CA3BisCinh_SL))
        num_syn['CA3']['Bistratified']['Inh']['radiatum'][ID] = int(np.round(num_CA3BisCinh_SR))
        num_syn['CA3']['Bistratified']['Inh']['lacunosumProximal'][ID] = 0
        num_syn['CA3']['Bistratified']['Inh']['lacunosumDistal'][ID] = 0

#############################
# CA3 OLM
#############################

## From Takács V, Bardóczi Z, Orosz Á, Major A, Tar L, Berki P, Papp P, Mayer MI, Sebők H, Zsolt L, Sos KE, Káli S, Freund TF, Nyiri G. Synaptic and dendritic architecture of different types of hippocampal somatostatin interneurons. PLoS Biol. 2024 Mar 12;22(3):e3002539. - OLM receive 8400 synaptic inputs and 16% are GABAergic. This paper is for mouse hippocampus, but they also mentioned this result can extend to rat.

# Dendritic lengths in um, Hippocampome.org
L_OLM_SO = 6608.54

dend_dist["CA3"]["OLM"] = {}
dend_dist["CA3"]["OLM"]['oriensDistal'] = proportion_distal * L_OLM_SO
dend_dist["CA3"]["OLM"]['oriensProximal'] = proportion_proximal * L_OLM_SO
dend_dist["CA3"]["OLM"]['lucidum'] = 0
dend_dist["CA3"]["OLM"]['radiatum'] = 0
dend_dist["CA3"]["OLM"]['lacunosumProximal'] = 0
dend_dist["CA3"]["OLM"]['lacunosumDistal'] = 0

num_CA3OLMexc_SO = 7056 # 8400*(1-16%)
num_CA3OLMinh_SO = 1344 # 8400*16% 

# Hippocampome.org - synapse probabilities - dendritic and axon lengths
axon_dist['CA3']['OLM'] = {}
axon_dist['CA3']['OLM']['oriensDistal'] = 4338.36 * proportion_distal
axon_dist['CA3']['OLM']['oriensProximal'] = 4338.36 * proportion_proximal
axon_dist['CA3']['OLM']['pyramidale'] =  0
axon_dist['CA3']['OLM']['lucidum'] = 0
axon_dist['CA3']['OLM']['radiatum'] = 2619.83
axon_dist['CA3']['OLM']['lacunosumProximal'] = 5061.67 * 0.589
axon_dist['CA3']['OLM']['lacunosumDistal'] = 5061.67 * 0.411

num_syn['CA3']['OLM'] = {}
num_syn['CA3']['OLM']['Exc'] = {}
num_syn['CA3']['OLM']['Exc']['oriensDistal'] = {}
num_syn['CA3']['OLM']['Exc']['oriensProximal'] = {}
num_syn['CA3']['OLM']['Exc']['pyramidale'] = {}
num_syn['CA3']['OLM']['Exc']['lucidum'] = {}
num_syn['CA3']['OLM']['Exc']['radiatum'] = {}
num_syn['CA3']['OLM']['Exc']['lacunosumProximal'] = {}
num_syn['CA3']['OLM']['Exc']['lacunosumDistal'] = {}

num_syn['CA3']['OLM']['Inh'] = {}
num_syn['CA3']['OLM']['Inh']['oriensDistal'] = {}
num_syn['CA3']['OLM']['Inh']['oriensProximal'] = {}
num_syn['CA3']['OLM']['Inh']['pyramidale'] = {}
num_syn['CA3']['OLM']['Inh']['lucidum'] = {}
num_syn['CA3']['OLM']['Inh']['radiatum'] = {}
num_syn['CA3']['OLM']['Inh']['lacunosumProximal'] = {}
num_syn['CA3']['OLM']['Inh']['lacunosumDistal'] = {}

def CA3_OLM(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        num_syn['CA3']['OLM']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA3OLMexc_SO))
        num_syn['CA3']['OLM']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA3OLMexc_SO))
        num_syn['CA3']['OLM']['Exc']['pyramidale'][ID] = 0
        num_syn['CA3']['OLM']['Exc']['lucidum'][ID] = 0 # DG-GC input calculated separately
        num_syn['CA3']['OLM']['Exc']['radiatum'][ID] = 0
        num_syn['CA3']['OLM']['Exc']['lacunosumProximal'][ID] = 0
        num_syn['CA3']['OLM']['Exc']['lacunosumDistal'][ID] = 0
        
        num_syn['CA3']['OLM']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA3OLMinh_SO))
        num_syn['CA3']['OLM']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA3OLMinh_SO))
        num_syn['CA3']['OLM']['Inh']['pyramidale'][ID] = 0
        num_syn['CA3']['OLM']['Inh']['lucidum'][ID] = 0
        num_syn['CA3']['OLM']['Inh']['radiatum'][ID] = 0
        num_syn['CA3']['OLM']['Inh']['lacunosumProximal'][ID] = 0
        num_syn['CA3']['OLM']['Inh']['lacunosumDistal'][ID] = 0
    
        
#############################
# CA3 Trilaminar
#############################
## (1) We borrow SOM-HS data from Takács V, Bardóczi Z, Orosz Á, Major A, Tar L, Berki P, Papp P, Mayer MI, Sebők H, Zsolt L, Sos KE, Káli S, Freund TF, Nyiri G. Synaptic and dendritic architecture of different types of hippocampal somatostatin interneurons. PLoS Biol. 2024 Mar 12;22(3):e3002539. Reason: Trilaminar neurons’ dendritic pattern is more complex and widespread across hippocampal layers than OLM. HS cells have a larger total number of synapses (~15,600) compared to OLM (~8,400), reflecting their more extensive connectivity.

## (2) We do not have TL data. Previous simulation show TL is too 'excitated' based on spine density*length. Perplexity suggest spine density <0.01/um which is too low, so we could make up a value, 0.5, and use ratio for inh

# Dendritic lengths in um, Hippocampome.org
L_TL_SO = 6941.32

dend_dist["CA3"]["TL"] = {}
dend_dist["CA3"]["TL"]['oriensDistal'] = proportion_distal * L_TL_SO
dend_dist["CA3"]["TL"]['oriensProximal'] = proportion_proximal * L_TL_SO
dend_dist["CA3"]["TL"]['lucidum'] = 0
dend_dist["CA3"]["TL"]['radiatum'] = 0
dend_dist["CA3"]["TL"]['lacunosumProximal'] = 0
dend_dist["CA3"]["TL"]['lacunosumDistal'] = 0

num_CA3TLexc_SO = 3470 # 6941.32*0.5 = 3470
num_CA3TLinh_SO = 473 # 3470/7.33

# Hippocampome.org - synapse probabilities - dendritic and axon lengths
axon_dist['CA3']['Trilaminar'] = {}
axon_dist['CA3']['Trilaminar']['oriensDistal'] = 15795.93 * proportion_distal
axon_dist['CA3']['Trilaminar']['oriensProximal'] = 15795.93 * proportion_proximal
axon_dist['CA3']['Trilaminar']['pyramidale'] =  8290.88
axon_dist['CA3']['Trilaminar']['lucidum'] = 6811.31
axon_dist['CA3']['Trilaminar']['radiatum'] = 15983.35
axon_dist['CA3']['Trilaminar']['lacunosumProximal'] = 0
axon_dist['CA3']['Trilaminar']['lacunosumDistal'] = 0

num_syn['CA3']['Trilaminar'] = {}
num_syn['CA3']['Trilaminar']['Exc'] = {}
num_syn['CA3']['Trilaminar']['Exc']['oriensDistal'] = {}
num_syn['CA3']['Trilaminar']['Exc']['oriensProximal'] = {}
num_syn['CA3']['Trilaminar']['Exc']['pyramidale'] = {}
num_syn['CA3']['Trilaminar']['Exc']['lucidum'] = {}
num_syn['CA3']['Trilaminar']['Exc']['radiatum'] = {}
num_syn['CA3']['Trilaminar']['Exc']['lacunosumProximal'] = {}
num_syn['CA3']['Trilaminar']['Exc']['lacunosumDistal'] = {}

num_syn['CA3']['Trilaminar']['Inh'] = {}
num_syn['CA3']['Trilaminar']['Inh']['oriensDistal'] = {}
num_syn['CA3']['Trilaminar']['Inh']['oriensProximal'] = {}
num_syn['CA3']['Trilaminar']['Inh']['pyramidale'] = {}
num_syn['CA3']['Trilaminar']['Inh']['lucidum'] = {}
num_syn['CA3']['Trilaminar']['Inh']['radiatum'] = {}
num_syn['CA3']['Trilaminar']['Inh']['lacunosumProximal'] = {}
num_syn['CA3']['Trilaminar']['Inh']['lacunosumDistal'] = {}

def CA3_Trilaminar(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        num_syn['CA3']['Trilaminar']['Exc']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA3TLexc_SO))
        num_syn['CA3']['Trilaminar']['Exc']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA3TLexc_SO))
        num_syn['CA3']['Trilaminar']['Exc']['pyramidale'][ID] = 0
        num_syn['CA3']['Trilaminar']['Exc']['lucidum'][ID] = 0 # DG-GC input calculated separately
        num_syn['CA3']['Trilaminar']['Exc']['radiatum'][ID] = 0
        num_syn['CA3']['Trilaminar']['Exc']['lacunosumProximal'][ID] = 0
        num_syn['CA3']['Trilaminar']['Exc']['lacunosumDistal'][ID] = 0
        
        num_syn['CA3']['Trilaminar']['Inh']['oriensDistal'][ID] = int(np.round(proportion_distal * num_CA3TLinh_SO))
        num_syn['CA3']['Trilaminar']['Inh']['oriensProximal'][ID] = int(np.round(proportion_proximal * num_CA3TLinh_SO))
        num_syn['CA3']['Trilaminar']['Inh']['pyramidale'][ID] = 0
        num_syn['CA3']['Trilaminar']['Inh']['lucidum'][ID] = 0
        num_syn['CA3']['Trilaminar']['Inh']['radiatum'][ID] = 0
        num_syn['CA3']['Trilaminar']['Inh']['lacunosumProximal'][ID] = 0
        num_syn['CA3']['Trilaminar']['Inh']['lacunosumDistal'][ID] = 0
    


#############################
# CA3 MFA
#############################

## CA3 MFA express CB1 and CCK, so either CB data or CCK data can be applied. Since CCK data is more specific of BCCCK, I use CB data from Gulyas, et.al, 1999, Total number and ratio of excitatory and inhibitory synapses converging onto single interneurons of different types in the CA1 area of the rat hippocampus', table 5 total number of synapses include shaft, maybe more accurate, and use proportion of dendritic length as ratio to estimate the number with each layer

## PV: numEXC = 2601; numINH = 1237

# Dendritic lengths in um, Hippocampome.org
L_MFA_SR = 3381.49 # radiatum
L_MFA_SL = 797.8 # lucidum
L_MFA_SP = 438.06 # pyramidale
#sumL = 4617.35

dend_dist["CA3"]["MFA"] = {}
dend_dist["CA3"]["MFA"]['oriensDistal'] = 0
dend_dist["CA3"]["MFA"]['oriensProximal'] = 0
dend_dist["CA3"]["MFA"]['lucidum'] = L_MFA_SL
dend_dist["CA3"]["MFA"]['radiatum'] = L_MFA_SR
dend_dist["CA3"]["MFA"]['lacunosumProximal'] = 0
dend_dist["CA3"]["MFA"]['lacunosumDistal'] = 0

num_CA3MFAexc_SR = 1906  # 2601 * (3381.49/4617.35)
num_CA3MFAexc_SL = 449 # 2601 * (797.8/4617.35)
num_CA3MFAexc_SP = 246 # 2601 * (438.06/4617.35)

num_CA3MFAinh_SR = 906 # 1237 * (3381.49/4617.35)
num_CA3MFAinh_SL = 214 # 1237 * (797.8/4617.35)
num_CA3MFAinh_SP = 118 # 1237 * (438.06/4617.35)


# Hippocampome.org - synapse probabilities - dendritic and axon lengths
axon_dist['CA3']['MFA'] = {}
axon_dist['CA3']['MFA']['oriensDistal'] = 0
axon_dist['CA3']['MFA']['oriensProximal'] = 0
axon_dist['CA3']['MFA']['pyramidale'] =  3869.95
axon_dist['CA3']['MFA']['lucidum'] = 6250.20
axon_dist['CA3']['MFA']['radiatum'] = 2817.11
axon_dist['CA3']['MFA']['lacunosumProximal'] = 0
axon_dist['CA3']['MFA']['lacunosumDistal'] = 0

num_syn['CA3']['MFA'] = {}
num_syn['CA3']['MFA']['Exc'] = {}
num_syn['CA3']['MFA']['Exc']['oriensDistal'] = {}
num_syn['CA3']['MFA']['Exc']['oriensProximal'] = {}
num_syn['CA3']['MFA']['Exc']['pyramidale'] = {}
num_syn['CA3']['MFA']['Exc']['lucidum'] = {}
num_syn['CA3']['MFA']['Exc']['radiatum'] = {}
num_syn['CA3']['MFA']['Exc']['lacunosumProximal'] = {}
num_syn['CA3']['MFA']['Exc']['lacunosumDistal'] = {}

num_syn['CA3']['MFA']['Inh'] = {}
num_syn['CA3']['MFA']['Inh']['oriensDistal'] = {}
num_syn['CA3']['MFA']['Inh']['oriensProximal'] = {}
num_syn['CA3']['MFA']['Inh']['pyramidale'] = {}
num_syn['CA3']['MFA']['Inh']['lucidum'] = {}
num_syn['CA3']['MFA']['Inh']['radiatum'] = {}
num_syn['CA3']['MFA']['Inh']['lacunosumProximal'] = {}
num_syn['CA3']['MFA']['Inh']['lacunosumDistal'] = {}

def CA3_MFA(num_syn, IDs, Locs, map_x_bounds, res):
    for ID in IDs:
        num_syn['CA3']['MFA']['Exc']['oriensDistal'][ID] = 0
        num_syn['CA3']['MFA']['Exc']['oriensProximal'][ID] = 0
        num_syn['CA3']['MFA']['Exc']['pyramidale'][ID] = 0
        num_syn['CA3']['MFA']['Exc']['lucidum'][ID] = 0 # DG-GC input calculated separately
        num_syn['CA3']['MFA']['Exc']['radiatum'][ID] = int(np.round(num_CA3MFAexc_SR))
        num_syn['CA3']['MFA']['Exc']['lacunosumProximal'][ID] = 0
        num_syn['CA3']['MFA']['Exc']['lacunosumDistal'][ID] = 0
        
        num_syn['CA3']['MFA']['Inh']['oriensDistal'][ID] = 0
        num_syn['CA3']['MFA']['Inh']['oriensProximal'][ID] = 0
        num_syn['CA3']['MFA']['Inh']['pyramidale'][ID] = int(num_CA3MFAinh_SP)
        num_syn['CA3']['MFA']['Inh']['lucidum'][ID] = int(np.round(num_CA3MFAinh_SL))
        num_syn['CA3']['MFA']['Inh']['radiatum'][ID] = int(np.round(num_CA3MFAinh_SR))
        num_syn['CA3']['MFA']['Inh']['lacunosumProximal'][ID] = 0
        num_syn['CA3']['MFA']['Inh']['lacunosumDistal'][ID] = 0    

##################################
# CA3 Ivy
##################################
# Dendritic lengths in um, Hippocampome.org
#L_Ivy_SR = 1633.73 # radiatum
#L_Ivy_SL = 530.42 # lucidum
#L_Ivy_SP = 693.61 # pyramidale
#L_Ivy_SO = 458.03 # oriens

#density_Ivyexc_SR = 1.0 # no information, just make up
#density_Ivyexc_SP = 1.0 # no information, just make up
#density_Ivyexc_SL = 1.0 # no information, just make up
#density_Ivyexc_SO = 1.0 # no information, just make up


## Inhibitory input that CA3 Ivy received from other interneurons
#density_Ivyinh_SR = density_Ivyexc_SR / ratio_Exc_Inh
#density_Ivyinh_SL = density_Ivyexc_SL / ratio_Exc_Inh
#density_Ivyinh_SP = density_Ivyexc_SP / ratio_Exc_Inh
#density_Ivyinh_SO = density_Ivyexc_SP / ratio_Exc_Inh


calc_num = {}

calc_num['CA3'] = {}
calc_num['CA3']['PC'] = CA3_pyramidalcells
calc_num['CA3']['BC'] = CA3_basketcells
calc_num['CA3']['AAC'] = CA3_AAC
calc_num['CA3']['BCCCK'] = CA3_BCCCK
calc_num['CA3']['Bistratified'] = CA3_Bistratified
calc_num['CA3']['OLM'] = CA3_OLM
calc_num['CA3']['Trilaminar'] = CA3_Trilaminar
calc_num['CA3']['MFA'] = CA3_MFA

# End of file
