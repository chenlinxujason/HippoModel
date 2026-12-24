# -*- coding: utf-8 -*-
"""
Created on Sat May 11 13:23:07 2024

@author: Chenlin Xu (Jason)
"""
# Contains hippocampus discretization info
import settings

# Contains parameters for generating CA3 associational connectivity
import gen_CA3associational as Assoc

# Contains parameters for generating CA3 Schaffer collaterals
import gen_schaffercollaterals as SC

###############################
# GENERATE LOCAL CONNECTIVITY #
###############################
import numpy as np
import matplotlib.pyplot as plt

# [fast] Bit-exact compiled replay of the legacy rejection sampler (see fast_sampler.pyx).
# Falls back to the original pure-Python loop if it cannot be compiled.
try:
    import os as _os, sys as _sys
    _here = _os.path.dirname(_os.path.abspath(__file__))
    if _here not in _sys.path:
        _sys.path.insert(0, _here)
    import pyximport as _pyximport
    _pyximport.install(setup_args={'include_dirs': np.get_include()}, language_level=3)
    import fast_sampler as _fast_sampler
except Exception as _e:
    print("[fast] fast_sampler unavailable, using the original Python loop:", _e)
    _fast_sampler = None

# Assuming Gaussian distributions of axon terminal fields
dist_type = {}
dist_type['EC'] = {}
dist_type['EC']['MEC'] = 'single_gauss'
dist_type['EC']['LEC'] = 'single_gauss'
dist_type['EC']['MEC3'] = 'single_gauss'
dist_type['EC']['LEC3'] = 'single_gauss'

dist_type['DG'] = {}
dist_type['DG']['GC'] = 'single_gauss'
dist_type['DG']['BC'] = 'single_gauss'
dist_type['DG']['AAC'] = 'single_gauss'
dist_type['DG']['HIPP'] = 'single_gauss'
dist_type['DG']['HICAP'] = 'single_gauss'
dist_type['DG']['TML'] = 'single_gauss'
dist_type['DG']['MC'] = 'double_gauss'
dist_type['DG']['MOPP'] = 'single_gauss'
dist_type['DG']['BCCCK'] = 'single_gauss'

dist_type['CA3'] = {}
dist_type['CA3']['PC'] = "skew_normal"
dist_type['CA3']['BC'] = 'single_gauss'
dist_type['CA3']['AAC'] = 'single_gauss'
dist_type['CA3']['BCCCK'] = 'single_gauss'
dist_type['CA3']['Bistratified'] = 'single_gauss'
dist_type['CA3']['OLM'] = 'single_gauss'
dist_type['CA3']['Trilaminar'] = 'single_gauss'
dist_type['CA3']['MFA'] = 'single_gauss'

dist_type['CA1'] = {}
dist_type['CA1']['PC'] = 'single_gauss'
dist_type['CA1']['BC'] = 'single_gauss'
dist_type['CA1']['AAC'] = 'single_gauss'
dist_type['CA1']['BCCCK'] = 'single_gauss'
dist_type['CA1']['Bistratified'] = 'single_gauss'
dist_type['CA1']['OLM'] = 'single_gauss'
dist_type['CA1']['Trilaminar'] = 'single_gauss'
dist_type['CA1']['Neurogliaform'] = 'single_gauss'

############## sigma_y ##############
sigma_y = {}
sigma_y['EC'] = {}
sigma_y['EC']['MEC'] = 0.25 # 1.5 divided by 6, Tamamaki and Nojyo
sigma_y['EC']['LEC'] = 0.25
sigma_y['EC']['MEC3'] = 0.25
sigma_y['EC']['LEC3'] = 0.25

# Sigma y for interneurons besides BC are multiplied by the ratio of the 
# longitudinal / transverse spread of BC because the study only measured transverse radii
sigma_y['DG'] = {}
sigma_y['DG']['GC'] = 0.152 # Patton and McNaughton divide by 6, Bucmkaster and Dudek 1999
sigma_y['DG']['BC'] = 0.215 # Han et al 1993, Sik et al 1997
sigma_y['DG']['AAC'] = 0.121 * 1.43 # Degro et al 2022
sigma_y['DG']['HIPP'] = 0.186 * 1.43 # Degro et al 2022
sigma_y['DG']['HICAP'] = 0.189 * 1.43 # Degro et al 2022
sigma_y['DG']['TML'] = 0.190 * 1.43 # Degro et al 2022
sigma_y['DG']['MC'] = [0.432, 1.265, -1.265] # Buckmaster et al., 1996, std-y, mu-1, mu-2
sigma_y['DG']['MOPP'] = 0.157 * 1.43 # Degro et al 2022
sigma_y['DG']['BCCCK'] = 0.150 *1.43 # Using BC PV+ data


#### CA3 sigma_y ####
sigma_y['CA3'] = {}
sigma_y['CA3']['BC'] = 1.185 / 6 # 0.076 is from 'Halasy et al 1996': filled cells in acute slices (~400 μm thick) and get 456 (septo-temporal, sigma y) x 904 (medio-lateral, sigma x) um, divided by 6 then get 0.076 x 0.151. But these values can be underestimated since filled cells in acute slice will often truncates axons. 
## Another values that more accurate can be found from 'Sik A, Penttonen M, Ylinen A, Buzsáki G. Hippocampal CA1 interneurons: an in vivo intracellular labeling study. J Neurosci. 1995 Oct;15(10):6651-65.', where they filled cells *in vivo, which likely better represent the full axonal field of CA1 basket cells in the intact brain. Sik values (μm² means um x um, y by x): 1140 by 1154 μm² (UR32), 1740 by 1154 μm² (UR80B), 1080 by 940 μm² (M63), 780 by 920 μm² (M69). Average them, we have 1185 um (y) x 1042 um (x)

sigma_y['CA3']['AAC'] = 0.85 / 6 # Li XG, Somogyi P, Tepper JM, Buzsáki G. Axonal and dendritic arborization of an intracellularly labeled chandelier cell in the CA1 region of rat hippocampus. 600(tranverse) x 850 (longitudinal) um
sigma_y['CA3']['BCCCK'] = 1.185 / 6 # Same as CA3 BC
sigma_y['CA3']['Bistratified'] = 1.86 / 6 # Sik A, Penttonen M, Ylinen A, Buzsáki G. Hippocampal CA1 interneurons: an in vivo intracellular labeling study. J Neurosci. 1995 Oct;15(10):6651-65. 1860 um (septo-temporal, y) by 2090 um (medio-lateral or horizontal, x), 1.86
sigma_y['CA3']['OLM'] = 0.84 / 6 # Sik A, Penttonen M, Ylinen A, Buzsáki G. Hippocampal CA1 interneurons: an in vivo intracellular labeling study. J Neurosci. 1995 Oct;15(10):6651-65. 840 um (septo-temporal, y) by 500 um (medio-lateral or horizontal, x)
sigma_y['CA3']['Trilaminar'] = 2.6 / 6 # Sik A, Penttonen M, Ylinen A, Buzsáki G. Hippocampal CA1 interneurons: an in vivo intracellular labeling study. J Neurosci. 1995 Oct;15(10):6651-65.  2600 um (septo-temporal, y) by 2450 um (medio-lateral or horizontal, x)
sigma_y['CA3']['MFA'] = 1.86 / 6 # Use Bistratified data, since CA3 MFA main distribution in stratum lucidum (SL), with branches in SO and SR; not limited to a single CA3 lamella, can extend up to 1 mm or more septotemporally...have axons that are not limited to a single lamella (unlike basket or axo-axonic cells). Instead, their axons can extend over several millimeters in the septotemporal axis.” (Gulyás et al., 1992; Szabó et al., 2017). So CA3 MFA axon cover more area, which is similar as BisC. Unlike Basket neuron, which has more dense, relatively “lamellar” (restricted transverse) axonal arbors

#### CA1 sigma_y ####
sigma_y['CA1'] = {}
sigma_y['CA1']['PC'] = 0.05 # CA1 PYRAMID-PYRAMID CONNECTIONS IN RAT HIPPOCAMPUS IN VITRO: DUAL INTRACELLULAR RECORDINGS WITH BIOCYTIN FILLING
sigma_y['CA1']['BC'] = 1.185 / 6 # 0.076 is from 'Halasy et al 1996': filled cells in acute slices (~400 μm thick) and get 456 (septo-temporal, sigma y) x 904 (medio-lateral, sigma x) um, divided by 6 then get 0.076 x 0.151. But these values can be underestimated since filled cells in acute slice will often truncates axons. 
## Another values that more accurate can be found from 'Sik A, Penttonen M, Ylinen A, Buzsáki G. Hippocampal CA1 interneurons: an in vivo intracellular labeling study. J Neurosci. 1995 Oct;15(10):6651-65.', where they filled cells *in vivo, which likely better represent the full axonal field of CA1 basket cells in the intact brain. Sik values (μm² means um x um, y by x): 1140 by 1154 μm² (UR32), 1740 by 1154 μm² (UR80B), 1080 by 940 μm² (M63), 780 by 920 μm² (M69). Average them, we have 1185 um (y) x 1042 um (x)

sigma_y['CA1']['AAC'] = 0.85 / 6 # Li XG, Somogyi P, Tepper JM, Buzsáki G. Axonal and dendritic arborization of an intracellularly labeled chandelier cell in the CA1 region of rat hippocampus. 600(tranverse) x 850 (longitudinal) um
sigma_y['CA1']['BCCCK'] = 1.185 / 6 # Same as CA1 BC, since  CA1 CCK+ basket cells and parvalbumin (PV)+ basket cells both target the perisomatic region of pyramidal cells, with similar axonal arborization patterns within the stratum pyramidale and adjacent strata
sigma_y['CA1']['Bistratified'] = 1.86 / 6 # Sik A, Penttonen M, Ylinen A, Buzsáki G. Hippocampal CA1 interneurons: an in vivo intracellular labeling study. J Neurosci. 1995 Oct;15(10):6651-65. 1860 um (septo-temporal, y) by 2090 um (medio-lateral or horizontal, x)
sigma_y['CA1']['OLM'] = 0.84 / 6 # Sik A, Penttonen M, Ylinen A, Buzsáki G. Hippocampal CA1 interneurons: an in vivo intracellular labeling study. J Neurosci. 1995 Oct;15(10):6651-65. 840 um (septo-temporal, y) by 500 um (medio-lateral or horizontal, x)
sigma_y['CA1']['Trilaminar'] = 2.6 / 6 # Sik A, Penttonen M, Ylinen A, Buzsáki G. Hippocampal CA1 interneurons: an in vivo intracellular labeling study. J Neurosci. 1995 Oct;15(10):6651-65.  2600 um (septo-temporal, y) by 2450 um (medio-lateral or horizontal, x)
#sigma_y['CA1']['Ivy'] = 1.86 / 6 # Same as CA1 Bistratified, since Ivy cells are abundant and have dense, local axonal arbors, often compared to Bistratified cells
sigma_y['CA1']['Neurogliaform'] = 1.86 / 6 # Same as CA1 Ivy or Bistratified, since Neurogliaform cells have dense, compact axonal clouds, mainly in stratum lacunosum-moleculare, and are often grouped with Ivy cells for their morphological and physiological similarities
#sigma_y['CA1']['SCA'] = 1.86 / 6 # Same as CA1 Bistratified, since SCA cells and bistratified cells both target dendritic domains of pyramidal cells in strata oriens and radiatum, with similar axonal distributions. Their axonal fields are extended but confined within CA1, making bistratified cell data a reasonable estimate.
#sigma_y['CA1']['BP'] = 2.6 / 6 # Back project, same as CA1 Trilaminar, since Back-projection cells have axons that extend into both CA1 and CA3, and sometimes into the subiculum, resembling the long-range axonal projections of trilaminar cells (Sik A, Penttonen M, Ylinen A, Buzsáki G. Hippocampal CA1 interneurons: an in vivo intracellular labeling study. J Neurosci. 1995 Oct;15(10):6651-65.)
#sigma_y['CA1']['PPA'] = 0.84 / 6 # same as CA1 OLM, as both Perforant Path-Associated (PPA) and O-LM cells target the distal dendrites of pyramidal cells in stratum lacunosum-moleculare and have axons that extend along the septo-temporal axis


############## sigma_x ##############
sigma_x = {}
sigma_x['EC'] = {}
sigma_x['EC']['MEC'] = 10.
sigma_x['EC']['LEC'] = 10.
sigma_x['EC']['MEC3'] = 10.
sigma_x['EC']['LEC3'] = 10.

sigma_x['DG'] = {}
sigma_x['DG']['GC'] = 0.333 # Patton and McNaughton divide by 6, Bucmkaster and Dudek 1999
sigma_x['DG']['BC'] = 0.150 # Han et al 1993, Sik et al 1997
sigma_x['DG']['BC'] = 0.150 # Han et al 1993, Sik et al 1997
sigma_x['DG']['AAC'] = 0.121 # Degro et al 2022
sigma_x['DG']['HIPP'] = 0.186 # Degro et al 2022
sigma_x['DG']['HICAP'] = 0.189 # Degro et al 2022
sigma_x['DG']['TML'] = 0.190 # Degro et al 2022
sigma_x['DG']['TML'] = 0.190 # Degro et al 2022
sigma_x['DG']['MC'] = 0.271 # Degro et al 2022
sigma_x['DG']['MOPP'] = 0.157 # Degro et al 2022
sigma_x['DG']['BCCCK'] = 0.150 # Using BC PV+ data


#### CA3 sigma_x ####
sigma_x['CA3'] = {}
sigma_x['CA3']['BC'] = 1.042 / 6 # 0.151 is from 'Halasy et al 1996': filled cells in acute slices (~400 μm thick) and get 456 (septo-temporal, sigma y) x 904 (medio-lateral, sigma x) um, divided by 6 then get 0.076 x 0.151. But these values can be underestimated since filled cells in acute slice will often truncates axons. 
# Another values that more accurate can be found from 'Sik A, Penttonen M, Ylinen A, Buzsáki G. Hippocampal CA1 interneurons: an in vivo intracellular labeling study. J Neurosci. 1995 Oct;15(10):6651-65.', where they filled cells in vivo, which likely better represent the full axonal field of CA1 basket cells in the intact brain. Sik values (μm² means um x um, y by x): 1140 by 1154 μm² (UR32), 1740 by 1154 μm² (UR80B), 1080 by 940 μm² (M63), 780 by 920 μm² (M69). Average them, we have 1185 um (y) x 1042 um (x)

sigma_x['CA3']['AAC'] = 0.6 / 6 # Li XG, Somogyi P, Tepper JM, Buzsáki G. Axonal and dendritic arborization of an intracellularly labeled chandelier cell in the CA1 region of rat hippocampus. 600(tranverse) x 850 (longitudinal) um
sigma_x['CA3']['BCCCK'] = 1.042 / 6 # Same as CA3 BC
sigma_x['CA3']['Bistratified'] = 2.09 / 6 # Sik A, Penttonen M, Ylinen A, Buzsáki G. Hippocampal CA1 interneurons: an in vivo intracellular labeling study. J Neurosci. 1995 Oct;15(10):6651-65. 1860 um (septo-temporal, y) by 2090 um (medio-lateral or horizontal, x), 2.09
sigma_x['CA3']['OLM'] = 0.5 / 6 # Sik A, Penttonen M, Ylinen A, Buzsáki G. Hippocampal CA1 interneurons: an in vivo intracellular labeling study. J Neurosci. 1995 Oct;15(10):6651-65. 840 um (septo-temporal, y) by 500 um (medio-lateral or horizontal, x)
sigma_x['CA3']['Trilaminar'] = 2.45 / 6 # Sik A, Penttonen M, Ylinen A, Buzsáki G. Hippocampal CA1 interneurons: an in vivo intracellular labeling study. J Neurosci. 1995 Oct;15(10):6651-65.  2600 um (septo-temporal, y) by 2450 um (medio-lateral or horizontal, x)
sigma_x['CA3']['MFA'] = 2.09 / 6 # Use Bistratified data, since CA3 MFA main distribution in stratum lucidum (SL), with branches in SO and SR; not limited to a single CA3 lamella, can extend up to 1 mm or more septotemporally...have axons that are not limited to a single lamella (unlike basket or axo-axonic cells). Instead, their axons can extend over several millimeters in the septotemporal axis.” (Gulyás et al., 1992; Szabó et al., 2017). So CA3 MFA axon cover more area, which is similar as BisC. Unlike Basket neuron, which has more dense, relatively “lamellar” (restricted transverse) axonal arbors


#### CA1 sigma_x ####
sigma_x['CA1'] = {}
sigma_x['CA1']['PC'] = 0.05 # CA1 PYRAMID-PYRAMID CONNECTIONS IN RAT HIPPOCAMPUS IN VITRO: DUAL INTRACELLULAR RECORDINGS WITH BIOCYTIN FILLING
sigma_x['CA1']['BC'] = 1.042 / 6 # 0.151 is from 'Halasy et al 1996': filled cells in acute slices (~400 μm thick) and get 456 (septo-temporal, sigma y) x 904 (medio-lateral, sigma x) um, divided by 6 then get 0.076 x 0.151. But these values can be underestimated since filled cells in acute slice will often truncates axons. 
# Another values that more accurate can be found from 'Sik A, Penttonen M, Ylinen A, Buzsáki G. Hippocampal CA1 interneurons: an in vivo intracellular labeling study. J Neurosci. 1995 Oct;15(10):6651-65.', where they filled cells in vivo, which likely better represent the full axonal field of CA1 basket cells in the intact brain. Sik values (μm² means um x um, y by x): 1140 by 1154 μm² (UR32), 1740 by 1154 μm² (UR80B), 1080 by 940 μm² (M63), 780 by 920 μm² (M69). Average them, we have 1185 um (y) x 1042 um (x)

sigma_x['CA1']['AAC'] = 0.6 / 6 # Li XG, Somogyi P, Tepper JM, Buzsáki G. Axonal and dendritic arborization of an intracellularly labeled chandelier cell in the CA1 region of rat hippocampus. 600(tranverse) x 850 (longitudinal) um
sigma_x['CA1']['BCCCK'] = 1.042 / 6 # Same as CA3 BC
sigma_x['CA1']['Bistratified'] = 2.09 / 6 # Sik A, Penttonen M, Ylinen A, Buzsáki G. Hippocampal CA1 interneurons: an in vivo intracellular labeling study. J Neurosci. 1995 Oct;15(10):6651-65. 1860 um (septo-temporal, y) by 2090 um (medio-lateral or horizontal, x)
sigma_x['CA1']['OLM'] = 0.5 / 6 # Sik A, Penttonen M, Ylinen A, Buzsáki G. Hippocampal CA1 interneurons: an in vivo intracellular labeling study. J Neurosci. 1995 Oct;15(10):6651-65. 840 um (septo-temporal, y) by 500 um (medio-lateral or horizontal, x)
sigma_x['CA1']['Trilaminar'] = 2.45 / 6 # Sik A, Penttonen M, Ylinen A, Buzsáki G. Hippocampal CA1 interneurons: an in vivo intracellular labeling study. J Neurosci. 1995 Oct;15(10):6651-65.  2600 um (septo-temporal, y) by 2450 um (medio-lateral or horizontal, x)
#sigma_y['CA1']['Ivy'] = 2.09 / 6 # Same as CA1 Bistratified, since Ivy cells are abundant and have dense, local axonal arbors, often compared to Bistratified cells
sigma_x['CA1']['Neurogliaform'] = 2.09 / 6 # Same as CA1 Ivy or Bistratified, since Neurogliaform cells have dense, compact axonal clouds, mainly in stratum lacunosum-moleculare, and are often grouped with Ivy cells for their morphological and physiological similarities
#sigma_x['CA1']['SCA'] = 2.09 / 6 # Same as CA1 Bistratified, since SCA cells and bistratified cells both target dendritic domains of pyramidal cells in strata oriens and radiatum, with similar axonal distributions. Their axonal fields are extended but confined within CA1, making bistratified cell data a reasonable estimate.
#sigma_x['CA1']['BP'] = 2.45 / 6 # Back project, same as CA1 Trilaminar, since Back-projection cells have axons that extend into both CA1 and CA3, and sometimes into the subiculum, resembling the long-range axonal projections of trilaminar cells (Sik A, Penttonen M, Ylinen A, Buzsáki G. Hippocampal CA1 interneurons: an in vivo intracellular labeling study. J Neurosci. 1995 Oct;15(10):6651-65.)
#sigma_x['CA1']['PPA'] = 0.5 / 6 # same as CA1 OLM, as both Perforant Path-Associated (PPA) and O-LM cells target the distal dendrites of pyramidal cells in stratum lacunosum-moleculare and have axons that extend along the septo-temporal axis

def gauss(x, sigma):
    return  1 / np.sqrt(2 * np.pi) / sigma * np.exp(-(x) ** 2 / (2. * sigma ** 2))

def single_gauss(x, y, sigma_x, sigma_y):
    return gauss(x, sigma_x) * gauss(y, sigma_y)

def double_gauss(x, y, sigma_x, sigma_y, mu1_y, mu2_y):
    gauss1 = gauss(y - mu1_y, sigma_y)
    gauss2 = gauss(y - mu2_y, sigma_y)
    return gauss(x, sigma_x) * 0.5 * (gauss1 + gauss2)

# postID - ID of postsynaptic neuron
# loc - [x, y] coordinate of postsynaptic neuron
# y_pre - y-coordinate of presynaptic neuron
# x_pre - x-coordinate of presynaptic neuron
# sigma_y - standard deviation of Gaussian in y-direction
# sigma_x - standard deviation of Gaussian in x-directiox
# num_syn - number of synapses
# IDs_pre - IDs of presynaptic neurons as a numpy array
# con - numpy array of size len(num_syn) that will store the presynaptic IDs that connect
def connect_general(postID,loc,y_pre,x_pre,sigma_y,sigma_x,num_syn,IDs_pre,con):
    np.random.seed(postID)
    
    # Compute distances and probabilities of connection
    delta_y = y_pre-loc[1]
    delta_x = x_pre-loc[0]
    pdf = single_gauss(delta_x, delta_y, sigma_x, sigma_y)
    
    if pdf.size == 0:
        return
    
    if np.sum(pdf) == 0:
        return
    
    pdf /= np.sum(pdf)
    
    idxs = np.arange(len(pdf))
    idx_sort = np.argsort(pdf)
    idx_sorted = idxs[idx_sort]
    pdf = pdf[idx_sort]
    
    # Use cumulative distribution to determine what gets connected
    cdf = np.cumsum(pdf)-pdf[0]
    rolls = np.random.uniform(0,1,num_syn)
    for ii in range(num_syn):
        roll = rolls[ii]
        filtered_idxs = idx_sorted[roll >= cdf]
        idx = filtered_idxs[-1]
        preID = IDs_pre[idx]
        con[ii] = preID

def connect_competitive(postID, post_loc, postreg, delta_ys, delta_xs, ys_pre, xs_pre, pre_IDs, num_syn, layer, axon_length, map_x_bounds, CAregion, CA3_axon_parameters):
    np.random.seed(postID)
    all_IDs = np.array([]).astype(int)
    p = np.array([])
    
    # Compute distances and probabilities of connection
    for prereg in pre_IDs:
        for pretype in pre_IDs[prereg]:
            if dist_type[prereg][pretype] == 'single_gauss':
                pdf = single_gauss(delta_xs[prereg][pretype], delta_ys[prereg][pretype], sigma_x[prereg][pretype], sigma_y[prereg][pretype])
                pdf0 = single_gauss(0, 0, sigma_x[prereg][pretype], sigma_y[prereg][pretype])
            elif dist_type[prereg][pretype] == 'double_gauss':
                pdf = double_gauss(delta_xs[prereg][pretype], delta_ys[prereg][pretype], sigma_x[prereg][pretype], sigma_y[prereg][pretype][0], sigma_y[prereg][pretype][1], sigma_y[prereg][pretype][2])
                pdf0 = double_gauss(0, sigma_y[prereg][pretype][1], sigma_x[prereg][pretype], sigma_y[prereg][pretype][0], sigma_y[prereg][pretype][1], sigma_y[prereg][pretype][2])
            elif dist_type[prereg][pretype] == "skew_normal":
                if postreg == "CA3":
                    pdf = Assoc.compute_axon_distribution(post_loc, xs_pre[prereg][pretype], ys_pre[prereg][pretype], pre_IDs[prereg][pretype], layer, settings.septotemporal_length, settings.res, map_x_bounds[postreg], CAregion, CA3_axon_parameters[postreg])
                    # Multiply by 0.5 because axons are split between CA3 and CA1
                    pdf *= 0.5
                    pdf0 = pdf.max()
                elif postreg == "CA1":
                    pdf = SC.compute_axon_distribution(post_loc, xs_pre[prereg][pretype], ys_pre[prereg][pretype], pre_IDs[prereg][pretype], layer, settings.septotemporal_length, settings.res, map_x_bounds[postreg], CAregion, CA3_axon_parameters[postreg])
                    # Multiply by 0.5 because axons are split between CA3 and CA1
                    pdf *= 0.5
                    pdf0 = pdf.max()
            
            # Weight pdf by axon length
            pdf *= axon_length[prereg][pretype]

            # Eliminate probabilities that are too low
            idx_high_p = pdf >= 1e-2 * axon_length[prereg][pretype] * pdf0
            
            # # Shuffle probabilities
            # inds_shuffle = np.arange(idx_high_p.sum())
            # np.random.shuffle(inds_shuffle)
            
            # # Collect IDs and pdfs
            # all_IDs = np.hstack([all_IDs, pre_IDs[prereg][pretype][idx_high_p][inds_shuffle]])
            # p = np.hstack([p, pdf[idx_high_p][inds_shuffle]])
            
            # Collect IDs and pdfs
            all_IDs = np.hstack([all_IDs, pre_IDs[prereg][pretype][idx_high_p]])
            p = np.hstack([p, pdf[idx_high_p]])
            
            # Collect IDs and pdfs
            all_IDs = np.hstack([all_IDs, pre_IDs[prereg][pretype]])
            p = np.hstack([p, pdf])
    
    if p.size == 0:
        return np.array([-1])
    
    if np.sum(p) == 0:
        return np.array([-1])
    
    # p /= np.sum(p)
    p /= np.max(p)

    # # Eliminate presynaptic neurons with low connection probabilities
    # p_norm = p / p.max()
    # idx_high_p = p_norm >= 1e-3
    
    # p = p[idx_high_p]
    # all_IDs = all_IDs[idx_high_p]
    
    # # Sort probabilities from smallest to largest
    # inds = np.argsort(p)
    # all_IDs = all_IDs[inds]
    # p = p[inds]
    
    # Use cumulative distribution to determine what gets connected
    idxs = np.arange(len(p))
    con = -np.ones(num_syn, dtype=int)
    # cdf = np.cumsum(p) - p[0]
    # rolls = np.random.uniform(0, 1, num_syn)
    # fig = plt.figure()
    # _=plt.title("{}: {}->{}".format(postID, p.size, num_syn))
    # _=plt.subplot(1, 3, 1)
    # _=plt.hist(p, 101)
    # _=plt.subplot(1, 3, 2)
    # _=plt.scatter(np.arange(p.size), p, 1)
    # _=plt.subplot(1, 3, 3)
    # _=plt.scatter(np.arange(p.size), cdf, 1)
    # plt.show()
    if _fast_sampler is not None:
        # [fast] identical draws, identical RNG state afterwards
        con[:] = all_IDs[_fast_sampler.rejection_sample(np.ascontiguousarray(p, dtype=np.float64), int(num_syn))]
        return con

    for ii in range(num_syn):
        # roll = rolls[ii]
        # idx = idxs[roll >= cdf][-1]
        # preID = all_IDs[idx]
        # con[ii] = preID
        flag = 1
        while flag:
            ind = np.random.randint(0, len(p))
            roll = np.random.uniform(0, 1)
            if roll < p[ind]:
                preID = all_IDs[ind]
                con[ii] = preID
                flag = 0

    return con

# End of file
