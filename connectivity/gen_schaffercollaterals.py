# This script must be called after the locations from createLocations.py are saved.
# It will use the neuron and mossy fiber synapse locations to generate the 
# connectivity for the neuronal network.
import numpy as np
import pickle
from numpy import pi
from scipy.special import erf
from scipy.interpolate import interp1d
from scipy import signal

def euclidean_v(v1,v2):
    return np.sqrt( (v1**2 + v2**2 ) )

def siggyR2(x,y,a,b):
    dist = np.sqrt((a*x)**2 + (b*y)**2)
    return dist/np.sqrt(1+dist**2)

def pdf(x):
    return 1/np.sqrt(2*pi) * np.exp(-x**2/2)

def cdf(x):
    return (1 + erf(x/np.sqrt(2))) / 2

def skew(x, y, A=1, e1=0, e2=0, w1=1, w2=1, a1=0, a2=0, theta=0):
	x_new = x*np.cos(theta) + y*np.sin(theta)
	y_new = -x*np.sin(theta) + y*np.cos(theta)
	t1 = (x_new-e1) / w1
	t2 = (y_new-e2) / w2
	output = A * (2. / w1) * (2. / w2) * pdf(t1) * pdf(t2) * cdf(a1*t1) * cdf(a2*t2)
	return output.ravel()

def gauss(x, sigma):
    return np.exp(-(x)**2/(2.*sigma**2))

#############
# LOAD DATA #
#############
with open('SchafferCollaterals/data_CA3c-CA1_con.pickle','rb') as f:
    schaffer_c = pickle.load(f, encoding='latin1')

with open('SchafferCollaterals/data_CA3b-CA1_con.pickle','rb') as f:
    schaffer_b = pickle.load(f, encoding='latin1')

with open('SchafferCollaterals/data_CA3a-CA1_con.pickle','rb') as f:
    schaffer_a = pickle.load(f, encoding='latin1')

with open("SchafferCollaterals/rad_ori_split_CA1.pickle", 'rb') as f:
    rad_ori_cj = pickle.load(f, encoding='latin1')

#################################
# GENERATE CA3-CA1 CONNECTIVITY #
#################################
# Need to individually create and not save prob_input for each cell because doing so would
# take too much memory
# 1. Create prob_input
# 2. Figure out the connected IDs
# 3. Rewrite prob_input for next cell

# Interpolating the axon probability coefficients across the septotemporal extent
fit_c = {}
fit_b = {}
fit_a = {}
for param in schaffer_c['params']:
    fit_c[param] = interp1d(schaffer_c['y'],schaffer_c['params'][param],kind='slinear')
    fit_b[param] = interp1d(schaffer_b['y'],schaffer_b['params'][param],kind='slinear')
    fit_a[param] = interp1d(schaffer_a['y'],schaffer_a['params'][param],kind='slinear')

# Interpolating the amount of axons in the stratum radiatum versues stratum oriens #
# across the tranverse extent
x_interp = np.linspace(0,1,1000)
dx = 1.0/3

rad_ori_cspline = {}
rad_ori_cspline['rad'] = signal.cspline1d_eval(rad_ori_cj['rad'], x_interp, dx=dx, x0=0)
rad_ori_cspline['ori'] = signal.cspline1d_eval(rad_ori_cj['ori'], x_interp, dx=dx, x0=0)

def get_parameters(y_pre, reg):
    if reg == 'a':
        A = fit_a['A'](y_pre)
        e1 = fit_a['e1'](y_pre)
        e2 = fit_a['e2'](y_pre)
        w1 = fit_a['w1'](y_pre)
        w2 = fit_a['w2'](y_pre)
        a1 = fit_a['a1'](y_pre)
        a2 = fit_a['a2'](y_pre)
        theta = fit_a['theta'](y_pre)

    if reg == 'b':
        A = fit_b['A'](y_pre)
        e1 = fit_b['e1'](y_pre)
        e2 = fit_b['e2'](y_pre)
        w1 = fit_b['w1'](y_pre)
        w2 = fit_b['w2'](y_pre)
        a1 = fit_b['a1'](y_pre)
        a2 = fit_b['a2'](y_pre)
        theta = fit_b['theta'](y_pre)

    if reg == 'c':
        A = fit_c['A'](y_pre)
        e1 = fit_c['e1'](y_pre)
        e2 = fit_c['e2'](y_pre)
        w1 = fit_c['w1'](y_pre)
        w2 = fit_c['w2'](y_pre)
        a1 = fit_c['a1'](y_pre)
        a2 = fit_c['a2'](y_pre)
        theta = fit_c['theta'](y_pre)

    return A, e1, e2, w1, w2, a1, a2, theta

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
        max_x = map_x_bounds["map"][yind]
        num_x = int(max_x / res)
        xs = res * np.arange(num_x)
        y = res * yind
        for x in xs:
            x_post.append(x)
            y_post.append(y)
            x_stnd.append(x / max_x)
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
        
        # A, e1, e2, w1, w2, a1, a2, theta = get_parameters(y_pre, reg)
        axon_parameters[preID] = get_parameters(y_pre, reg)
        # prob = skew(x_stnd, y_stnd, A, e1, e2, w1, w2, a1, a2, theta)
        prob = skew(x_stnd, y_stnd, *axon_parameters[preID])

        max_x = map_x_bounds["map"][yind]
        x_norm = x_pre / max_x
        layer_factors[preID] = {}
        layer_factors[preID]['radiatum'] = signal.cspline1d_eval(rad_ori_cj['rad'], x_norm, dx=dx, x0=0)
        layer_factors[preID]['oriens'] = signal.cspline1d_eval(rad_ori_cj['ori'], x_norm, dx=dx, x0=0)
        
        norm_factor[ipre] = prob.max() * res * res
    
    return norm_factor, axon_parameters, layer_factors

def _compute_axon_distribution_legacy(post_loc, x_pre, y_pre, pre_IDs, layer, septotemporal_length, res, map_x_bounds, CAregion, CA3_axon_parameters):

    # Standardize postsynaptic neuron's coordinates
    yind = int(post_loc[1] / res)
    max_x = map_x_bounds["map"][yind]
    x_stnd = post_loc[0] / max_x
    y_stnd = post_loc[1] / septotemporal_length
    x_stnd *= 250
    y_stnd *= 250

    # Compute probabilities
    pdf = np.zeros(len(pre_IDs))
    for ipre, preID in enumerate(pre_IDs):
        yind = int(y_pre[ipre] / res)
        if layer == "radiatum":
            layer_factor = CA3_axon_parameters["layer_factors"][preID]["radiatum"]
        if "oriens" in layer:
            if layer.endswith("Distal"):
                layer_factor = 0.9 * CA3_axon_parameters["layer_factors"][preID]["oriens"]
            else:
                layer_factor = 0.1 * CA3_axon_parameters["layer_factors"][preID]["oriens"]
        if layer == "pyramidale":
            layer_factor = 0.05
        
        reg = CAregion[str(preID)]
        params = CA3_axon_parameters["pdf_parameters"][preID]
        prob = skew(x_stnd, y_stnd, *params)
        prob /= CA3_axon_parameters["norm_factors"][ipre]
        prob *= layer_factor
        
        pdf[ipre] = prob
    
    return pdf

##############################################################################
# [fast] Vectorised, bit-identical version of compute_axon_distribution.
##############################################################################
_TWO = 2.0
_INV_SQRT_2PI = 1/np.sqrt(2*pi)
_SQRT2 = np.sqrt(2)

def _fast_cache(CA3_axon_parameters, pre_IDs):
    c = CA3_axon_parameters.get("_fast_cache")
    n = len(pre_IDs)
    if c is not None and c["n"] == n and np.array_equal(c["ids"], pre_IDs):
        return c
    P = np.array([[float(np.asarray(v)) for v in CA3_axon_parameters["pdf_parameters"][pid]] for pid in pre_IDs], dtype=np.float64)
    lf = CA3_axon_parameters["layer_factors"]
    rad = np.array([np.asarray(lf[pid]["radiatum"], dtype=np.float64).reshape(-1)[0] for pid in pre_IDs])
    ori = np.array([np.asarray(lf[pid]["oriens"], dtype=np.float64).reshape(-1)[0] for pid in pre_IDs])
    A, e1, e2, w1, w2, a1, a2, theta = [np.ascontiguousarray(P[:, k]) for k in range(8)]
    c = {"n": n, "ids": np.array(pre_IDs, copy=True),
         "e1": e1, "e2": e2, "w1": w1, "w2": w2, "a1": a1, "a2": a2,
         "cos": np.cos(theta), "sin": np.sin(theta),
         "c12": A * (2. / w1) * (2. / w2),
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
    if not (layer == "radiatum" or "oriens" in layer or layer == "pyramidale") or len(pre_IDs) == 0:
        return _compute_axon_distribution_legacy(post_loc, x_pre, y_pre, pre_IDs, layer, septotemporal_length, res, map_x_bounds, CAregion, CA3_axon_parameters)

    # Standardize postsynaptic neuron's coordinates (identical to legacy)
    yind = int(post_loc[1] / res)
    max_x = map_x_bounds["map"][yind]
    x_stnd = post_loc[0] / max_x
    y_stnd = post_loc[1] / septotemporal_length
    x_stnd *= 250
    y_stnd *= 250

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
        return base * c["radiatum"]
    if "oriens" in layer:
        if layer.endswith("Distal"):
            return base * c["oriens09"]
        return base * c["oriens01"]
    return base * 0.05   # pyramidale

def connect_schaffercollaterals(IDs_post, IDrange_CA3PC, septotemporal_length, Locs, res, map_x_bounds, CAregion, num_syn):
    N_CA3PC = IDrange_CA3PC[1] - IDrange_CA3PC[0] + 1
    IDs_CA3PC = np.arange(IDrange_CA3PC[0], IDrange_CA3PC[1]+1)    
    N_post = len(IDs_post)
    pdf_rad = np.zeros((N_post, N_CA3PC))
    pdf_ori = np.zeros((N_post, N_CA3PC))
    x_stnd = np.zeros(N_post)
    y_stnd = np.zeros(N_post)
    for idx, postID in enumerate(IDs_post):
        yind = int((septotemporal_length-Locs[postID][1]) / res)
        max_x = map_x_bounds["map"][yind]
        x_stnd[idx] = Locs[postID][0] / max_x
        y_stnd[idx] = Locs[postID][1] / septotemporal_length
    
    x_stnd *= 250
    y_stnd *= 250
    
    for ipre, preID in enumerate(IDs_CA3PC):
        x_pre = Locs[preID][0]
        y_pre = Locs[preID][1]
        
        yind = int(y_pre/res)
        rad_factor = rad_ori_cspline['rad'][yind]
        ori_factor = rad_ori_cspline['ori'][yind]
        
        reg = CAregion[str(preID)]#[()]#.decode('utf-8')
        if reg == 'a':
            A = fit_a['A'](y_pre)
            e1 = fit_a['e1'](y_pre)
            e2 = fit_a['e2'](y_pre)
            w1 = fit_a['w1'](y_pre)
            w2 = fit_a['w2'](y_pre)
            a1 = fit_a['a1'](y_pre)
            a2 = fit_a['a2'](y_pre)
            theta = fit_a['theta'](y_pre)
        
        if reg == 'b':
            A = fit_b['A'](y_pre)
            e1 = fit_b['e1'](y_pre)
            e2 = fit_b['e2'](y_pre)
            w1 = fit_b['w1'](y_pre)
            w2 = fit_b['w2'](y_pre)
            a1 = fit_b['a1'](y_pre)
            a2 = fit_b['a2'](y_pre)
            theta = fit_b['theta'](y_pre)
        
        if reg == 'c':
            A = fit_c['A'](y_pre)
            e1 = fit_c['e1'](y_pre)
            e2 = fit_c['e2'](y_pre)
            w1 = fit_c['w1'](y_pre)
            w2 = fit_c['w2'](y_pre)
            a1 = fit_c['a1'](y_pre)
            a2 = fit_c['a2'](y_pre)
            theta = fit_c['theta'](y_pre)
        
        prob = skew(x_stnd,y_stnd,A,e1,e2,w1,w2,a1,a2,theta)
        if np.sum(prob) > 0:
            prob /= np.sum(prob)
        
        pdf_rad[:, ipre] = rad_factor*prob
        pdf_ori[:, ipre] = ori_factor*prob
    
    con = {}
    con['radiatum'] = {}
    con['oriensDistal'] = {}
    con['oriensProximal'] = {}
    for ipost, postID in enumerate(IDs_post):
        for layer in con:
            con[layer][postID] = np.zeros(num_syn[layer][postID], dtype=int)
        
        # Normalize the probabilities
        pdf_rad[ipost] /= np.sum(pdf_rad[ipost])
        pdf_ori[ipost] /= np.sum(pdf_ori[ipost])
        
        cdf_rad = np.cumsum(pdf_rad[ipost])
        cdf_ori = np.cumsum(pdf_ori[ipost])
        
        # Connect CA3 to CA3
        np.random.seed(postID)
        rolls = np.random.uniform(0, 1, num_syn['radiatum'][postID])
        for jj in range(num_syn['radiatum'][postID]):
            roll = rolls[jj]
            preID = IDs_CA3PC[cdf_rad>=roll][0]
            con['radiatum'][postID][jj] = preID
        
        rolls = np.random.uniform(0, 1, num_syn['oriensDistal'][postID])
        for jj in range(num_syn['oriensDistal'][postID]):
            roll = rolls[jj]
            preID = IDs_CA3PC[cdf_ori>=roll][0]
            con['oriensDistal'][postID][jj] = preID
        
        rolls = np.random.uniform(0, 1, num_syn['oriensProximal'][postID])
        for jj in range(num_syn['oriensProximal'][postID]):
            roll = rolls[jj]
            preID = IDs_CA3PC[cdf_ori>=roll][0]
            con['oriensProximal'][postID][jj] = preID
    
    return con

# End of file
