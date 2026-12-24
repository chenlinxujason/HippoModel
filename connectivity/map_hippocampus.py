# Code to define flattened maps of hippocampal subfields

from scipy.interpolate import interp1d
import numpy as np

#### Old fix_N_diff ####
#def fix_N_diff(diff, cells):
#    np.random.seed(len(cells))
#    if diff > 0:
#        while diff > 0:
#            ind = np.random.randint(0,len(cells))
#            if cells[ind] > 0:
#                cells[ind] -= 1
#                diff -= 1
#    else:
#        while diff < 0:
#            ind = np.random.randint(0,len(cells))
#            cells[ind] += 1
#            diff += 1

#    return cells
    
#### New fix_N_diff ####   
def fix_N_diff(diff, cells, percent=[]):
    # Weighting where neurons are removed
    # If unspecified, use uniform distribution
    if len(percent) == 0:
        probability = np.ones(len(cells))
    # Otherwise weight more dense neurons higher
    else:
        probability = percent / np.sum(percent)
    
    np.random.seed(len(cells))
    if diff > 0:
        while diff > 0:
            ind = np.random.randint(0, len(cells))
            # Generate random number from 0 to 1
            roll = np.random.uniform(0, 1)
            
            # If the roll is below the selected probability,
            # then proceed to subtract
            if roll < probability[ind]:
                if cells[ind] > 0:
                    cells[ind] -= 1
                    diff -= 1
    else:
        while diff < 0:
            ind = np.random.randint(0, len(cells))
            cells[ind] += 1
            diff += 1

    return cells
 


####################
# CREATE DG REGION #
####################
# Get septo-temporal distribution of cell number
# Data from Organization of mossy fiber system of the rat studied in
# extended hippocampi. I. Terminal area related to the number of granule and pyramidal cells
# MECsurements for granule cell number
pixels_DG = np.array([321., 508., 536., 562., 514., 485., 451., 478., 424., 422., 230., 48.])

# Lengths of infra- and supra-pyramidal blades of dentate gyrus
bounds_infra = np.array([1.26,1.45,1.33,1.37,1.36,1.32,1.31,1.47,1.40,1.14,0.68,0.0])
bounds_supra = np.array([0.0,1.28,1.70,1.85,1.87,1.80,1.69,1.53,1.54,1.51,1.10,1.00])

# Interpolate pixel curve and convert into cell number distribution
def DG_map(septotemporal_divisions, septotemporal_interp):
    map_y_func = interp1d(septotemporal_divisions, np.flipud(pixels_DG), kind='cubic')
    map_y_locs = map_y_func(septotemporal_interp)

    # Interpolate bounds
    map_x_func = {}
    map_x_func["infra"] = interp1d(septotemporal_divisions, bounds_infra, kind='cubic')
    map_x_func["supra"] = interp1d(septotemporal_divisions, bounds_supra, kind='cubic')

    map_x_bounds = {}
    map_x_bounds['infra'] = map_x_func["infra"](septotemporal_interp)
    map_x_bounds['supra'] = map_x_func["supra"](septotemporal_interp)

    return map_y_locs, map_x_bounds, map_y_func, map_x_func

#####################
# CREATE CA3 REGION #
#####################
res_CA = 10/464.4 # mm per pixel from Organization of intrahippocampal projections originating
# from CA3 pyramidal cells in the rat, Ishizuka et al., 1990

# Data from Organization of mossy fiber system of the rat studied in
# extended hippocampi. I. Terminal area related to the number of granule and pyramidal cells
# Measurements for CA3 pyramidal cell number
pixels_CA3 = np.array([248., 407., 553., 591., 563., 614., 615., 669., 738., 719., 566., 469.])

# Lengths of CA3 region
bounds_pixel_CA3 = np.array([59.866,97.366,120.759,134.509,134.330,135.937,133.973,133.794,143.616,152.544,141.116,112.544])
bounds_CA3 = bounds_pixel_CA3*res_CA

# CA3 transverse boundaries
pixels_transverse_CA3 = np.array([63., 110., 80.]) # From manual tuning (no literature?)
percent_transverse_CA3 = pixels_transverse_CA3/np.sum(pixels_transverse_CA3)

# Interpolate pixel curve and convert into cell number distribution
def CA3_map(septotemporal_divisions, septotemporal_interp):
    map_y_func = interp1d(septotemporal_divisions, pixels_CA3, kind='cubic')
    map_y_locs = map_y_func(septotemporal_interp)

    # Interpolate bounds
    map_x_func = interp1d(septotemporal_divisions, bounds_CA3, kind='cubic')

    map_x_bounds = {}
    map_x_bounds['map'] = map_x_func(septotemporal_interp)

    # Interpolate transverse boundaries
    map_x_bounds['CA3c'] = map_x_bounds['map']*np.sum(percent_transverse_CA3[1:])
    map_x_bounds['CA3b'] = map_x_bounds['map']*percent_transverse_CA3[2]
    map_x_bounds['CA3a'] = np.zeros(len(map_x_bounds['map']))
    return map_y_locs, map_x_bounds, map_y_func, map_x_func

#####################
# CREATE CA1 REGION #
#####################
# Data from Non-homogeneous stereological properties of the rat hippocampus from high-resolution
# 3D serial reconstruction of thin histological sections
pixels_CA1 = [240, 258, 280, 294, 309, 318, 329, 336, 339, 343, 345, 342, 337, 334, 333, 331, 329, 326, 325, 327, 329, 329, 327, 323, 322, 318, 312, 309, 302, 294, 287, 279, 272, 266, 261, 255, 250, 247, 243, 238, 231, 224, 217, 209, 202, 193, 186, 175, 162, 152, 144, 131, 118, 102, 90, 75]
# Need to flip heights because first value is septal and last value is temporal
pixels_CA1 = np.flipud(pixels_CA1)

# Lengths of CA1 region
bounds_pixel_CA1 = np.array([103.437,170.937,151.116,128.794,109.687,92.723,81.116,83.794,105.759,111.830,91.830,47.544])
bounds_CA1 = bounds_pixel_CA1*res_CA

# Interpolate pixel curve and convert into cell number distribution
def CA1_map(septotemporal_divisions,septotemporal_interp):
    spacing = np.linspace(0, septotemporal_divisions[-1], len(pixels_CA1))
    map_y_func = interp1d(spacing, pixels_CA1, kind='cubic')
    map_y_locs = map_y_func(septotemporal_interp)

    # Interpolate bounds
    map_x_func = interp1d(septotemporal_divisions,bounds_CA1,kind='cubic')
    map_x_bounds = {}
    map_x_bounds['map'] = map_x_func(septotemporal_interp)

    return map_y_locs, map_x_bounds, map_y_func, map_x_func

##################
# CREATE NEURONS #
##################

# Create dentate gyrus neurons
def create_DG(ID_range, cell_dist, septotemporal_length, septotemporal_bounds, map_x_bounds, Locs, map_x_func):
    ID_start = ID_range[0]
    ID_stop = ID_range[1]
    num_infra = cell_dist[0]
    num_supra = cell_dist[1]

    ID = ID_start
    for ii in range(len(num_infra)):
        np.random.seed(ID)
        y = num_infra[ii]
        xmin = -map_x_func['infra'](10 - y)
        xmax = 0
        x = np.random.uniform(xmin, xmax)
        Locs[ID] = (x, y)
        ID += 1
    
    for ii in range(len(num_supra)):
        np.random.seed(ID)
        y = num_supra[ii]
        xmin = 0
        xmax = map_x_func['supra'](10 - y)
        x = np.random.uniform(xmin, xmax)
        Locs[ID] = (x, y)
        ID += 1
    # for ii in range(len(num_infra)):
    #     np.random.seed(ID)
    #     ymin = septotemporal_length-septotemporal_bounds[ii+1]
    #     ymax = septotemporal_length-septotemporal_bounds[ii]
    #     xmin = -map_x_bounds['infra'][ii]
    #     xmax = 0
    #     xs = np.random.uniform(xmin,xmax,num_infra[ii])
    #     ys = np.random.uniform(ymin,ymax,num_infra[ii])
    #     for jj in range(num_infra[ii]):
    #         Locs[ID] = (xs[jj], ys[jj])
    #         ID += 1

    # for ii in range(len(num_supra)):
    #     np.random.seed(ID)
    #     ymin = septotemporal_length-septotemporal_bounds[ii+1]
    #     ymax = septotemporal_length-septotemporal_bounds[ii]
    #     xmin = 0
    #     xmax = map_x_bounds['supra'][ii]
    #     xs = np.random.uniform(xmin,xmax,num_supra[ii])
    #     ys = np.random.uniform(ymin,ymax,num_supra[ii])
    #     for jj in range(num_supra[ii]):
    #         Locs[ID] = (xs[jj], ys[jj])
    #         ID += 1

def DG_granulecells(map_y_locs, N, map_x_bounds, map_y_func, map_x_func):
    # cell_dist = np.round(map_y_locs/np.sum(map_y_locs)*N).astype(int)
    # p_infra = map_x_bounds['infra']/(map_x_bounds['infra']+map_x_bounds['supra'])
    # dist_infra = np.round(p_infra*cell_dist).astype(int)

    # dist_supra = np.round((1-p_infra)*cell_dist).astype(int)
    # diff = np.sum(dist_infra+dist_supra)-N
    # dist_supra = fix_N_diff(diff, dist_supra)

    norm_max = map_y_func(np.linspace(0, 10, 10000)).max()
    n = 0
    dist_infra = []
    dist_supra = []
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            p_infra = map_x_func["infra"](10 - y) / (map_x_func["infra"](10 - y) + map_x_func["supra"](10 - y))
            roll2 = np.random.uniform(0, 1)
            if roll2 < p_infra:
                dist_infra.append(y)
            else:
                dist_supra.append(y)
            n += 1
    
    return dist_infra, dist_supra

# Data from Chronic stress reduced the number of GABAergic interneurons in the
# adult rat hippocampus, dorsal-ventral and region-specific differences, 2015;
DG_PV_dorsal = 179 * 8000./ 247
DG_PV_ventral = 215 * 4000./ 246

DG_CCK_dorsal = 3000./ 173 * 80
DG_CCK_ventral = 1200./ 175 * 100

DG_CB_dorsal = 4000./ 174 * 60
DG_CB_ventral = 3000./ 173 * 50

DG_SOM_dorsal = 9000./ 323 * 178
DG_SOM_ventral = 10000./ 318 * 246

DG_NPY_dorsal = 15000./ 317 * 202
DG_NPY_ventral = 8000./ 312 * 170

DG_CR_dorsal = 6000./ 319 * 184
DG_CR_ventral = 8000./ 315 * 181

def DG_basketcells(map_y_locs, N, map_x_bounds, map_y_func, map_x_func):
    N_infra = int(np.round(0.5 * N))
    N_supra = N - N_infra
    norm_max = np.max([DG_PV_dorsal, DG_PV_ventral]) / (DG_PV_dorsal + DG_PV_ventral)
    
    dist_infra = []
    dist_supra = []
    n = 0
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            p_infra = map_x_func["infra"](10 - y) / (map_x_func["infra"](10 - y) + map_x_func["supra"](10 - y))
            roll2 = np.random.uniform(0, 1)
            if roll2 < p_infra:
                dist_infra.append(y)
            else:
                dist_supra.append(y)
            n += 1
    
    return dist_infra, dist_supra

def DG_axoaxoniccells(map_y_locs, N, map_x_bounds, map_y_func, map_x_func):
    N_infra = int(np.round(0.5 * N))
    N_supra = N - N_infra
    norm_max = np.max([DG_PV_dorsal, DG_PV_ventral]) / (DG_PV_dorsal + DG_PV_ventral)
    
    dist_infra = []
    dist_supra = []
    n = 0
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            p_infra = map_x_func["infra"](10 - y) / (map_x_func["infra"](10 - y) + map_x_func["supra"](10 - y))
            roll2 = np.random.uniform(0, 1)
            if roll2 < p_infra:
                dist_infra.append(y)
            else:
                dist_supra.append(y)
            n += 1
    
    return dist_infra, dist_supra

def DG_hippcells(map_y_locs, N, map_x_bounds, map_y_func, map_x_func):
    N_infra = int(np.round(0.5 * N))
    N_supra = N - N_infra
    norm_max = np.max([DG_SOM_dorsal, DG_SOM_ventral]) / (DG_SOM_dorsal + DG_SOM_ventral)
    
    dist_infra = []
    dist_supra = []
    n = 0
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            p_infra = map_x_func["infra"](10 - y) / (map_x_func["infra"](10 - y) + map_x_func["supra"](10 - y))
            roll2 = np.random.uniform(0, 1)
            if roll2 < p_infra:
                dist_infra.append(y)
            else:
                dist_supra.append(y)
            n += 1
    
    return dist_infra, dist_supra

def DG_hicapcells(map_y_locs, N, map_x_bounds, map_y_func, map_x_func):
    N_infra = int(np.round(0.5 * N))
    N_supra = N - N_infra
    norm_max = np.max([DG_CCK_dorsal, DG_CCK_ventral]) / (DG_CCK_dorsal + DG_CCK_ventral)
    
    dist_infra = []
    dist_supra = []
    n = 0
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            p_infra = map_x_func["infra"](10 - y) / (map_x_func["infra"](10 - y) + map_x_func["supra"](10 - y))
            roll2 = np.random.uniform(0, 1)
            if roll2 < p_infra:
                dist_infra.append(y)
            else:
                dist_supra.append(y)
            n += 1
    
    return dist_infra, dist_supra

# Dentate total molecular layer interneurons mediate cannabinoid-sensitive inhibition (2015)
def DG_totalmolecularlayercells(map_y_locs, N, map_x_bounds, map_y_func, map_x_func):
    N_infra = int(np.round(0.5 * N))
    N_supra = N - N_infra
    norm_max = np.max([DG_CB_dorsal, DG_CB_ventral]) / (DG_CB_dorsal + DG_CB_ventral)
    
    dist_infra = []
    dist_supra = []
    n = 0
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            p_infra = map_x_func["infra"](10 - y) / (map_x_func["infra"](10 - y) + map_x_func["supra"](10 - y))
            roll2 = np.random.uniform(0, 1)
            if roll2 < p_infra:
                dist_infra.append(y)
            else:
                dist_supra.append(y)
            n += 1
    
    return dist_infra, dist_supra

def DG_mossycells(map_y_locs, N, map_x_bounds, map_y_func, map_x_func):
    N_infra = int(np.round(0.5 * N))
    N_supra = N - N_infra
    norm_max = np.max([DG_CR_dorsal, DG_CR_ventral]) / (DG_CR_dorsal + DG_CR_ventral)
    
    dist_infra = []
    dist_supra = []
    n = 0
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            p_infra = map_x_func["infra"](10 - y) / (map_x_func["infra"](10 - y) + map_x_func["supra"](10 - y))
            roll2 = np.random.uniform(0, 1)
            if roll2 < p_infra:
                dist_infra.append(y)
            else:
                dist_supra.append(y)
            n += 1
    
    return dist_infra, dist_supra

# Causal envidence for the role of specific gabaergic interneuron types in entorhinal recruitment of
# dentate granule cells (2016)
def DG_moppcells(map_y_locs, N, map_x_bounds, map_y_func, map_x_func):
    N_infra = int(np.round(0.5 * N))
    N_supra = N - N_infra
    norm_max = np.max([DG_SOM_dorsal, DG_SOM_ventral]) / (DG_SOM_dorsal + DG_SOM_ventral)
    
    dist_infra = []
    dist_supra = []
    n = 0
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            p_infra = map_x_func["infra"](10 - y) / (map_x_func["infra"](10 - y) + map_x_func["supra"](10 - y))
            roll2 = np.random.uniform(0, 1)
            if roll2 < p_infra:
                dist_infra.append(y)
            else:
                dist_supra.append(y)
            n += 1
    
    return dist_infra, dist_supra

def DG_cckbasketcells(map_y_locs, N, map_x_bounds, map_y_func, map_x_func):
    N_infra = int(np.round(0.5 * N))
    N_supra = N - N_infra
    norm_max = np.max([DG_CCK_dorsal, DG_CCK_ventral]) / (DG_CCK_dorsal + DG_CCK_ventral)
    
    dist_infra = []
    dist_supra = []
    n = 0
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            p_infra = map_x_func["infra"](10 - y) / (map_x_func["infra"](10 - y) + map_x_func["supra"](10 - y))
            roll2 = np.random.uniform(0, 1)
            if roll2 < p_infra:
                dist_infra.append(y)
            else:
                dist_supra.append(y)
            n += 1
    
    return dist_infra, dist_supra

###########################
## Create CA3 neurons
###########################
## Use more 'smooth' fix_N_diff 

def create_CA3(ID_range, cell_dist, septotemporal_length, septotemporal_bounds, map_x_bounds, Locs, CAregion, map_x_func):
    ID_start = ID_range[0]
    ID_stop = ID_range[1]
    res = septotemporal_length/(len(septotemporal_bounds)-1)
    ID = ID_start
    for ii in range(len(cell_dist)):
        np.random.seed(ID)
        y = cell_dist[ii]
        xmin = -map_x_func(10 - y)
        xmax = 0
        x = np.random.uniform(xmin, xmax)
        Locs[ID] = (x, y)
        # Determine type
        yind = int((septotemporal_length-y)/res)
        c_bound = -map_x_bounds['CA3c'][yind]
        b_bound = -map_x_bounds['CA3b'][yind]
        if x < c_bound:
            CAregion[str(ID)] = 'c'
        elif c_bound <= x < b_bound:
            CAregion[str(ID)] = 'b'
        else:
            CAregion[str(ID)] = 'a'

        ID += 1
    # for ii in range(len(cell_dist)):
    #     np.random.seed(ID)
    #     ymin = septotemporal_length-septotemporal_bounds[ii+1]
    #     ymax = septotemporal_length-septotemporal_bounds[ii]
    #     xmin = -map_x_bounds['map'][ii]
    #     xmax = 0
    #     xs = np.random.uniform(xmin,xmax,cell_dist[ii])
    #     ys = np.random.uniform(ymin,ymax,cell_dist[ii])
    #     for jj in range(cell_dist[ii]):
    #         Locs[ID] = (xs[jj],ys[jj])

    #         # Determine type
    #         yind = int((septotemporal_length-ys[jj])/res)
    #         c_bound = -map_x_bounds['CA3c'][yind]
    #         b_bound = -map_x_bounds['CA3b'][yind]
    #         if xs[jj] < c_bound:
    #             CAregion[str(ID)] = 'c'
    #         elif c_bound <= xs[jj] < b_bound:
    #             CAregion[str(ID)] = 'b'
    #         else:
    #             CAregion[str(ID)] = 'a'

    #         ID += 1

def CA3_pyramidalcells(map_y_locs, N, map_y_func):
    
    # cell_dist = np.round(map_y_locs/np.sum(map_y_locs)*N).astype(int)
    
    # diff = np.sum(cell_dist)-N
    # cell_dist = fix_N_diff(diff,cell_dist)
    
    norm_max = map_y_func(np.linspace(0, 10, 10000)).max()
    n = 0
    cell_dist = np.zeros(N)
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            cell_dist[n] = y
            n += 1
    
    return cell_dist

def CA3_basketcells(map_y_locs, N, map_y_func):
    # Basket cells within CA3
    # Data from Chronic stress reduced the number of GABAergic interneurons in the
    # adult rat hippocampus, dorsal-ventral and region-specific differences, 2015;
    pixel_dorsal = 179. # the number of pixel for the bar, taken from high quality image
    ratio_dorsal = 8000./247 # 247 is the pixel corresponding to 8000 neurons 

    pixel_ventral = 215.
    ratio_ventral = 4000./246

    percent_dorsal = int(np.round(pixel_dorsal*ratio_dorsal)) # dorsal neuron number, 5797, fig6
    percent_ventral = int(np.round(pixel_ventral*ratio_ventral))# ventral neuron number, 3496, fig6
    # percent_BC_CA3 = np.linspace(percent_dorsal,percent_ventral,len(map_y_locs))
    
    # cell_dist = np.round(percent_BC_CA3/np.sum(percent_BC_CA3)*N).astype(int)
    #cell_dist = np.ceil(percent_BC_CA3/np.sum(percent_BC_CA3)*N).astype(int)
    
    # diff = np.sum(cell_dist) - N
    
    # cell_dist = fix_N_diff(diff,cell_dist)

    norm_max = np.max([percent_dorsal, percent_ventral]) / (percent_dorsal + percent_ventral)
    n = 0
    cell_dist = np.zeros(N)
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            cell_dist[n] = y
            n += 1
    
    return cell_dist

## Add CA3 AAC, using the same number as CA3_basketcells(PV)
## or, use the same distribution as CA3 PC: Li XG, Somogyi P, Tepper JM, Buzsáki G. Axonal and dendritic arborization of an intracellularly labeled chandelier cell in the CA1 region of rat hippocampus. Exp Brain Res. 1992;90(3):519-25.
## The lateral extent and laminar distribution of the dendritic arborization of the chandelier cell was very similar to that of pyramidal cells; the numerous basal and apical dendrites reached the ventricular surface and the hippocampal fissure, respectively."
def CA3_AAC(map_y_locs, N, map_y_func):
    pixel_dorsal = 179.
    ratio_dorsal = 8000./247

    pixel_ventral = 215.
    ratio_ventral = 4000./246

    percent_dorsal = int(np.round(pixel_dorsal*ratio_dorsal)) # 5797, fig6
    percent_ventral = int(np.round(pixel_ventral*ratio_ventral))# 3496, fig6
    # percent_AAC_CA3 = np.linspace(percent_dorsal,percent_ventral,len(map_y_locs))
    
    # cell_dist = np.round(percent_AAC_CA3/np.sum(percent_AAC_CA3)*N).astype(int)
    
    # diff = np.sum(cell_dist) - N
    
    # cell_dist = fix_N_diff(diff,cell_dist)
    norm_max = np.max([percent_dorsal, percent_ventral]) / (percent_dorsal + percent_ventral)
    n = 0
    cell_dist = np.zeros(N)
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            cell_dist[n] = y
            n += 1
    
    return cell_dist

## Add CA3 BCCCK, using CCK data from this paper
## The distribution of CCK-immunoreactive neurons...They occur in large numbers in stratum radiatum, less frequently in strata pyramidale and oriens, and only seldom in stratum lacunosum-moleculare

def CA3_BCCCK(map_y_locs, N, map_y_func): # try ceil?
    #pixel_dorsal = 179.
    #ratio_dorsal = 8000./247

    #pixel_ventral = 215.
    #ratio_ventral = 4000./246

    percent_dorsal = 2310 #int(np.round(pixel_dorsal*ratio_dorsal))# 2310
    percent_ventral = 1129 #int(np.round(pixel_ventral*ratio_ventral))# 1129
    # percent_BCCCK_CA3 = np.linspace(percent_dorsal,percent_ventral,len(map_y_locs))
    
    # cell_dist = np.round(percent_BCCCK_CA3/np.sum(percent_BCCCK_CA3)*N).astype(int)
    # #cell_dist = np.ceil(percent_BCCCK_CA3/np.sum(percent_BCCCK_CA3)*N).astype(int)
    
    # diff = np.sum(cell_dist) - N
    
    # cell_dist = fix_N_diff(diff,cell_dist)
    norm_max = np.max([percent_dorsal, percent_ventral]) / (percent_dorsal + percent_ventral)
    n = 0
    cell_dist = np.zeros(N)
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            cell_dist[n] = y
            n += 1
    
    return cell_dist
       
   
## Add CA3 Bistratified, it express both PV and SOM
def CA3_Bistratified(map_y_locs, N, map_y_func):
    pixel_dorsal = 179. # measure from bar plot from paper
    ratio_dorsal = 8000./247 

    pixel_ventral = 215.
    ratio_ventral = 4000./246

    percent_dorsal = int(np.round(pixel_dorsal*ratio_dorsal))
    percent_ventral = int(np.round(pixel_ventral*ratio_ventral))
    # percent_BisC_CA3 = np.linspace(percent_dorsal,percent_ventral,len(map_y_locs))
    
    # cell_dist = np.round(percent_BisC_CA3/np.sum(percent_BisC_CA3)*N).astype(int)
    # #cell_dist = np.ceil(percent_BisC_CA3/np.sum(percent_BisC_CA3)*N).astype(int) ## otherwise dorsal >> ventral
    # diff = np.sum(cell_dist) - N
    
    # cell_dist = fix_N_diff(diff,cell_dist)# also ok for np.ceil 
    # #cell_dist = fix_N_diff(diff, cell_dist, percent_BisC_CA3) 
    norm_max = np.max([percent_dorsal, percent_ventral]) / (percent_dorsal + percent_ventral)
    n = 0
    cell_dist = np.zeros(N)
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            cell_dist[n] = y
            n += 1
    
    return cell_dist
 
## Add CA3 OLM, borrow SOM data from this paper. Since CA1 OLM express SOM(Hippo), we assume CA3 OLM also express SOM
## Information is from 'Distribution of interneurons in the CA2 region of the rat hippocampus'
def CA3_OLM(map_y_locs, N, map_y_func):# try ceil?
    #pixel_dorsal = 179.
    #ratio_dorsal = 8000./247

    #pixel_ventral = 215.
    #ratio_ventral = 4000./246

    percent_dorsal = 7320 # int(np.round(pixel_dorsal*ratio_dorsal))# 7320
    percent_ventral = 7760 # int(np.round(pixel_ventral*ratio_ventral))# 7760
    # percent_OLM_CA3 = np.linspace(percent_dorsal,percent_ventral,len(map_y_locs))
    
    # cell_dist = np.round(percent_OLM_CA3/np.sum(percent_OLM_CA3)*N).astype(int)
    
    # diff = np.sum(cell_dist) - N
    
    # cell_dist = fix_N_diff(diff,cell_dist)
    norm_max = np.max([percent_dorsal, percent_ventral]) / (percent_dorsal + percent_ventral)
    n = 0
    cell_dist = np.zeros(N)
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            cell_dist[n] = y
            n += 1
    
    return cell_dist
    
    
## Add CA3 Trilaminar, borrow SOM data from this paper. Since CA1 TL express SOM(Hippo), we assume CA3 TL also express SOM
## Information is from 'Distribution of interneurons in the CA2 region of the rat hippocampus'
def CA3_Trilaminar(map_y_locs, N, map_y_func):
    #pixel_dorsal = 179.
    #ratio_dorsal = 8000./247

    #pixel_ventral = 215.
    #ratio_ventral = 4000./246

    percent_dorsal = 7320 # int(np.round(pixel_dorsal*ratio_dorsal))# 7320
    percent_ventral = 7760 # int(np.round(pixel_ventral*ratio_ventral))# 7760
    # percent_Trilaminar_CA3 = np.linspace(percent_dorsal,percent_ventral,len(map_y_locs))
    
    # cell_dist = np.round(percent_Trilaminar_CA3/np.sum(percent_Trilaminar_CA3)*N).astype(int)
    
    # diff = np.sum(cell_dist) - N
    
    # cell_dist = fix_N_diff(diff,cell_dist)
    norm_max = np.max([percent_dorsal, percent_ventral]) / (percent_dorsal + percent_ventral)
    n = 0
    cell_dist = np.zeros(N)
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            cell_dist[n] = y
            n += 1
    
    return cell_dist
    
## Add CA3 MFA, use BCCCK data from this paper since MFA express CCK (Hippo, confirmed by literature) and CB
## Information is from 'Hippocampome.org: a knowledge base of neuron types in the rodent hippocampus' 
def CA3_MFA(map_y_locs, N, map_y_func):
    #pixel_dorsal = 179.
    #ratio_dorsal = 8000./247

    #pixel_ventral = 215.
    #ratio_ventral = 4000./246

    percent_dorsal = 2310 #int(np.round(pixel_dorsal*ratio_dorsal))# 2310
    percent_ventral = 1129 #int(np.round(pixel_ventral*ratio_ventral))# 1129
    # percent_MFA_CA3 = np.linspace(percent_dorsal,percent_ventral,len(map_y_locs))
    
    # #percent_dorsal = 4952 # int(np.round(pixel_dorsal*ratio_dorsal))# 4952, CR
    # #percent_ventral = 6380 # int(np.round(pixel_ventral*ratio_ventral))# 6380, CR
    
    # #cell_dist = np.round(percent_MFA_CA3/np.sum(percent_MFA_CA3)*N).astype(int) # using CCK number will make dorsal>>ventral
    # cell_dist = np.ceil(percent_MFA_CA3/np.sum(percent_MFA_CA3)*N).astype(int) 
   
    # diff = np.sum(cell_dist) - N
    
    # cell_dist = fix_N_diff(diff,cell_dist)
    norm_max = np.max([percent_dorsal, percent_ventral]) / (percent_dorsal + percent_ventral)
    n = 0
    cell_dist = np.zeros(N)
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            cell_dist[n] = y
            n += 1
    
    return cell_dist 
    
    
###########################
## Create CA1 neurons
###########################
## Use default fix_N_diff to preserve gradient
## Still using np.ceil except for AAC and BCCCK

## CA1 neurons show gradient across dorsal ventral dimension, such as SOM or NPY, with higher density in the ventral hippocampus
## Information from 'Masurkar AV, Tian C, Warren R, Reyes I, Lowes DC, Brann DH, Siegelbaum SA. Postsynaptic integrative properties of dorsal CA1 pyramidal neuron subpopulations. J Neurophysiol. 2020 Mar 1;123(3):980-992.'
def create_CA1(ID_range, cell_dist, septotemporal_length, septotemporal_bounds, map_x_bounds,Locs, map_x_func):
    ID_start = ID_range[0]
    ID_stop = ID_range[1]

    ID = ID_start
    for ii in range(len(cell_dist)):
        np.random.seed(ID)
        y = cell_dist[ii]
        xmin = 0
        xmax = map_x_func(10 - y)
        x = np.random.uniform(xmin, xmax)
        Locs[ID] = (x, y)
        ID += 1
    # for ii in range(len(cell_dist)):
    #     np.random.seed(ID)
    #     ymin = septotemporal_length-septotemporal_bounds[ii+1]
    #     ymax = septotemporal_length-septotemporal_bounds[ii]
    #     xmin = map_x_bounds['map'][ii]
    #     xmax = 0
    #     xs = np.random.uniform(xmin,xmax,cell_dist[ii])
    #     ys = np.random.uniform(ymin,ymax,cell_dist[ii])
    #     for jj in range(cell_dist[ii]):
    #         Locs[ID] = (xs[jj],ys[jj])
    #         ID += 1

def CA1_pyramidalcells(map_y_locs, N, map_y_func):
    
    #cell_dist = np.round(map_y_locs/np.sum(map_y_locs)*N).astype(int)
    # cell_dist = np.ceil(map_y_locs/np.sum(map_y_locs)*N).astype(int)
    
    # diff = np.sum(cell_dist)-N
    # cell_dist = fix_N_diff(diff,cell_dist)
    norm_max = map_y_func(np.linspace(0, 10, 10000)).max()
    n = 0
    cell_dist = np.zeros(N)
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            cell_dist[n] = y
            n += 1
    
    return cell_dist

def CA1_basketcells(map_y_locs, N, map_y_func):
    # Basket cells within CA1
    # Data from Chronic stress reduced the number of GABAergic interneurons in the adult rat hippocampus, dorsal-ventral and region-specific differences, 2015;
    # From this paper, we do find CA1 BC number has large difference from dorsal to ventral
    
    #pixel_dorsal = 179.
    #ratio_dorsal = 8000./247

    #pixel_ventral = 215.
    #ratio_ventral = 4000./246

    percent_dorsal = 7200 # int(np.round(pixel_dorsal*ratio_dorsal))# 7200
    percent_ventral = 3290 # int(np.round(pixel_ventral*ratio_ventral))# 3290
    # percent_BC_CA1 = np.linspace(percent_dorsal,percent_ventral,len(map_y_locs))
    
    # cell_dist = np.round(percent_BC_CA1/np.sum(percent_BC_CA1)*N).astype(int)
    # #cell_dist = np.ceil(percent_BC_CA1/np.sum(percent_BC_CA1)*N).astype(int)
    
    # diff = np.sum(cell_dist) - N
    
    # cell_dist = fix_N_diff(diff,cell_dist)
    # #cell_dist = fix_N_diff(diff, cell_dist, percent_BC_CA1)
    norm_max = np.max([percent_dorsal, percent_ventral]) / (percent_dorsal + percent_ventral)
    n = 0
    cell_dist = np.zeros(N)
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            cell_dist[n] = y
            n += 1
    
    return cell_dist
    
## Add CA1 AAC, using the same number as CA1_basketcells
def CA1_AAC(map_y_locs, N, map_y_func):
    # pixel_dorsal = 179.
    # ratio_dorsal = 8000./247

    # pixel_ventral = 215.
    # ratio_ventral = 4000./246

    percent_dorsal = 7200 # int(np.round(pixel_dorsal*ratio_dorsal)) # 7200
    percent_ventral = 3290 # int(np.round(pixel_ventral*ratio_ventral)) # 3290
    
    # percent_AAC_CA1 = np.linspace(percent_dorsal,percent_ventral,len(map_y_locs))
    
    # cell_dist = np.round(percent_AAC_CA1/np.sum(percent_AAC_CA1)*N).astype(int)
    # #cell_dist = np.ceil(percent_AAC_CA1/np.sum(percent_AAC_CA1)*N).astype(int) # otherwise ventral AAC are all 0
    
    # diff = np.sum(cell_dist) - N
    
    # cell_dist = fix_N_diff(diff,cell_dist)
    # #cell_dist = fix_N_diff(diff,cell_dist,percent_AAC_CA1)
    norm_max = np.max([percent_dorsal, percent_ventral]) / (percent_dorsal + percent_ventral)
    n = 0
    cell_dist = np.zeros(N)
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            cell_dist[n] = y
            n += 1
    
    return cell_dist
    
## Add CA1 BCCCK, using CCK data from this paper
## The distribution of CCK-immunoreactive neurons...They occur in large numbers in stratum radiatum, less frequently in strata pyramidale and oriens, and only seldom in stratum lacunosum-moleculare

def CA1_BCCCK(map_y_locs, N, map_y_func):
    #pixel_dorsal = 179.
    #ratio_dorsal = 8000./247

    #pixel_ventral = 215.
    #ratio_ventral = 4000./246

    percent_dorsal = 2300 #int(np.round(pixel_dorsal*ratio_dorsal))# 2300, fig6
    percent_ventral = 989 #int(np.round(pixel_ventral*ratio_ventral))# 989, fig6
    # percent_BCCCK_CA1 = np.linspace(percent_dorsal,percent_ventral,len(map_y_locs))
    # cell_dist = np.round(percent_BCCCK_CA1/np.sum(percent_BCCCK_CA1)*N).astype(int)
    # diff = np.sum(cell_dist) - N
    # cell_dist = fix_N_diff(diff,cell_dist)
    norm_max = np.max([percent_dorsal, percent_ventral]) / (percent_dorsal + percent_ventral)
    n = 0
    cell_dist = np.zeros(N)
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            cell_dist[n] = y
            n += 1
    
    return cell_dist

## Add CA1 Bistratified, use CA1 Basket data since BisC express both PV and SOM
def CA1_Bistratified(map_y_locs, N, map_y_func):
    # pixel_dorsal = 179. # measure from bar plot from paper
    # ratio_dorsal = 8000./247 

    # pixel_ventral = 215.
    # ratio_ventral = 4000./246

    percent_dorsal = 7200 # int(np.round(pixel_dorsal*ratio_dorsal)) # 7200
    percent_ventral = 3290 # int(np.round(pixel_ventral*ratio_ventral)) # 3290
    # percent_BisC_CA1 = np.linspace(percent_dorsal,percent_ventral,len(map_y_locs))
    
    # cell_dist = np.round(percent_BisC_CA1/np.sum(percent_BisC_CA1)*N).astype(int) 
    # diff = np.sum(cell_dist) - N
    
    # cell_dist = fix_N_diff(diff,cell_dist)# also ok for np.ceil 
    norm_max = np.max([percent_dorsal, percent_ventral]) / (percent_dorsal + percent_ventral)
    n = 0
    cell_dist = np.zeros(N)
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            cell_dist[n] = y
            n += 1
    
    return cell_dist
    
## Add CA1 OLM, use SOM data from this paper since OLM are primarily SOM+
## Information is from 'Distribution of interneurons in the CA2 region of the rat hippocampus'
def CA1_OLM(map_y_locs, N, map_y_func):
    #pixel_dorsal = 179.
    #ratio_dorsal = 8000./247

    #pixel_ventral = 215.
    #ratio_ventral = 4000./246

    percent_dorsal = 8460 # int(np.round(pixel_dorsal*ratio_dorsal))# 8460
    percent_ventral = 5780 # int(np.round(pixel_ventral*ratio_ventral))# 5780
    # percent_OLM_CA1 = np.linspace(percent_dorsal,percent_ventral,len(map_y_locs))
    
    # cell_dist = np.round(percent_OLM_CA1/np.sum(percent_OLM_CA1)*N).astype(int)
    
    # diff = np.sum(cell_dist) - N
    # cell_dist = fix_N_diff(diff,cell_dist)
    norm_max = np.max([percent_dorsal, percent_ventral]) / (percent_dorsal + percent_ventral)
    n = 0
    cell_dist = np.zeros(N)
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            cell_dist[n] = y
            n += 1
    
    return cell_dist
    
## Add CA1 Trilaminar, use SOM data from this paper since TL may express SOM (Hippo.org) 
## Information is from 'Distribution of interneurons in the CA2 region of the rat hippocampus'
def CA1_Trilaminar(map_y_locs, N, map_y_func):
    #pixel_dorsal = 179.
    #ratio_dorsal = 8000./247

    #pixel_ventral = 215.
    #ratio_ventral = 4000./246

    #percent_dorsal = 12900 # int(np.round(pixel_dorsal*ratio_dorsal))# 12900
    #percent_ventral = 3980 # int(np.round(pixel_ventral*ratio_ventral))# 3980
    
    percent_dorsal = 8460 # int(np.round(pixel_dorsal*ratio_dorsal))# 8460
    percent_ventral = 5780 # int(np.round(pixel_ventral*ratio_ventral))# 5780
    # percent_Trilaminar_CA1 = np.linspace(percent_dorsal,percent_ventral,len(map_y_locs))
    
    # #cell_dist = np.round(percent_Trilaminar_CA1/np.sum(percent_Trilaminar_CA1)*N).astype(int)
    # cell_dist = np.ceil(percent_Trilaminar_CA1/np.sum(percent_Trilaminar_CA1)*N).astype(int)# otherwise the first row in ventral are all 0
    
    # diff = np.sum(cell_dist) - N
    
    # cell_dist = fix_N_diff(diff,cell_dist)
    norm_max = np.max([percent_dorsal, percent_ventral]) / (percent_dorsal + percent_ventral)
    n = 0
    cell_dist = np.zeros(N)
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            cell_dist[n] = y
            n += 1
    
    return cell_dist
    
## Add CA1 Neurogliaform, use NPY data from this paper since NG often express NPY+ (All nNOS1/NPY1 cells are either ivy cells or neurogliaform cells - from 'Quantitative assessment of CA1 local circuits: Knowledge base for interneuron-pyramidal cell connectivity')
## Information is from 'Whole-Brain Mapping the Direct Inputs of Dorsal and Ventral CA1 Projection Neurons'
def CA1_Neurogliaform(map_y_locs, N, map_y_func):
    #pixel_dorsal = 179.
    #ratio_dorsal = 8000./247

    #pixel_ventral = 215.
    #ratio_ventral = 4000./246

    percent_dorsal = 12900 # int(np.round(pixel_dorsal*ratio_dorsal))# 12900
    percent_ventral = 3980 # int(np.round(pixel_ventral*ratio_ventral))# 3980
    # percent_Neurogliaform_CA1 = np.linspace(percent_dorsal,percent_ventral,len(map_y_locs))
    
    # cell_dist = np.round(percent_Neurogliaform_CA1/np.sum(percent_Neurogliaform_CA1)*N).astype(int)
    
    # diff = np.sum(cell_dist) - N
    
    # cell_dist = fix_N_diff(diff,cell_dist)
    norm_max = np.max([percent_dorsal, percent_ventral]) / (percent_dorsal + percent_ventral)
    n = 0
    cell_dist = np.zeros(N)
    while n < N:
        y = np.random.uniform(0, 10)
        p = map_y_func(y) / norm_max
        roll = np.random.uniform(0, 1)
        if roll < p:
            cell_dist[n] = y
            n += 1
    
    return cell_dist
       
   
# Add CA1 Neurogliaform projecting, use SOM data from this paper since some NG also express SOM+
## Information is from 'Whole-Brain Mapping the Direct Inputs of Dorsal and Ventral CA1 Projection Neurons'

create_cells = {}

create_cells['DG'] = {}
create_cells['DG']['GC'] = DG_granulecells
create_cells['DG']['BC'] = DG_basketcells
create_cells['DG']['AAC'] = DG_axoaxoniccells
create_cells['DG']['HIPP'] = DG_hippcells
create_cells['DG']['HICAP'] = DG_hicapcells
create_cells['DG']['TML'] = DG_totalmolecularlayercells
create_cells['DG']['MC'] = DG_mossycells
create_cells['DG']['MOPP'] = DG_moppcells
create_cells['DG']['BCCCK'] = DG_cckbasketcells

create_cells['CA3'] = {}
create_cells['CA3']['PC'] = CA3_pyramidalcells
create_cells['CA3']['BC'] = CA3_basketcells
create_cells['CA3']['AAC'] = CA3_AAC
create_cells['CA3']['BCCCK'] = CA3_BCCCK
create_cells['CA3']['Bistratified'] = CA3_Bistratified
create_cells['CA3']['OLM'] = CA3_OLM
create_cells['CA3']['Trilaminar'] = CA3_Trilaminar
create_cells['CA3']['MFA'] = CA3_MFA

create_cells['CA1'] = {}
create_cells['CA1']['PC'] = CA1_pyramidalcells
create_cells['CA1']['BC'] = CA1_basketcells
create_cells['CA1']['AAC'] = CA1_AAC
create_cells['CA1']['BCCCK'] = CA1_BCCCK
create_cells['CA1']['Bistratified'] = CA1_Bistratified
create_cells['CA1']['OLM'] = CA1_OLM
create_cells['CA1']['Trilaminar'] = CA1_Trilaminar
create_cells['CA1']['Neurogliaform'] = CA1_Neurogliaform
