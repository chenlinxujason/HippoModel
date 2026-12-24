# This script generates the connectivity between dentate granule cells and 
# CA3 neurons.
from scipy import signal
import pickle
import numpy as np
import matplotlib.pyplot as plt
np.random.seed(149)

def euclidean_v(v1,v2):
    return np.sqrt( (v1**2 + v2**2 ) )

######################################
# GENERATE GRANULE CELL MOSSY FIBERS #
######################################
# Synapse factors
# From Acsady et al. 1998
d_factor = 0.86 
# Could represent a "roughness" factor that
# describes the squiggliness of the mossy fiber

# Large mossy boutons (Excitatory)
CA3c_dist = 0.162/d_factor
CA3c_stdev = 0.0126/d_factor
CA3b_dist = 0.223/d_factor
CA3b_stdev = 0.0190/d_factor
CA3a_dist = 0.345/d_factor
CA3a_stdev = 0.0275/d_factor

#########################
# Creating Mossy Fibers #
#########################
ST = [10.00, 9.600, 9.200, 8.800, 8.400, 8.000, 7.600, 7.200, 6.800, 6.400, 6.000, 5.600, 5.200, 4.800, 4.400, 4.000, 3.600, 3.200, 2.800, 2.400, 2.000, 1.600, 1.200, 0.800, 0.400, 0]
ST.reverse()

y1 = [0.000, 0.040, 0.040, 0.040, 0.040, 0.040, 0.040, 0.040, 0.040, 0.040, 0.040, 0.040, 0.040, 0.040, 0.040, 0.040, 0.040, 0.040, 0.040, 0.040, 0.040, 0.040, 0.040, 0.027, 0.013, 0]
y2 = [0.000, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.053, 0.027, 0]
y3 = [0.000, 0.100, 0.100, 0.110, 0.110, 0.110, 0.110, 0.110, 0.110, 0.110, 0.110, 0.110, 0.110, 0.110, 0.110, 0.110, 0.110, 0.110, 0.110, 0.110, 0.110, 0.110, 0.110, 0.073, 0.037, 0]
y4 = [0.000, 0.120, 0.120, 0.120, 0.120, 0.120, 0.120, 0.120, 0.120, 0.120, 0.120, 0.120, 0.120, 0.120, 0.120, 0.120, 0.120, 0.120, 0.120, 0.120, 0.120, 0.120, 0.120, 0.080, 0.040, 0]
y5 = [0.000, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.080, 0.053, 0.027, 0]
y6 = [0.000, -0.50, -0.50, -0.50, -0.50, -0.50, -0.50, -0.50, -0.50, -0.50, -0.50, -0.50, -0.50, -0.50, -0.50, -0.50, -0.50, -0.50, -0.50, -0.50, -0.50, -0.50, -0.50, -0.33, -0.17, 0]
y7 = [0.000, -1.27, -1.27, -1.27, -1.27, -1.27, -1.27, -1.27, -1.27, -1.27, -1.27, -1.27, -1.27, -1.27, -1.27, -1.27, -1.27, -1.27, -1.27, -1.27, -1.27, -1.27, -1.20, -0.80, -0.40, 0]

ys = [y1, y2, y3, y4, y5, y6, y7]
for ii in range(len(ys)):
    ys[ii].reverse()

# Factor that changes synapse formation probability as a function of
# septo-temporal position to result in a generally even distribution
# of mossy fiber synapses throughout the CA3
with open('MossyFiber/data_MFsynFactor_noconditions.pickle', 'rb') as f:
    p_poly = pickle.load(f, encoding='latin1')['coeff']

f_poly = np.poly1d(p_poly)

def create_mossyfibers(IDranges, septotemporal_length, Locs, res, map_x_bounds):
    MF_path = {}
    MF_syn = {}
    for ID in range(IDranges[0],IDranges[1]+1):
        # Figuring out the entry point of the fiber in the CA3
        # The fiber begins at the septotemporal level of the GC soma
        yind = int((septotemporal_length-Locs[ID][1])/res)
        start = [-map_x_bounds['map'][yind], Locs[ID][1]]
        
        # Figuring out the end point of the fiber in the CA3
        end_y = Locs[ID][1]+np.interp(Locs[ID][1], ST, y7)
        end_y += np.interp(Locs[ID][1], ST, y7)*np.random.uniform(-0.1,0.1)
        end_x = -map_x_bounds['CA3a'][yind]
        end = [end_x, end_y]
        
        # Calculating the points through which the mossy fiber must travel
        # in order to reach the end-point
        x_points = np.linspace(start[0], end[0], len(ys)+1)
        MF_path[ID] = [ [], [] ]
        MF_path[ID][0].append(start[0])
        MF_path[ID][1].append(start[1])
        for ii in range(len(ys)-1):
            deviation = np.interp(Locs[ID][1], ST, ys[ii])
            noise = deviation*np.random.uniform(-0.2,0.2)
            interp_y = Locs[ID][1] + deviation + noise
            MF_path[ID][0].append(x_points[ii+1])
            MF_path[ID][1].append(interp_y)
        
        MF_path[ID][0].append(end[0])
        MF_path[ID][1].append(end[1])
        
        # Placing synapses
        # Using the CA3 region-based inter-synapse distances derived from Acsady et al. 1998 to
        # figure out where to place synapses along the fiber. As you travel from the CA3c to
        # CA3b to CA3a, the inter-synapse distances will be changed accordingly.
        MF_syn[ID] = []
        cj = signal.cspline1d(np.array(MF_path[ID][1]))
        dx = MF_path[ID][0][1]-MF_path[ID][0][0]
        axonx = np.linspace(MF_path[ID][0][0], MF_path[ID][0][-1], 1000)
        axony = signal.cspline1d_eval(cj, axonx, dx=dx, x0=start[0])
        
        # Bin sizes are variable but are based on the distance between points
        bin_size = np.sqrt( (axonx[1:]-axonx[:-1])**2 + (axony[1:]-axony[:-1])**2 )
        
        # Probability of having a synapse depends on transverse region of fiber
        # [fast] vectorised version of the per-segment loop (identical values)
        _yloc = np.array(axony[1:len(axonx)], dtype=np.float64)
        _xloc = axonx[1:]
        _yloc[_yloc < 0] = 0.005
        _yind = ((septotemporal_length-_yloc)/res).astype(int)
        _c_bound = -np.asarray(map_x_bounds['CA3c'])[_yind]
        _b_bound = -np.asarray(map_x_bounds['CA3b'])[_yind]
        rate = np.full(len(bin_size), 1/CA3a_dist)
        rate[(_c_bound <= _xloc) & (_xloc < _b_bound)] = 1/CA3b_dist
        rate[_xloc < _c_bound] = 1/CA3c_dist
        
        # Normalizing synapse distribution
        rate *= f_poly(Locs[ID][1])
        
        p = rate*bin_size
        
        # Generate boutons
        boutons = np.zeros(len(p))
        roll = np.random.uniform(0,1,len(p))
        boutons[roll < p] = 1
        
        # Save locations
        for ii in range(len(axonx)-1):
            if boutons[ii]:
                yloc = axony[ii+1]
                xloc = axonx[ii+1]
                if yloc < 0:
                    yloc = 0.005
                
                yind = int((septotemporal_length-yloc)/res)
                syn_loc = [xloc, yloc, np.sum(bin_size[:ii+1])/d_factor]
                MF_syn[ID].append(syn_loc)
    
    return MF_path, MF_syn

###################################
# CONNECT MOSSY FIBERS TO NEURONS #
###################################
# Mossy terminals can be on either en passant or on side branches 
# that are 1-30 um long (Acsady et al. 1998)
moss_ext = 0.03 * 10

# Filopodial extensions come out of mossy terminals (Inhibitory)
filo_ext = 0.05 * 10 # extensions were 2-50 um long

# Probability for connecting to a synapse is reduced by this factor
# every time a connection is made
prob = 0.9

# Ratio of inhibitory to excitatory connections (Acsady et al. 1998)
ratio_inh_exc = 4

class _Grid:
    """[fast] Uniform grid over 2-D points. candidates(x, y, r) returns, in
    ascending index order, a superset of all points whose distance to (x, y)
    can be <= r (a tiny safety margin covers floating-point rounding)."""
    def __init__(self, xs, ys, cell=0.1):
        self.n = len(xs)
        self.cell = cell
        if self.n == 0:
            return
        self.x0 = xs.min(); self.y0 = ys.min()
        self.nx = int((xs.max() - self.x0) / cell) + 1
        self.ny = int((ys.max() - self.y0) / cell) + 1
        ix = ((xs - self.x0) / cell).astype(np.int64)
        iy = ((ys - self.y0) / cell).astype(np.int64)
        lin = ix * self.ny + iy
        self.order = np.argsort(lin, kind="stable")
        self.start = np.searchsorted(lin[self.order], np.arange(self.nx * self.ny + 1))

    def candidates(self, x, y, r):
        if self.n == 0:
            return np.zeros(0, dtype=np.int64)
        if self.n < 20000:
            # small populations: testing every cell is cheaper (same result)
            return np.arange(self.n)
        R = r * (1 + 1e-9) + 1e-9 + self.cell * 1e-6
        ix0 = max(int(np.floor((x - R - self.x0) / self.cell)), 0)
        ix1 = min(int(np.floor((x + R - self.x0) / self.cell)), self.nx - 1)
        iy0 = max(int(np.floor((y - R - self.y0) / self.cell)), 0)
        iy1 = min(int(np.floor((y + R - self.y0) / self.cell)), self.ny - 1)
        if ix0 > ix1 or iy0 > iy1:
            return np.zeros(0, dtype=np.int64)
        parts = [self.order[self.start[ix * self.ny + iy0]: self.start[ix * self.ny + iy1 + 1]] for ix in range(ix0, ix1 + 1)]
        c = np.concatenate(parts) if parts else np.zeros(0, dtype=np.int64)
        c.sort()
        return c

def connect_mossyfibers(MF_path, MF_syn, IDs_post, IDranges_GC, Locs, x_post, y_post, CAregion, seed):
    # Split between excitatory and inhibitory
    n_cells = {}
    connected_MF = {}
    for e_type in IDs_post:
        n_cells[e_type] = len(IDs_post[e_type])
        connected_MF[e_type] = np.zeros(n_cells[e_type])
    
    IDs_GC = np.arange(IDranges_GC[0], IDranges_GC[1]+1)
    N_GC = len(IDs_GC)
    
    # Shuffle mossy fibers to prevent bias
    np.random.seed(seed)
    np.random.shuffle(IDs_GC)
    
     ## Acsády L, Kamondi A, Sík A, Freund T, Buzsáki G. GABAergic cells are the major postsynaptic targets of mossy fibers in the rat hippocampus. J Neurosci. 1998 May 1;18(9):3386-403.
    
    ## 600 should be across all interneurons of CA3!!
    ## ' a single mossy fiber can form approximately 37 synapses on a single CA3 pyramidal neuron and up to 600 synapses on GABAergic interneurons in the stratum lucidum of the CA3 region'
    
    ## Estimate what ratio of GABAergic synapse for different neuron type. Perplexity make up number: 0.2 BC, 0.15 BCCCK, 0.1 AAC, 0.2 BisC, 0.15 OLM, 0.1 TL, 0.1 MFA
    
    ## Or estimate based on the ratio of each neuron, from paper 'Quantitative assessment of CA1 local circuits: knowledge base for interneuron-pyramidal cell connectivity.' Normalize interneuron ratio for limited interneurons (i.e, less than full scale interneuron type, such as 40 interneurons)
    
    ## Or, Acsády 1997, 'Immunostaining for Substance PReceptor Labels GABAergic Cells WithDistinct Termination Patterns in theHippocampus'
    #sum_interneuron = np.sum([0.144,0.038,0.094,0.057,0.043,0.057,0.094])
    #r_BC = 0.144 / sum_interneuron # 0.144
    #r_AAC = 0.038 / sum_interneuron # 0.038 - 0.131
    #r_BCCCK = 0.094 / sum_interneuron# 0.094 - 0.33
    #r_BisC = 0.057 / sum_interneuron# 0.057 - 0.197
    #r_OLM = 0.043 / sum_interneuron# 0.043 - 0.149
    #r_TL = 0.057 / sum_interneuron# 0.057, use the same number as BisC
    #r_MFA = 0.094 / sum_interneuron# 0.094 - 0.33;
    # r_Ivy = 0.229 # 0.229
    
    ## Mossy fiber synapse distribution is based on the number of interneuron
    #sum_interneuron = np.sum([10800,2700,2817,4500,2117,2117,443])  # 
    #r_BC = 10800 / sum_interneuron # 51.95%
    #r_AAC = 2700 / sum_interneuron # 18.77%
    #r_BCCCK = 2817 / sum_interneuron# 2.12%
    #r_BisC = 4500 / sum_interneuron# 2.51%
    #r_OLM = 2117 / sum_interneuron# 11%
    #r_TL = 2117 / sum_interneuron# 11%, use the same number as BisC
    #r_MFA = 443 / sum_interneuron# 2.65%
    
    sum_interneuron = np.sum([3708,927,2368,1545,2117,2117,443])  # 
    r_BC = 3708 / sum_interneuron # 
    r_AAC = 927 / sum_interneuron # 
    r_BCCCK = 2368 / sum_interneuron# 
    r_BisC = 1545 / sum_interneuron# 
    r_OLM = 2117 / sum_interneuron# 
    r_TL = 2117 / sum_interneuron# 
    r_MFA = 443 / sum_interneuron# 
    
    ## GABAergic synapse = 600
    max_syn = {}
    max_syn["Exc"] = 200
    max_syn["Inh"] = 200 * ratio_inh_exc
        
    # Create connectivity data structure
    #if rank == 0:
    con = {}
    con['lucidum'] = {}
    con['oriensProximal'] = {}
    for layer in con:
        for e_type in IDs_post:
            for ID_CA3 in IDs_post[e_type]:
                con[layer][ID_CA3] = -np.ones(max_syn[e_type], dtype=int)
    
    dist_mfsyn = {}
    dist_mfsyn['lucidum'] = {}
    dist_mfsyn['oriensProximal'] = {}
    for layer in dist_mfsyn:
        for e_type in IDs_post:
            for ID_CA3 in IDs_post[e_type]:
                dist_mfsyn[layer][ID_CA3] = -np.ones(max_syn[e_type])
    #else:
    #    dist_mfsyn = {}
    
    offset = {}
    for e_type in IDs_post:
        for ID in IDs_post[e_type]:
            offset[ID] = 0
    
    # [fast] spatial grids over the postsynaptic cells
    _grids = {e_type: _Grid(np.asarray(x_post[e_type], dtype=np.float64), np.asarray(y_post[e_type], dtype=np.float64)) for e_type in IDs_post}

    #for ii in range(rank, N_GC, nhost):
    total_mossy_syn = 0
    for ii in range(N_GC):
        ID_GC = IDs_GC[ii]
        total_mossy_syn += len(MF_syn[ID_GC])
        np.random.seed(ID_GC)
        
        MF_div = {}
        MF_div['lucidum'] = []
        MF_div['oriensProximal'] = []
        
        MF_pathlength = {}
        MF_pathlength['lucidum'] = []
        MF_pathlength['oriensProximal'] = []
        
        #if rank > 0:
        #connect_update = np.zeros(N_CA3)
        
        # Check whether the granule cell is in the supra- or infra-pyramidal blade
        if Locs[ID_GC][0] >= 0:
            blade = 1
        else:
            blade = 0
        
        # Connecting the mossy fibers to CA3 pyramidal cells
        # Find distance between the synapse and every CA3 cell
        for e_type in n_cells:
            if e_type == "Exc":
                radius = moss_ext
                num_connections = 1
            else:
                radius = filo_ext
                num_connections = ratio_inh_exc
            for isyn in range(len(MF_syn[ID_GC])):
                _sx = MF_syn[ID_GC][isyn][0]
                _sy = MF_syn[ID_GC][isyn][1]
            
                radius_extender = 0
                eligible = []
                while len(eligible) < num_connections + 1:
                    # Finding the indices of the dists that are within the radius
                    # [fast] only cells in nearby grid bins are tested; identical result
                    _r = radius + radius_extender
                    _cand = _grids[e_type].candidates(_sx, _sy, _r)
                    MFdist = euclidean_v(x_post[e_type][_cand] - _sx, y_post[e_type][_cand] - _sy)
                    idx_dist = _cand[MFdist <= _r]
                    eligible = idx_dist
                    connected_eligible = connected_MF[e_type][idx_dist]
                    # Exclude neurons that have reached their synapse limit
                    eligible = eligible[connected_eligible < max_syn[e_type]]
                    connected_eligible = connected_eligible[connected_eligible < max_syn[e_type]]
                    radius_extender += moss_ext
                    if radius_extender > 1:
                        break
                
                if len(eligible) == 0:
                    continue
                
                # Choose a cell from the eligible pool
                for _ in range(num_connections):
                    # Choose a random neuron from the eligible pool
                    pdf = prob**connected_eligible
                    if pdf.sum() == 0:
                        break
                    pdf /= np.sum(pdf)
                    cdf = np.cumsum(pdf)-pdf[0]
                    roll = np.random.uniform(0, 1)
                    choice = eligible[roll >= cdf][-1]
                    postCellID = IDs_post[e_type][choice]
                
                    # Save path length along fiber at which synapse exists
                    MF_pathlength[postCellID] = MF_syn[ID_GC][isyn][2]
                
                    # If the mossy fiber is coming from the suprapyramidal blade,
                    # then all CA3 are fair game (all stratum lucidum)
                    if blade == 1:
                        MF_div['lucidum'].append(postCellID)
                        MF_pathlength['lucidum'].append(MF_syn[ID_GC][isyn][2])
                
                    # If the mossy fiber is coming from the infrapyramidal blade,
                    # then the CA3c also receives synapses on the basal dendrites
                    # while the CA3b and CA3a receive synapses only in the stratum lucidum
                    else:
                        if CAregion[str(postCellID)] == 'c':
                            MF_div['oriensProximal'].append(postCellID)
                            MF_pathlength['oriensProximal'].append(MF_syn[ID_GC][isyn][2])
                        else:
                            MF_div['lucidum'].append(postCellID)
                            MF_pathlength['lucidum'].append(MF_syn[ID_GC][isyn][2])
                
                    connected_MF[e_type][choice] += 1
                    
                    # Exclude neurons that haven't reached their synapse limit
                    eligible = idx_dist
                    connected_eligible = connected_MF[e_type][idx_dist]
                    eligible = eligible[connected_eligible < max_syn[e_type]]
                    connected_eligible = connected_eligible[connected_eligible < max_syn[e_type]]
                    if len(connected_eligible) == 0:
                        break
                    
        for layer in MF_div:
            for isyn in range(len(MF_div[layer])):
                postID = MF_div[layer][isyn]
                dist = MF_pathlength[layer][isyn]
                con[layer][postID][offset[postID]] = ID_GC
                dist_mfsyn[layer][postID][offset[postID]] = dist
                offset[postID] += 1
        
        #comm.Barrier()
        # Gather mossy fiber divergence in rank 0 to get convergence
        '''
        if rank == 0:
            # Set up receiving code block
            for nn in range(nhost-1):
                rec_MF_div = comm.recv(source=MPI.ANY_SOURCE)
                print(nn, rec_MF_div)
                for layer in rec_MF_div:
                    for postID in rec_MF_div[layer]:
                        con[layer][postID][offset[postID]] = ID_GC
                        offset[postID] += 1
            
            # Process rank 0 connectivity
            for layer in MF_div:
                for postID in MF_div[layer]:
                    con[layer][postID][offset[postID]] = ID_GC
        else:
            # Set up send block
            comm.send(MF_div, dest=0)
        
        # Gather connected_MF in rank 0
        if rank == 0:
            # Set up receiving code block
            for nn in range(nhost-1):
                rec_connected_PC = comm.recv(source=MPI.ANY_SOURCE)
                connected_MF += rec_connected_PC
        else:
            # Set up send block
            comm.send(connect_update, dest=0)
        
        # Gather MF_pathlength in rank 0
        if rank == 0:
            # Set up receiving code block
            for nn in range(nhost-1):
                rec_MF_path = comm.recv(source=MPI.ANY_SOURCE)
                for postID in rec_MF_path:
                    dist_mfsyn[str(postID)][str(ID_GC)] = rec_MF_path[postID]
        else:
            # Set up send block
            comm.send(MF_pathlength, dest=0)
        
        comm.Barrier()
        
        # Send updated connected_MF to rest of processes
        if rank == 0:
            for i in range(1,nhost):
                comm.send(connected_MF, dest=i)
        else:
            connected_MF = comm.recv(source=0)
        '''
    
    #comm.Barrier()
    
    '''
    # Redistribute connectivity to relevant processes
    if rank == 0:
        for ii in range(1,nhost):
            con_send = {}
            for layer in con:
                con_send[layer] = {}
                for jj in range(ii, N_CA3, nhost):
                    ID_CA3 = IDs_post[jj]
                    con_send[layer][ID_CA3] = con[layer][ID_CA3]
            
            comm.send(con_send, dest=i)
        
        con_send = {}
        for layer in con:
            con_send[layer] = {}
            for jj in range(0, N_CA3, nhost):
                ID_CA3 = IDs_post[jj]
                con_send[layer][ID_CA3] = con[layer][ID_CA3]
        else:
            con_send = comm.recv(source=0)
    '''
    for layer in con:
        for postID in con[layer]:
            idx = con[layer][postID] >= 0
            con[layer][postID] = con[layer][postID][idx]
            dist_mfsyn[layer][postID] = dist_mfsyn[layer][postID][idx]
    #return con_send, dist_mfsyn
    return con, dist_mfsyn

# End of file
