########################################################################
# Calculate connectivity probabilities for all CA3 cells to each other #
########################################################################
# Parallely distribute CA3 associative connectivity
from scipy.special import erf
import pickle
from scipy import interpolate, signal
import numpy as np

def siggyR2(x,y,a,b):
    dist = np.sqrt((a*x)**2 + (b*y)**2)
    return dist/np.sqrt(1+dist**2)

def pdf(x):
    return 1/np.sqrt(2*np.pi) * np.exp(-x**2/2)

def cdf(x):
    return (1 + erf(x/np.sqrt(2))) / 2

def skew(x, y, e1=0, e2=0, w1=1, w2=1, a1=0, a2=0, theta=0):
    x_new = x*np.cos(theta) + y*np.sin(theta)
    y_new = -x*np.sin(theta) + y*np.cos(theta)
    t1 = (x_new-e1) / w1
    t2 = (y_new-e2) / w2
    output = (2. / w1) * (2. / w2) * pdf(t1) * pdf(t2) * cdf(a1*t1) * cdf(a2*t2)
    return output.ravel()

with open('Associational/CA3assoc_spline_data_less-skew.pickle', 'rb') as f:
	spline_data = pickle.load(f, encoding='latin1')

with open('Associational/rad_ori_split.pickle', 'rb') as f:
	rad_ori_cj = pickle.load(f, encoding='latin1')

##################################################
# Fit the parameter data to a first-order spline #
##################################################
spline_fits = {}
for param in spline_data:
    spline_fits[param] = {}
    for area in spline_data[param]:
        if param == 'Parameters':
            spline_fits[param][area] = {}
            for key in spline_data[param][area]:
                spline_fits[param][area][key] = interpolate.interp1d(spline_data[param][area][key]['x'], spline_data[param][area][key]['y'], kind=1)
        else:
            spline_fits[param][area] = interpolate.interp1d(spline_data[param][area]['x'], spline_data[param][area]['y'], kind=1)

pnames = []
pnames.append('X Location')
pnames.append('Y Location')
pnames.append('X Scale')
pnames.append('Y Scale')
pnames.append('X Skew')
pnames.append('Y Skew')
pnames.append('Theta')

dx = 1.0/3
CA3c_stnd_mid = 41.5
CA3b_stnd_mid = 124.5
CA3a_stnd_mid = 207.5

def get_parameters(x_loc, y_loc, reg, map_x_bounds, septotemporal_length, res):
    celltype = 'CA3' + reg
    
    yind = int((septotemporal_length - y_loc)/res)
    min_x = -map_x_bounds['map'][yind]
    max_x = map_x_bounds['CA3a'][yind]
    width = max_x - min_x
    
    x_stnd = 249 * (x_loc - min_x) / width
    
    params = np.zeros(7)
    params[0] = spline_fits['Parameters'][celltype][pnames[0]](y_loc)
    params[1] = spline_fits['Parameters'][celltype][pnames[1]](y_loc)
    params[2] = spline_fits['Parameters'][celltype][pnames[2]](y_loc)
    params[3] = spline_fits['Parameters'][celltype][pnames[3]](y_loc)
    params[4] = spline_fits['Parameters'][celltype][pnames[4]](y_loc)
    params[5] = spline_fits['Parameters'][celltype][pnames[5]](y_loc)
    params[6] = spline_fits['Parameters'][celltype][pnames[6]](y_loc)
    
    # Apply offset to location parameters to center mode of distribution
    # in middle of CA3 subfield
    offset_x = spline_fits['X Offset'][celltype](y_loc)
    offset_y = spline_fits['Y Offset'][celltype](y_loc)
    
    offset_x0 = offset_x*np.cos(params[6])
    offset_x1 = offset_x*np.sin(params[6])
    offset_y0 = offset_y*np.sin(params[6])
    offset_y1 = offset_y*np.cos(params[6])
    
    params[0] += offset_y0+offset_x0
    params[1] += offset_y1-offset_x1
    
    # Apply offset to location parameters based on cell's position within
    # CA3 subfield
    if celltype == 'CA3c':
        offset_x = x_stnd-CA3c_stnd_mid
    elif celltype == 'CA3b':
        offset_x = x_stnd-CA3b_stnd_mid
    elif celltype == 'CA3a':
        offset_x = x_stnd-CA3a_stnd_mid	
    
    offset_x0 = offset_x*np.cos(params[6])
    offset_x1 = offset_x*np.sin(params[6])	
    
    params[0] += offset_x0
    params[1] -= offset_x1

    return params
    
def get_axon_parameters(IDrange_CA3PC, septotemporal_length, Locs, res, map_x_bounds, CAregion):
    N_CA3PC = IDrange_CA3PC[1] - IDrange_CA3PC[0] + 1
    IDs_CA3PC = np.arange(IDrange_CA3PC[0], IDrange_CA3PC[1]+1)    
    
    x_post = []
    y_post = []
    x_stnd = []
    y_stnd = []
    num_y = len(map_x_bounds["map"])
    for ii in range(num_y):
        yind = num_y - (ii + 1)
        min_x = -map_x_bounds['map'][yind]
        max_x = map_x_bounds['CA3a'][yind]
        width = max_x - min_x
        
        num_x = int(width / res)
        xs = res * np.arange(num_x)
        y = res * yind
        for x in xs:
            x_post.append(x + min_x)
            y_post.append(y)
            x_stnd.append(x / width)
            y_stnd.append(y / septotemporal_length)
    
    x_post = np.array(x_post)
    y_post = np.array(y_post)

    x_stnd = 250 * np.array(x_stnd)
    y_stnd = 250 * np.array(y_stnd)
    
    norm_factor = np.zeros(N_CA3PC)
    axon_parameters = {}
    layer_factors = {}
    for ipre, preID in enumerate(IDs_CA3PC):
        x_pre = Locs[preID][0]
        y_pre = Locs[preID][1]
        yind = num_y - (int(y_pre/res) + 1)
        reg = CAregion[str(preID)]
        
        axon_parameters[preID] = get_parameters(x_pre, y_pre, reg, map_x_bounds, septotemporal_length, res)
        prob = skew(x_stnd, y_stnd, *axon_parameters[preID])

        min_x = -map_x_bounds['map'][yind]
        max_x = map_x_bounds['CA3a'][yind]
        width = max_x - min_x
        x_norm = (x_pre - min_x) / width
        layer_factors[preID] = {}
        layer_factors[preID]["radiatum"] = signal.cspline1d_eval(rad_ori_cj['rad'], x_norm, dx=dx, x0=0)
        layer_factors[preID]["oriens"] = signal.cspline1d_eval(rad_ori_cj['ori'], x_norm, dx=dx, x0=0)
        
        norm_factor[ipre] = prob.max() * res * res
    
    return norm_factor, axon_parameters, layer_factors

def _compute_axon_distribution_legacy(post_loc, x_pre, y_pre, pre_IDs, layer, septotemporal_length, res, map_x_bounds, CAregion, CA3_axon_parameters):
    
    # Standardize postsynaptic neuron's coordinates
    yind = int((septotemporal_length - post_loc[1]) / res)
    min_x = -map_x_bounds["map"][yind]
    max_x = map_x_bounds["CA3a"][yind]
    width = max_x - min_x
    x_norm = (post_loc[0] - min_x) / width
   # y_norm = 1 - post_loc[1] / septotemporal_length ## y-flip!
    y_norm = post_loc[1] / septotemporal_length
    x_stnd = 250 * x_norm
    y_stnd = 250 * y_norm
    
    # Compute probabilities
    pdf = np.zeros(len(pre_IDs))
    for ipre, preID in enumerate(pre_IDs):
        yind = len(map_x_bounds["map"]) - (int(y_pre[ipre] / res) + 1)
        min_x = -map_x_bounds['map'][yind]
        max_x = map_x_bounds['CA3a'][yind]
        width = max_x - min_x
        x_norm = (x_pre[ipre] - min_x) / width
        
        if layer == "radiatum":
            layer_factor = CA3_axon_parameters["layer_factors"][preID]["radiatum"]
        if "oriens" in layer:
            if layer.endswith("Distal"):
                layer_factor = 0.9 * CA3_axon_parameters["layer_factors"][preID]["oriens"]
            else:
                layer_factor = 0.1 * CA3_axon_parameters["layer_factors"][preID]["oriens"]
        
        reg = CAregion[str(preID)]
        params = CA3_axon_parameters["pdf_parameters"][preID]
        prob = skew(x_stnd, y_stnd, *params)
        prob /= CA3_axon_parameters["norm_factors"][ipre]
        prob *= layer_factor
        
        pdf[ipre] = prob
    
    return pdf
    
##############################################################################
# [fast] Vectorised, bit-identical version of compute_axon_distribution.
# Same floating-point operations in the same order as the scalar loop
# (x**2 on a numpy scalar is C pow(), reproduced with np.float_power).
##############################################################################
_TWO = 2.0
_INV_SQRT_2PI = 1/np.sqrt(2*np.pi)
_SQRT2 = np.sqrt(2)

def _fast_cache(CA3_axon_parameters, pre_IDs):
    c = CA3_axon_parameters.get("_fast_cache")
    n = len(pre_IDs)
    if c is not None and c["n"] == n and np.array_equal(c["ids"], pre_IDs):
        return c
    P = np.array([np.asarray(CA3_axon_parameters["pdf_parameters"][pid], dtype=np.float64).reshape(-1) for pid in pre_IDs])
    lf = CA3_axon_parameters["layer_factors"]
    rad = np.array([np.asarray(lf[pid]["radiatum"], dtype=np.float64).reshape(-1)[0] for pid in pre_IDs])
    ori = np.array([np.asarray(lf[pid]["oriens"], dtype=np.float64).reshape(-1)[0] for pid in pre_IDs])
    e1, e2, w1, w2, a1, a2, theta = [np.ascontiguousarray(P[:, k]) for k in range(7)]
    c = {"n": n, "ids": np.array(pre_IDs, copy=True),
         "e1": e1, "e2": e2, "w1": w1, "w2": w2, "a1": a1, "a2": a2,
         "cos": np.cos(theta), "sin": np.sin(theta),
         "c12": (2. / w1) * (2. / w2),
         "norm": np.asarray(CA3_axon_parameters["norm_factors"], dtype=np.float64)[:n],
         "radiatum": rad, "oriens09": 0.9 * ori, "oriens01": 0.1 * ori,
         "last_key": None, "last_base": None}
    CA3_axon_parameters["_fast_cache"] = c
    return c

def _pdf_vec(x):
    return _INV_SQRT_2PI * np.exp(-np.float_power(x, _TWO)/2)

def _cdf_vec(x):
    return (1 + erf(x/_SQRT2)) / 2

def compute_axon_distribution(post_loc, x_pre, y_pre, pre_IDs, layer, septotemporal_length, res, map_x_bounds, CAregion, CA3_axon_parameters):
    if not (layer == "radiatum" or "oriens" in layer) or len(pre_IDs) == 0:
        return _compute_axon_distribution_legacy(post_loc, x_pre, y_pre, pre_IDs, layer, septotemporal_length, res, map_x_bounds, CAregion, CA3_axon_parameters)

    # Standardize postsynaptic neuron's coordinates (identical to legacy)
    yind = int((septotemporal_length - post_loc[1]) / res)
    min_x = -map_x_bounds["map"][yind]
    max_x = map_x_bounds["CA3a"][yind]
    width = max_x - min_x
    x_norm = (post_loc[0] - min_x) / width
    y_norm = post_loc[1] / septotemporal_length
    x_stnd = 250 * x_norm
    y_stnd = 250 * y_norm

    c = _fast_cache(CA3_axon_parameters, pre_IDs)
    key = (float(x_stnd), float(y_stnd))
    if c["last_key"] == key:
        base = c["last_base"]
    else:
        x_new = x_stnd*c["cos"] + y_stnd*c["sin"]
        y_new = -x_stnd*c["sin"] + y_stnd*c["cos"]
        t1 = (x_new-c["e1"]) / c["w1"]
        t2 = (y_new-c["e2"]) / c["w2"]
        base = c["c12"] * _pdf_vec(t1) * _pdf_vec(t2) * _cdf_vec(c["a1"]*t1) * _cdf_vec(c["a2"]*t2)
        base /= c["norm"]
        c["last_key"] = key
        c["last_base"] = base

    if layer == "radiatum":
        lf = c["radiatum"]
    elif layer.endswith("Distal"):
        lf = c["oriens09"]
    else:
        lf = c["oriens01"]
    return base * lf

def create_associational(IDrange, septotemporal_length, Locs, res, map_x_bounds, CAregion):
    # Converting all locations into standard space
    N_CA3PC = IDrange[1] - IDrange[0]+1
    IDs_CA3PC = np.arange(IDrange[0], IDrange[1]+1)
    x_stnd = np.zeros(N_CA3PC)
    y_stnd = np.zeros(N_CA3PC)
    for idx, ID in enumerate(IDs_CA3PC):
        yind = int((septotemporal_length-Locs[ID][1])/res)
        min_x = -map_x_bounds['map'][yind]
        max_x = map_x_bounds['CA3a'][yind]
        width = max_x - min_x
        
        x_stnd[idx] = (Locs[ID][0] - min_x)/width
        y_stnd[idx] = Locs[ID][1]/septotemporal_length
    
    x_stnd *= 249
    y_stnd *= 249
    
    ################################################
    # Assign parameters to the CA3 pyramidal cells #
    ################################################
    dx = 1.0/3
    CA3c_stnd_mid = 41.5
    CA3b_stnd_mid = 124.5
    CA3a_stnd_mid = 207.5
    params = np.zeros((N_CA3PC, 7))
    weight = np.zeros(N_CA3PC)
    rad_factor = np.zeros(N_CA3PC)
    ori_factor = np.zeros(N_CA3PC)
    for idx, ID in enumerate(IDs_CA3PC):
        y_loc = Locs[ID][1]
        celltype = 'CA3' + CAregion[str(ID)]#[()]#.decode('utf-8')
        x_norm = x_stnd[idx]/249
        
        params[idx][0] = spline_fits['Parameters'][celltype][pnames[0]](y_loc)
        params[idx][1] = spline_fits['Parameters'][celltype][pnames[1]](y_loc)
        params[idx][2] = spline_fits['Parameters'][celltype][pnames[2]](y_loc)
        params[idx][3] = spline_fits['Parameters'][celltype][pnames[3]](y_loc)
        params[idx][4] = spline_fits['Parameters'][celltype][pnames[4]](y_loc)
        params[idx][5] = spline_fits['Parameters'][celltype][pnames[5]](y_loc)
        params[idx][6] = spline_fits['Parameters'][celltype][pnames[6]](y_loc)
        
        # Apply offset to location parameters to center mode of distribution
        # in middle of CA3 subfield
        offset_x = spline_fits['X Offset'][celltype](y_loc)
        offset_y = spline_fits['Y Offset'][celltype](y_loc)
        
        offset_x0 = offset_x*np.cos(params[idx][6])
        offset_x1 = offset_x*np.sin(params[idx][6])
        offset_y0 = offset_y*np.sin(params[idx][6])
        offset_y1 = offset_y*np.cos(params[idx][6])
        
        params[idx][0] += offset_y0+offset_x0
        params[idx][1] += offset_y1-offset_x1
        
        # Apply offset to location parameters based on cell's position within
        # CA3 subfield
        if celltype == 'CA3c':
            offset_x = x_stnd[idx]-CA3c_stnd_mid
        elif celltype == 'CA3b':
            offset_x = x_stnd[idx]-CA3b_stnd_mid
        elif celltype == 'CA3a':
            offset_x = x_stnd[idx]-CA3a_stnd_mid	
        
        offset_x0 = offset_x*np.cos(params[idx][6])
        offset_x1 = offset_x*np.sin(params[idx][6])	
        params[idx][0] += offset_x0
        params[idx][1] -= offset_x1
        
        # Calculate the weighting for the distributions
        p = skew(x_stnd, y_stnd, *params[idx])
        weight[idx] = spline_fits['Weighted Area'][celltype](y_loc)/p.max()
        
        # Calculate rad and ori factors
        rad_factor[idx] = signal.cspline1d_eval(rad_ori_cj['rad'], x_norm, dx=dx, x0=0)
        ori_factor[idx] = signal.cspline1d_eval(rad_ori_cj['ori'], x_norm, dx=dx, x0=0)
    
    return params, weight, rad_factor, ori_factor

####################################################
# Connecting the CA3 pyramidal cells to each other #
####################################################
def connect_associational(IDs_post, IDrange_CA3PC, septotemporal_length, Locs, res, map_x_bounds, num_syn, params_assoc, weight_assoc, rad_factor, ori_factor):
    # Converting all locations into standard space
    N_CA3PC = IDrange_CA3PC[1] - IDrange_CA3PC[0] + 1
    IDs_CA3PC = np.arange(IDrange_CA3PC[0], IDrange_CA3PC[1]+1)
    
    N_post = len(IDs_post)
    
    x_stnd = np.zeros(N_post)
    y_stnd = np.zeros(N_post)
    for idx, ID in enumerate(IDs_post):
        yind = int((septotemporal_length-Locs[ID][1])/res)
        min_x = -map_x_bounds['map'][yind]
        max_x = map_x_bounds['CA3a'][yind]
        width = max_x - min_x
        
        x_stnd[idx] = (Locs[ID][0] - min_x)/width
        y_stnd[idx] = Locs[ID][1]/septotemporal_length
    
    x_stnd *= 249
    y_stnd *= 249
    
    # Precompute probabilities
    rad_prob = np.zeros((N_post, N_CA3PC))
    ori_prob = np.zeros((N_post, N_CA3PC))
    for ipre, preID in enumerate(IDs_CA3PC):
        prob = weight_assoc[ipre]*skew(x_stnd, y_stnd, *params_assoc[ipre])
        rad_prob[:, ipre] = prob*rad_factor[ipre]
        ori_prob[:, ipre] = prob*ori_factor[ipre]
    
    # Reduce probability of a CA3 PC connecting to itself
    if N_post == N_CA3PC:
        rad_prob[np.arange(N_CA3PC), np.arange(N_CA3PC)] *= 0.1 #0.1
        ori_prob[np.arange(N_CA3PC), np.arange(N_CA3PC)] *= 0.1 #0.1
    
    con = {}
    con['radiatum'] = {}
    con['oriensDistal'] = {}
    con['oriensProximal'] = {}
    for ipost, postID in enumerate(IDs_post):
        for layer in con:
            con[layer][postID] = np.zeros(num_syn[layer][postID], dtype=int)
        
        rad_prob[ipost] /= np.sum(rad_prob[ipost])
        rad_prob[ipost] = np.cumsum(rad_prob[ipost])
        ori_prob[ipost] /= np.sum(ori_prob[ipost])
        ori_prob[ipost] = np.cumsum(ori_prob[ipost])
        
        '''
        rad_prob = np.zeros(N_CA3PC)
        ori_prob = np.zeros(N_CA3PC)
        for ipre, preID in enumerate(IDs_CA3PC):
            # Calculate the probability of postCell based on preCell's distribution
            prob = weight_assoc[ipre]*skew(x_stnd[ipost], y_stnd[ipost], *params_assoc[ipre])
            if ipre == ipost:
                prob *= 0.01
            
            rad_prob[ipre] = rad_factor[ipre]*prob
            ori_prob[ipre] = ori_factor[ipre]*prob
        
        rad_prob /= np.sum(rad_prob)
        rad_prob = np.cumsum(rad_prob)
        
        ori_prob /= np.sum(ori_prob)
        ori_prob = np.cumsum(ori_prob)
        '''
        
        # Calculate the weighted average of all of the probabilities  
        np.random.seed(postID)
        for ii in range(num_syn['radiatum'][postID]):
            roll = np.random.uniform(0,1)
            preID = IDs_CA3PC[rad_prob[ipost]>=roll][0]
            con['radiatum'][postID][ii] = preID
        
        for ii in range(num_syn['oriensDistal'][postID]):
            roll = np.random.uniform(0,1)
            preID = IDs_CA3PC[ori_prob[ipost]>=roll][0]
            con['oriensDistal'][postID][ii] = preID
        
        for ii in range(num_syn['oriensProximal'][postID]):
            roll = np.random.uniform(0,1)
            preID = IDs_CA3PC[ori_prob[ipost]>=roll][0]
            con['oriensProximal'][postID][ii] = preID
    
    return con
