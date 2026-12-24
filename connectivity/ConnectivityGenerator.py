import numpy as np
import time as cookie
import h5py
import threading

# Defines entorhinal map and functions for generating locations
import map_entorhinalcortex as EC

# Defines maps for hippocampal subfields and functions for generating locations
import map_hippocampus as HC

# Contains spine density and morphological data to estimate number of synapses
import num_synapses as NS

# Contains parameters for axon terminal field distributions and function for connecting neurons
import stochastic_connectivity as StoC

# Contains parameters for generating mossy fiber connectivity
import gen_mossyfibers as MF

# Contains parameters for generating CA3 associational connectivity
import gen_CA3associational as Assoc

# Contains parameters for generating CA3 Schaffer collaterals
import gen_schaffercollaterals as SC

import os

##############################################################################
# [fast] Helpers for the bit-identical fast path.
# Parallel runs use MPI, like the original code: mpirun -n 8 python generate_connectivity.py
# The work is split into chunks; chunk k is done by MPI rank (k % nhost).
##############################################################################
_MPI_TAG = 77

def _axon_params_range(g, which, a, b):
    """CA3-PC axon parameters for CA3-PC IDs a..b (same function as the original)."""
    if which == "CA3":
        return Assoc.get_axon_parameters((a, b), g.settings.septotemporal_length, g.Locs["HC"], g.settings.res, g.map_x_bounds["CA3"], g.CAregion)
    return SC.get_axon_parameters((a, b), g.settings.septotemporal_length, g.Locs["HC"], g.settings.res, g.map_x_bounds["CA1"], g.CAregion)

def _local_chunk(g, bounds):
    """Local connectivity of the postsynaptic neurons g._tasks[i0:i1]."""
    i0, i1 = bounds
    pres = []
    posts = []
    lens = []
    had_call = False
    for task in g._tasks[i0:i1]:
        results = g._local_one_post(*task)
        if results:
            had_call = True
        for v in results:
            pres.append(v)
            posts.append(task[2])
            lens.append(len(v))
    state = np.random.get_state() if had_call else None
    pre = np.concatenate(pres).astype(np.uint32) if pres else np.zeros(0, dtype=np.uint32)
    return pre, np.asarray(posts, dtype=np.uint32), np.asarray(lens, dtype=np.int64), state

class _ChunkStore:
    """Ordered list of (pre IDs, per-call post IDs, per-call lengths) chunks,
    kept in RAM or spilled to .npy files (settings.spill_dir)."""
    def __init__(self, spill_dir=None):
        self.items = []
        self.spill_dir = None
        if spill_dir:
            import tempfile
            os.makedirs(spill_dir, exist_ok=True)
            # private subdirectory: concurrent runs can never share chunk files
            self.spill_dir = tempfile.mkdtemp(prefix="conn_run_{}_".format(os.getpid()), dir=spill_dir)
    def add(self, pre, cpost, clen):
        if self.spill_dir:
            k = len(self.items)
            paths = []
            for name, arr in (("pre", pre), ("post", cpost), ("len", clen)):
                p = os.path.join(self.spill_dir, "chunk{:07d}_{}.npy".format(k, name))
                np.save(p, arr)
                paths.append(p)
            self.items.append(tuple(paths))
        else:
            self.items.append((pre, cpost, clen))
    def __iter__(self):
        for it in self.items:
            if self.spill_dir:
                yield tuple(np.load(p) for p in it)
            else:
                yield it
    def clear(self):
        if self.spill_dir:
            for it in self.items:
                for p in it:
                    try:
                        os.remove(p)
                    except OSError:
                        pass
        self.items = []

    def csr_array(self, n):
        """uint32 array for the CSR: on disk (memmap) when spilling, else in RAM."""
        if self.spill_dir:
            self.csr_path = os.path.join(self.spill_dir, "csr.npy")
            return np.lib.format.open_memmap(self.csr_path, mode="w+", dtype=np.uint32, shape=(n,))
        return np.empty(n, dtype=np.uint32)

    def remove_dir(self):
        if self.spill_dir:
            import shutil
            shutil.rmtree(self.spill_dir, ignore_errors=True)

class ConnectivityGenerator:
    def __init__(self, settings, con_style="divergence", reduce=0):
        self.settings = settings
        self.con_style = con_style
        self.t_start = cookie.time()

        self.create_data_structures()
        if "EC" in self.settings.N:
            self.generate_EC_locations()
        
        self.generate_hippocampal_maps()
        self.generate_neuron_locations()
        self.calc_synapse_numbers(reduce=reduce)
        self.distribute_connectivity()
        self.initialize_data_file()
        
        self.CA3_axon_parameters = {}
        if "CA3" in self.settings.N:
            self.CA3_axon_parameters["CA3"] = {}
            self.generate_associational_parameters()
        
        if "CA1" in self.settings.N:
            self.CA3_axon_parameters["CA1"] = {}
            self.generate_schaffer_collateral_parameters()
        
        # [fast] bit-identical fast path (1 or more MPI processes)
        if self._use_fast():
            self.generate_local_connectivity_fast()
            # Mossy fibers and writing are done by rank 0 only (as in the original code).
            # The other ranks wait with almost no CPU use (a normal MPI wait keeps a core busy).
            done = self.settings.comm.Ibarrier() if self.settings.nhost > 1 else None
            if self.settings.rank == 0:
                if "DG" in self.settings.N:
                    if "CA3" in self.settings.N:
                        self.generate_mossy_fiber_connectivity_fast()
                self.prune_and_write_fast()
            if done is not None:
                while not done.Test():
                    cookie.sleep(0.2)
            return

        self.generate_local_connectivity_competitive()

        if "DG" in self.settings.N:
            if "CA3" in self.settings.N:
                self.generate_mossy_fiber_connectivity()
        
        self.settings.Barrier()
        
        ## Prune connectivity, randomly drops the excess connections to cap it at 65535 (can change)
        # # 65535 is CARLsim limit
        # # In practice, the maximal possible number of synapse each neuron receive in rat hippocampus is around 40,000 - 60,000 (CA3PC): Estimation of the number of synapses in the hippocampus and brain-wide by volume electron microscopy and genetic labeling
        
        for prereg in self.div_local:
            for pretype in self.div_local[prereg]:
                for ID in self.div_local[prereg][pretype]:
                    np.random.seed(ID)
                    self.div_local[prereg][pretype][ID] = np.array(self.div_local[prereg][pretype][ID])
                    num_out = self.div_local[prereg][pretype][ID].size
                    if num_out > 58000: # num_out > 65535
                        inds = np.arange(num_out)
                        np.random.shuffle(inds)
                        diff = num_out - 58000 # num_out - 65535
                        idx = np.ones(num_out, dtype=bool)
                        idx[inds[:diff]] = False
                        self.div_local[prereg][pretype][ID] = self.div_local[prereg][pretype][ID][idx]

                    if self.div_local[prereg][pretype][ID].size > 58000:# > 65535
                        print(prereg, pretype, ID)
        
        # self.write_connectivity()
        self.parallel_write()
    
    def create_data_structures(self):
        # Create location group
        self.Locs = {}
        self.Locs["HC"] = np.zeros((self.settings.N_total, 2))
        if "EC" in self.settings.N:
            self.Locs["EC"] = np.zeros((self.settings.N_region['EC'], 2))

        # Create ID range group (preNeuronType + 1,preNeuronType + thisNeuronType)
        self.IDs = {}
        for reg in self.settings.N_region:
            if self.settings.N_region[reg] > 0:
                self.IDs[reg] = {}

        n_offset = 0
        for reg in self.settings.N:
            for celltype in self.settings.N[reg]:
                self.IDs[reg][celltype] = (n_offset, n_offset + self.settings.N[reg][celltype] - 1)
                n_offset += self.settings.N[reg][celltype]
        
        # Create MF synapse distance group
        self.MFsynDist = {}
    
    # Create entorhinal map and hippocampal projection mapping
    def generate_EC_locations(self):
        for celltype in self.settings.N["EC"]:
            EC_reg = celltype
            if len(celltype) > 3:
                EC_reg = celltype[:3]
            EC.gen_locations(EC_reg, self.IDs["EC"][celltype], self.settings.septotemporal_length, self.Locs)

    # Create hippocampal maps
    def generate_hippocampal_maps(self):
        self.map_y_locs = {}
        self.map_x_bounds = {}
        self.map_y_func = {}
        self.map_x_func = {}
        if "DG" in self.settings.N:
            self.map_y_locs['DG'], self.map_x_bounds['DG'], self.map_y_func["DG"], self.map_x_func["DG"] = HC.DG_map(self.settings.septotemporal_divisions, self.settings.septotemporal_interp)

        if "CA3" in self.settings.N:
            self.map_y_locs['CA3'], self.map_x_bounds['CA3'], self.map_y_func["CA3"], self.map_x_func["CA3"] = HC.CA3_map(self.settings.septotemporal_divisions, self.settings.septotemporal_interp)

        if "CA1" in self.settings.N:
            self.map_y_locs['CA1'], self.map_x_bounds['CA1'], self.map_y_func["CA1"], self.map_x_func["CA1"] = HC.CA1_map(self.settings.septotemporal_divisions, self.settings.septotemporal_interp)

    # Distribute neurons
    def generate_neuron_locations(self):
        self.CAregion = {}
        if 'DG' in self.settings.regions_HC:
            for celltype in self.settings.N["DG"]:
                # if self.settings.rank == 0:
                #     print("DG", celltype)
                cell_dist = HC.create_cells['DG'][celltype](self.map_y_locs['DG'], self.settings.N['DG'][celltype], self.map_x_bounds['DG'], self.map_y_func['DG'], self.map_x_func['DG'])
                HC.create_DG(self.IDs['DG'][celltype], cell_dist, self.settings.septotemporal_length, self.settings.septotemporal_bounds, self.map_x_bounds['DG'], self.Locs['HC'], self.map_x_func['DG'])
            
        # # Separate DG-GC IDs into infra and supra
        # self.IDs["DG"]["GCi"] = []
        # self.IDs["DG"]["GCs"] = []
        # IDs_GCi = []
        # IDs_GCs = []
        # for ID in np.arange(self.IDs["DG"]["GC"][0], self.IDs["DG"]["GC"][1] + 1):
        #     if self.Locs["HC"][ID][0] < 0:
        #         IDs_GCi.append(ID)
        #     else:
        #         IDs_GCs.append(ID)

        # # Sort IDs and locations so that are contiguous
        # locs_new = {}
        # for ind, ID in enumerate(IDs_GCi):
        #     locs_new[ind + self.IDs["DG"]["GC"][0]] = self.Locs["HC"][ID]

        # for ind, ID in enumerate(IDs_GCs):
        #     locs_new[ind + self.IDs["DG"]["GC"][0] + len(IDs_GCi)] = self.Locs["HC"][ID]

        # # Update self.Locs and self.IDs
        # for ID in locs_new:
        #     self.Locs["HC"][ID] = locs_new[ID]

        # self.IDs["DG"]["GCi"] = (self.IDs["DG"]["GC"][0], self.IDs["DG"]["GC"][0] + len(IDs_GCi) - 1)
        # self.IDs["DG"]["GCs"] = (self.IDs["DG"]["GCi"][1] + 1, self.IDs["DG"]["GCi"][1] + len(IDs_GCs))

        # # Update self.settings.N
        # self.settings.N["DG"]["GCi"] = len(IDs_GCi)
        # self.settings.N["DG"]["GCs"] = len(IDs_GCs)

        # del self.settings.N["DG"]["GC"]

        if 'CA3' in self.settings.regions_HC:
            for celltype in self.settings.N['CA3']:
                # if self.settings.rank == 0:
                #     print('CA3',celltype)
                cell_dist = HC.create_cells['CA3'][celltype](self.map_y_locs['CA3'], self.settings.N['CA3'][celltype], self.map_y_func["CA3"])
                HC.create_CA3(self.IDs['CA3'][celltype], cell_dist, self.settings.septotemporal_length, self.settings.septotemporal_bounds, self.map_x_bounds['CA3'], self.Locs['HC'], self.CAregion, self.map_x_func["CA3"])

        if 'CA1' in self.settings.regions_HC:
            for celltype in self.settings.N['CA1']:
                # if self.settings.rank == 0:
                #     print('CA1',celltype)
                cell_dist = HC.create_cells['CA1'][celltype](self.map_y_locs['CA1'], self.settings.N['CA1'][celltype], self.map_y_func["CA1"])
                HC.create_CA1(self.IDs['CA1'][celltype], cell_dist, self.settings.septotemporal_length, self.settings.septotemporal_bounds, self.map_x_bounds['CA1'], self.Locs['HC'], self.map_x_func["CA1"])
        
        if self.settings.rank == 0:
            print('Maps finished in %f seconds' % (cookie.time()-self.t_start))

    # Calculate synapse numbers
    def calc_synapse_numbers(self, reduce=0):
        for reg in self.settings.regions_HC:
            for celltype in self.settings.N[reg]:
                postIDs = np.arange(self.IDs[reg][celltype][0], self.IDs[reg][celltype][1]+1)
                NS.calc_num[reg][celltype](NS.num_syn, postIDs, self.Locs['HC'], self.map_x_bounds[reg], self.settings.res)

        for postreg in NS.num_syn:
            for posttype in NS.num_syn[postreg]:
                for syntype in NS.num_syn[postreg][posttype]:
                    for layer in NS.num_syn[postreg][posttype][syntype]:
                        for ID in NS.num_syn[postreg][posttype][syntype][layer]:
                            if NS.num_syn[postreg][posttype][syntype][layer][ID] < 0:
                                NS.num_syn[postreg][posttype][syntype][layer][ID] = 0

        # self.num_syn = NS.num_syn
        if reduce:
            for postreg in NS.num_syn:
                for posttype in NS.num_syn[postreg]:
                    for syntype in NS.num_syn[postreg][posttype]:
                        for layer in NS.num_syn[postreg][posttype][syntype]:
                            for ID in NS.num_syn[postreg][posttype][syntype][layer]:
                                    NS.num_syn[postreg][posttype][syntype][layer][ID] //= reduce
        
        if self.settings.rank == 0:
            print('Synapses calculated in %f seconds' % (cookie.time()-self.t_start))

    # Distribute connectivity generation across cores
    def distribute_connectivity(self):
        np_x_local = {}
        np_y_local = {}
        np_IDs_local = {}
        for reg in self.settings.regions_HC:
            np_x_local[reg] = {}
            np_y_local[reg] = {}
            np_IDs_local[reg] = {}
            for celltype in self.settings.N[reg]:
                # if celltype == "GC":
                #     continue
                idx_local = np.arange(self.settings.rank, self.settings.N[reg][celltype], self.settings.nhost)
                np_x_all = self.Locs['HC'][self.IDs[reg][celltype][0]:self.IDs[reg][celltype][1]+1, 0]
                np_y_all = self.Locs['HC'][self.IDs[reg][celltype][0]:self.IDs[reg][celltype][1]+1, 1]
                np_IDs_all = np.arange(self.IDs[reg][celltype][0], self.IDs[reg][celltype][1]+1)
        
                np_x_local[reg][celltype] = np_x_all[idx_local]
                np_y_local[reg][celltype] = np_y_all[idx_local]
                np_IDs_local[reg][celltype] = np_IDs_all[idx_local].astype(int)

        self.con_local = {}
        self.div_local = {}
        for postreg in np_IDs_local:
            self.con_local[postreg] = {}
            for posttype in np_IDs_local[postreg]:
                self.con_local[postreg][posttype] = {}
                for ID in np_IDs_local[postreg][posttype]:
                    self.con_local[postreg][posttype][ID] = {}
                    for syntype in NS.num_syn[postreg][posttype]:
                        self.con_local[postreg][posttype][ID][syntype] = {}
    
    # Create local connectivity
    def generate_local_connectivity(self):
        for postreg in self.con_local:
            for posttype in self.con_local[postreg]:
                for postID in self.con_local[postreg][posttype]:
                    for prereg in self.con_local[postreg][posttype][postID]:
                        for pretype in self.con_local[postreg][posttype][postID][prereg]:
                            if prereg+pretype != 'CA3PC':
                                for layer in self.con_local[postreg][posttype][postID][prereg][pretype]:
                                    loc = self.Locs['HC'][postID]
                                    y_pre = self.Locs['HC'][self.IDs[prereg][pretype][0]:self.IDs[prereg][pretype][1]+1, 1]
                                    x_pre = self.Locs['HC'][self.IDs[prereg][pretype][0]:self.IDs[prereg][pretype][1]+1, 0]
                                    sigma_y = StoC.sigma_y[prereg][pretype]
                                    sigma_x = StoC.sigma_x[prereg][pretype]
                                    num_syn = NS.num_syn[postreg][posttype][prereg][pretype][layer][postID]
                                    IDs_pre = np.arange(self.IDs[prereg][pretype][0], self.IDs[prereg][pretype][1]+1)
                                    StoC.connect_general(
                                        postID, loc, y_pre, x_pre, sigma_y, sigma_x,
                                        num_syn, IDs_pre,
                                        self.con_local[postreg][posttype][postID][prereg][pretype][layer]
                                    )

    def generate_local_connectivity_competitive(self):
        # Iterate through neurons
        for postreg in self.con_local:
            for posttype in self.con_local[postreg]:
                if self.settings.rank == 0:
                    print(postreg, posttype)
                
                for postID in self.con_local[postreg][posttype]:
                    post_loc = self.Locs['HC'][postID]
                    for syntype in NS.num_syn[postreg][posttype]:
                        for layer in NS.num_syn[postreg][posttype][syntype]:
                            num_syn = NS.num_syn[postreg][posttype][syntype][layer][postID]
                            
                            if num_syn == 0:
                                continue
                            
                            # Gather possible presynaptic neurons
                            pre_IDs = {}
                            ys_pre = {}
                            xs_pre = {}
                            delta_ys = {}
                            delta_xs = {}
                            axon_length = {}
                            params_special = {}
                            for prename in NS.con_celltypes[postreg][syntype][layer]:
                                prereg, pretype = prename.split("-")

                                # Skip cell types that aren't included in settings.py
                                if prereg not in self.settings.N:
                                    continue
                                else:
                                    if pretype not in self.settings.N[prereg]:
                                        continue
                                
                                if prereg not in pre_IDs:
                                    pre_IDs[prereg] = {}
                                    ys_pre[prereg] = {}
                                    xs_pre[prereg] = {}
                                    delta_ys[prereg] = {}
                                    delta_xs[prereg] = {}
                                    axon_length[prereg] = {}

                                if prename == "CA3-PC":
                                    pre_IDs[prereg][pretype] = np.arange(self.IDs[prereg][pretype][0], self.IDs[prereg][pretype][1] + 1)
                                    ys_pre[prereg][pretype] = self.Locs['HC'][self.IDs[prereg][pretype][0]:self.IDs[prereg][pretype][1]+1, 1]
                                    xs_pre[prereg][pretype] = self.Locs['HC'][self.IDs[prereg][pretype][0]:self.IDs[prereg][pretype][1]+1, 0]
                                    axon_length[prereg][pretype] = NS.axon_dist[prereg][pretype][layer]
                                else:
                                    pre_IDs[prereg][pretype] = np.arange(self.IDs[prereg][pretype][0], self.IDs[prereg][pretype][1] + 1)
                                    ys_pre[prereg][pretype] = self.Locs['HC'][self.IDs[prereg][pretype][0]:self.IDs[prereg][pretype][1]+1, 1]
                                    xs_pre[prereg][pretype] = self.Locs['HC'][self.IDs[prereg][pretype][0]:self.IDs[prereg][pretype][1]+1, 0]
                                    delta_ys[prereg][pretype] = post_loc[1] - self.Locs['HC'][self.IDs[prereg][pretype][0]:self.IDs[prereg][pretype][1]+1, 1]
                                    delta_xs[prereg][pretype] = post_loc[0] - self.Locs['HC'][self.IDs[prereg][pretype][0]:self.IDs[prereg][pretype][1]+1, 0]
                                    # Entorhinal axon length currently unknown but they do not compete with other projections
                                    if prereg == 'EC':
                                        axon_length[prereg][pretype] = 10000
                                    else:
                                        axon_length[prereg][pretype] = NS.axon_dist[prereg][pretype][layer]

                                    if axon_length[prereg][pretype] == 0:
                                        continue
                                    
                                    # Filter based on axon properties
                                    dist_type = StoC.dist_type[prereg][pretype]
                                    if dist_type == 'single_gauss':
                                        sigma_y = StoC.sigma_y[prereg][pretype]
                                        sigma_x = StoC.sigma_x[prereg][pretype]
                                        r_y = 4 * sigma_y
                                        r_x = 4 * sigma_x
                                    elif dist_type == 'double_gauss':
                                        sigma_y, mu1, mu2 = StoC.sigma_y[prereg][pretype]
                                        sigma_x = StoC.sigma_x[prereg][pretype]
                                        r_y = mu1 + 4 * sigma_y
                                        r_x = 4 * sigma_x
                                    
                                    ellipse = (delta_ys[prereg][pretype] / r_y) ** 2 + (delta_xs[prereg][pretype] / r_x) ** 2
                                    idx_ellipse = ellipse <= 1
                                    if idx_ellipse.sum() == 0:
                                        continue

                                    # Append data
                                    pre_IDs[prereg][pretype] = pre_IDs[prereg][pretype][idx_ellipse]
                                    delta_ys[prereg][pretype] = delta_ys[prereg][pretype][idx_ellipse]
                                    delta_xs[prereg][pretype] = delta_xs[prereg][pretype][idx_ellipse]
                                    xs_pre[prereg][pretype] = xs_pre[prereg][pretype][idx_ellipse]
                                    ys_pre[prereg][pretype] = ys_pre[prereg][pretype][idx_ellipse]
                            
                            self.con_local[postreg][posttype][postID][syntype][layer] = StoC.connect_competitive(
                                postID, post_loc, postreg, delta_ys, delta_xs, ys_pre, xs_pre, pre_IDs, num_syn, layer, axon_length, self.map_x_bounds, self.CAregion, self.CA3_axon_parameters
                            )
                            for prereg in self.IDs:
                                for pretype in self.IDs[prereg]:
                                    preID_lo = self.IDs[prereg][pretype][0]
                                    preID_hi = self.IDs[prereg][pretype][1]
                                    for preID in self.con_local[postreg][posttype][postID][syntype][layer]:
                                        if preID_lo <= preID <= preID_hi:
                                            if prereg not in self.div_local:
                                                self.div_local[prereg] = {}
                                            if pretype not in self.div_local[prereg]:
                                                self.div_local[prereg][pretype] = {}
                                            if preID not in self.div_local[prereg][pretype]:
                                                self.div_local[prereg][pretype][preID] = [postID]
                                            else:
                                                self.div_local[prereg][pretype][preID].append(postID)
        
        if self.settings.rank == 0:
            print('Local connectivity generated in %f seconds' % (cookie.time()-self.t_start))

    # Create dentate granule cell mossy fiber connectivity
    def generate_mossy_fiber_connectivity(self):
        if self.settings.rank == 0:
            # Generate mossy fiber paths and synapse locations
            MF_path, MF_syn = MF.create_mossyfibers(self.IDs['DG']['GC'], self.settings.septotemporal_length, self.Locs['HC'], self.settings.res, self.map_x_bounds['CA3'])
    
            print('Mossy fiber paths finished in %f seconds' % (cookie.time()-self.t_start))
    
            # Connect mossy fiber synapses to CA3 neurons
            postreg = 'CA3'
            prereg = 'DG'
            pretype = 'GC'
            if prereg not in self.div_local:
                self.div_local[prereg] = {}
            if pretype not in self.div_local[prereg]:
                self.div_local[prereg][pretype] = {}
            
            ids_pre = np.arange(self.IDs[prereg][pretype][0], self.IDs[prereg][pretype][1]+1)
            x_all = {}
            y_all = {}
            IDs_all = {}
            x_all["Exc"] = np.array([])
            y_all["Exc"] = np.array([])
            IDs_all["Exc"] = np.array([], dtype=int)
            x_all["Inh"] = np.array([])
            y_all["Inh"] = np.array([])
            IDs_all["Inh"] = np.array([], dtype=int)
            for posttype in NS.receives_mossy_fibers:
                if posttype not in self.IDs[postreg]:
                    continue
                if posttype == "PC":
                    syntype = "Exc"
                else:
                    syntype = "Inh"
                x_all[syntype] = np.hstack([x_all[syntype], self.Locs['HC'][self.IDs[postreg][posttype][0]:self.IDs[postreg][posttype][1]+1, 0]])
                y_all[syntype] = np.hstack([y_all[syntype], self.Locs['HC'][self.IDs[postreg][posttype][0]:self.IDs[postreg][posttype][1]+1, 1]])
                IDs_all[syntype] = np.hstack([IDs_all[syntype], np.arange(self.IDs[postreg][posttype][0], self.IDs[postreg][posttype][1]+1)])

            con_mf, dist_mfsyn = MF.connect_mossyfibers(MF_path, MF_syn, IDs_all, self.IDs[prereg][pretype], self.Locs['HC'], x_all, y_all, self.CAregion, self.settings.rank)
            for posttype in NS.receives_mossy_fibers:
                if posttype not in self.IDs[postreg]:
                    continue
                if posttype == "PC":
                    syntype = "Exc"
                else:
                    syntype = "Inh"
                for postID in range(self.IDs[postreg][posttype][0], self.IDs[postreg][posttype][1]+1):
                    if postID not in self.con_local[postreg][posttype]:
                        self.con_local[postreg][posttype][postID] = {}
                    if syntype not in self.con_local[postreg][posttype][postID]:
                        self.con_local[postreg][posttype][postID][syntype] = {}
                    for layer in con_mf:
                        self.con_local[postreg][posttype][postID][syntype][layer] = con_mf[layer][postID]

                    for layer in con_mf:
                        for preID in con_mf[layer][postID]:
                            if preID not in self.div_local[prereg][pretype]:
                                self.div_local[prereg][pretype][preID] = [postID]
                            else:
                                self.div_local[prereg][pretype][preID].append(postID)
                    
                    # # Separate into GCi vs GCs
                    # for layer in con_mf:
                    #     for preID in con_mf[layer][postID]:
                    #         if preID <= self.IDs[prereg]["GCi"][1]:
                    #             subtype = "GCi"
                    #         else:
                    #             subtype = "GCs"
                    #         if subtype not in self.con_local[postreg][posttype][postID][prereg]:
                    #             self.con_local[postreg][posttype][postID][prereg][subtype] = {}
                    #             if layer not in self.con_local[postreg][posttype][postID][prereg][subtype]:
                    #                 self.con_local[postreg][posttype][postID][prereg][subtype][layer] = []
                    #         self.con_local[postreg][posttype][postID][prereg][subtype][layer].append(preID)

                    # for subtype in self.con_local[postreg][posttype][postID][prereg]:
                    #     for layer in self.con_local[postreg][posttype][postID][prereg][subtype]:
                    #         self.con_local[postreg][posttype][postID][prereg][subtype][layer] = np.array(
                    #             self.con_local[postreg][posttype][postID][prereg][subtype][layer]
                    #         )
                
                for layer in dist_mfsyn:
                    if layer not in self.MFsynDist:
                        self.MFsynDist[layer] = {}
                    for ID in dist_mfsyn[layer]:
                        self.MFsynDist[layer][str(ID)] = dist_mfsyn[layer][ID]
    
            print('Mossy fiber connectivity finished in %f seconds' % (cookie.time()-self.t_start))
        else:
            pass

    # Compute CA3 associational normalization factors
    def generate_associational_parameters(self):
        reg = 'CA3'
        cell = 'PC'
        if self._use_fast() and self.settings.nhost > 1:
            self.CA3_axon_parameters["CA3"]["norm_factors"], self.CA3_axon_parameters["CA3"]["pdf_parameters"], self.CA3_axon_parameters["CA3"]["layer_factors"] = self._parallel_axon_parameters("CA3")
            if self.settings.rank == 0:
                print('Associational parameters created in %f seconds' % (cookie.time()-self.t_start))
            return
        self.CA3_axon_parameters["CA3"]["norm_factors"], self.CA3_axon_parameters["CA3"]["pdf_parameters"], self.CA3_axon_parameters["CA3"]["layer_factors"] = Assoc.get_axon_parameters(self.IDs[reg][cell], self.settings.septotemporal_length, self.Locs["HC"], self.settings.res, self.map_x_bounds[reg], self.CAregion)
        
        if self.settings.rank == 0:
            print('Associational parameters created in %f seconds' % (cookie.time()-self.t_start))
    

    # Compute CA3 to CA1 schaffer collateral normalization factors
    def generate_schaffer_collateral_parameters(self):
        postreg = 'CA1'
        prereg = 'CA3'
        pretype = 'PC'
        syntype = 'Exc'
        if self._use_fast() and self.settings.nhost > 1:
            self.CA3_axon_parameters["CA1"]["norm_factors"], self.CA3_axon_parameters["CA1"]["pdf_parameters"], self.CA3_axon_parameters["CA1"]["layer_factors"] = self._parallel_axon_parameters("CA1")
            if self.settings.rank == 0:
                print('Schaffer collateral parameters created in %f seconds' % (cookie.time()-self.t_start))
            return
        self.CA3_axon_parameters["CA1"]["norm_factors"], self.CA3_axon_parameters["CA1"]["pdf_parameters"], self.CA3_axon_parameters["CA1"]["layer_factors"] = SC.get_axon_parameters(self.IDs[prereg][pretype], self.settings.septotemporal_length, self.Locs["HC"], self.settings.res, self.map_x_bounds[postreg], self.CAregion)
        if self.settings.rank == 0:
            print('Schaffer collateral parameters created in %f seconds' % (cookie.time()-self.t_start))
        

    def initialize_data_file(self):
        if self.settings.rank == 0:
            if self.con_style == "convergence":
                with h5py.File(self.settings.conv_path, 'w') as dset:
                    # Cell numbers
                    dset.create_group("N")
                    for reg in self.IDs:
                        dset["N"].create_group(reg)
                        for celltype in self.IDs[reg]:
                            dset["N"][reg][celltype] = self.settings.N[reg][celltype]
        
                    # Cell locations
                    dset.create_group("Locs")
                    for reg in self.Locs:
                        dset["Locs"][reg] = self.Locs[reg]
        
                    # Create CA region group
                    dset.create_group("CAregion")

                    # Create ID range group
                    dset.create_group("IDranges")
                    for reg in self.IDs:
                        dset["IDranges"].create_group(reg)
                        for celltype in self.IDs[reg]:
                            dset["IDranges"][reg][celltype] = self.IDs[reg][celltype]
        
                
                    # Create convergence group
                    dset.create_group("Con")
                    if self.settings.con_type != "izhi": 
                        for reg in self.IDs:
                            dset["Con"].create_group(reg)
                            for celltype in self.IDs[reg]:
                                dset["Con"][reg].create_group(celltype)
                                for ID in range(self.IDs[reg][celltype][0], self.IDs[reg][celltype][1] + 1):
                                    dset["Con"][reg][celltype].create_group(str(ID))
                    else:
                        for postreg in self.settings.regions_HC:
                            for posttype in self.settings.N[postreg]:
                                postcell = postreg + "-" + posttype
                                # print(postcell)
                                dset["Con"].create_group(postcell)
                                for syntype in NS.con_celltypes[postreg]:
                                    for layer in NS.con_celltypes[postreg][syntype]:
                                        for precell in NS.con_celltypes[postreg][syntype][layer]:
                                            # print("\t", precell)
                                            if precell not in dset["Con"][postcell]:
                                                dset["Con"][postcell].create_group(precell)
                            
                                # Create mossy fiber connectivity data structure
                                if postreg == "CA3":
                                    dset["Con"][postcell].create_group("DG-GC")
                                    # dset["Con"][postcell].create_group("DG-GCi")
                                    # dset["Con"][postcell].create_group("DG-GCs")
            elif self.con_style == "divergence":
                with h5py.File(self.settings.div_path, 'w', **self._h5_kwargs()) as dset:
                    # Cell numbers
                    dset.create_group("N")
                    for reg in self.IDs:
                        dset["N"].create_group(reg)
                        for celltype in self.IDs[reg]:
                            dset["N"][reg][celltype] = self.settings.N[reg][celltype]
        
                    # Cell locations
                    dset.create_group("Locs")
                    for reg in self.Locs:
                        dset["Locs"][reg] = self.Locs[reg]
        
                    # Create CA region group
                    dset.create_group("CAregion")

                    # Create ID range group
                    dset.create_group("IDranges")
                    for reg in self.IDs:
                        dset["IDranges"].create_group(reg)
                        for celltype in self.IDs[reg]:
                            dset["IDranges"][reg][celltype] = self.IDs[reg][celltype]

    def parallel_write(self):
        # for rank in range(self.settings.nhost):
        #     if rank == self.settings.rank:
        #         print("Writing by rank {}".format(rank))
        if self.con_style == "convergence":
            self.write_connectivity()
        elif self.con_style == "divergence":
            self.write_divergence()
    
        self.settings.Barrier()
        
        # Clean up empty keys
        if self.settings.rank == 0:
            if self.con_style == "convergence":
                with h5py.File(self.settings.conv_path, 'r+') as dset:
                    for postcell in dset['Con']:
                        for precell in dset['Con'][postcell]:
                            if len(dset['Con'][postcell][precell]) == 0:
                                del dset['Con'][postcell][precell]
            
            elif self.con_style == "divergence":
                with h5py.File(self.settings.div_path, 'r+') as dset:
                    for precell in dset['Div']:
                        for postcell in dset['Div'][precell]:
                            if len(dset['Div'][precell][postcell]) == 0:
                                del dset['Div'][precell][postcell]
            
            print('Connectivity written in %f seconds' % (cookie.time()-self.t_start))
    
    # Write connectivity to file
    def write_connectivity(self):
        with h5py.File(self.settings.conv_path, 'r+') as dset:
            if self.settings.con_type != 'izhi':
                for postreg in con_local:
                    for posttype in con_local[postreg]:
                        for ID in con_local[postreg][posttype]:
                            for prereg in con_local[postreg][posttype][ID]:
                                dset['Con'][postreg][posttype][str(ID)].create_group(prereg)
                                for pretype in con_local[postreg][posttype][ID][prereg]:
                                    dset['Con'][postreg][posttype][str(ID)][prereg].create_group(pretype)
                                    for layer in con_local[postreg][posttype][ID][prereg][pretype]:
                                        dset['Con'][postreg][posttype][str(ID)][prereg][pretype].create_dataset(layer,data=con_local[postreg][posttype][ID][prereg][pretype][layer].astype(int),dtype='i8')
    
            # CARLsim connectivity 
            else:
                if self.settings.rank == 0:
                    dset.create_group("MFsynDist")
                    for reg in self.MFsynDist:
                        dset["MFsynDist"].create_group(reg)
                        for ID in self.MFsynDist[reg]:
                            dset["MFsynDist"][reg][ID] = self.MFsynDist[reg][ID]
                
                for ID in self.CAregion:
                    dset["CAregion"][ID] = self.CAregion[ID]
                
                for postreg in self.con_local:
                    for posttype in self.con_local[postreg]:
                        postcell = postreg + "-" + posttype
                        for ID in self.con_local[postreg][posttype]:
                            con_total = np.array([]).astype(int)
                            for syntype in self.con_local[postreg][posttype][ID]:
                                for layer in self.con_local[postreg][posttype][ID][syntype]:
                                    con_layer = self.con_local[postreg][posttype][ID][syntype][layer]
                                    idx_filled = con_layer >= 0
                                    if con_layer[idx_filled].size > 0:
                                        con_total = np.hstack([con_total, con_layer[idx_filled].astype(int)])

                            # Separate convergence based on cell type
                            for reg in self.settings.N_region:
                                if self.settings.N_region[reg] == 0:
                                    continue
                                for celltype in self.IDs[reg]:
                                    precell = reg + "-" + celltype
                                    idx = np.all([
                                        con_total >= self.IDs[reg][celltype][0],
                                        con_total <= self.IDs[reg][celltype][1]
                                    ], axis=0)
                                    if con_total[idx].size == 0:
                                        continue
                                    dset['Con'][postcell][precell].create_dataset(str(ID), data=con_total[idx], dtype='uint32')
    
    def write_divergence(self):
        if self.settings.rank == 0:
            dset = h5py.File(self.settings.div_path, 'r+')
            # CARLsim connectivity 
            for ID in self.CAregion:
                dset["CAregion"][ID] = self.CAregion[ID]
            
            dset.create_group("MFsynDist")
            for reg in self.MFsynDist:
                dset["MFsynDist"].create_group(reg)
                for ID in self.MFsynDist[reg]:
                    dset["MFsynDist"][reg][ID] = self.MFsynDist[reg][ID]
    
            dset.create_group("Div")
        
            for prereg in self.IDs:
                for pretype in self.IDs[prereg]:
                    precell = prereg + "-" + pretype
                    if precell not in dset["Div"]:
                        dset["Div"].create_group(precell)
                    for postreg in self.IDs:
                        for posttype in self.IDs[postreg]:
                            postcell = postreg + "-" + posttype
                            if postcell not in dset["Div"][precell]:
                                dset["Div"][precell].create_group(postcell)
            
        self.settings.Barrier()
        for prereg in self.IDs:
            for pretype in self.IDs[prereg]:
                precell = prereg + "-" + pretype
                for ID in range(self.IDs[prereg][pretype][0], self.IDs[prereg][pretype][1] + 1):
                    for postreg in self.IDs:
                        for posttype in self.IDs[postreg]:
                            postcell = postreg + "-" + posttype
                            post_targets = []
                            if prereg in self.div_local:
                                if pretype in self.div_local[prereg]:
                                    if ID in self.div_local[prereg][pretype]:
                                        idx_IDs = np.all([
                                            self.div_local[prereg][pretype][ID] >= self.IDs[postreg][posttype][0],
                                            self.div_local[prereg][pretype][ID] <= self.IDs[postreg][posttype][1]
                                        ], axis=0)
                                        if idx_IDs.sum() > 0:
                                            post_targets = self.div_local[prereg][pretype][ID][idx_IDs]
                            
                            if self.settings.rank == 0:
                                n_done = 0
                                while n_done < self.settings.nhost - 1:
                                    msg = self.settings.comm.recv(source=self.settings.MPI.ANY_SOURCE, tag=13)
                                    post_targets = np.append(post_targets, msg)
                                    n_done += 1
                                if len(post_targets) > 0:
                                    dset["Div"][precell][postcell].create_dataset(str(ID), data=post_targets, dtype="uint32")
                            else:
                                self.settings.comm.send(post_targets, dest=0, tag=13)

                            self.settings.Barrier()
        
        if self.settings.rank == 0:
            dset.close()

    ##########################################################################
    # [fast] Bit-identical fast path
    ##########################################################################
    def _use_fast(self):
        return getattr(self.settings, "fast_mode", True) and self.con_style == "divergence"

    def _h5_kwargs(self):
        libver = getattr(self.settings, "h5_libver", None)
        return {"libver": libver} if libver else {}

    def _parallel_axon_parameters(self, which):
        """CA3-PC axon parameters computed by all MPI ranks; every rank gets the full result."""
        lo, hi = self.IDs["CA3"]["PC"]
        nhost = self.settings.nhost
        n = hi - lo + 1
        nchunk = min(n, nhost * 4)
        edges = np.linspace(lo, hi + 1, nchunk + 1).astype(int)
        tasks = [(which, int(edges[k]), int(edges[k+1]) - 1) for k in range(nchunk) if edges[k+1] > edges[k]]
        mine = []
        for k, (w, a, b) in enumerate(tasks):
            if k % nhost == self.settings.rank:
                mine.append((k, _axon_params_range(self, w, a, b)))
        parts = self.settings.comm.allgather(mine)
        results = sorted((kr for part in parts for kr in part), key=lambda kr: kr[0])
        norm_parts = []
        params = {}
        lfs = {}
        for k, (norm, par, lf) in results:
            norm_parts.append(norm)
            params.update(par)
            lfs.update(lf)
        return np.concatenate(norm_parts), params, lfs

    def _prepare_local_fast(self):
        # y-sorted index of every population (for the exact y-window prefilter)
        self._ysort = {}
        for prereg in self.IDs:
            for pretype in self.IDs[prereg]:
                lo, hi = self.IDs[prereg][pretype]
                ys = self.Locs['HC'][lo:hi+1, 1]
                order = np.argsort(ys, kind="stable")
                self._ysort[(prereg, pretype)] = (ys[order], order)
        # All postsynaptic neurons, in the order of the original nested loops with one
        # process (same order as distribute_connectivity() with nhost = 1)
        self._tasks = []
        for postreg in self.settings.regions_HC:
            for posttype in self.settings.N[postreg]:
                lo, hi = self.IDs[postreg][posttype]
                for postID in np.arange(lo, hi + 1).astype(int):
                    self._tasks.append((postreg, posttype, postID))
        # Build the vectorised CA3-PC caches once
        CA3_PC = ("CA3" in self.IDs) and ("PC" in self.IDs["CA3"])
        if CA3_PC:
            lo, hi = self.IDs["CA3"]["PC"]
            ids = np.arange(lo, hi + 1)
            if "CA3" in self.CA3_axon_parameters and "pdf_parameters" in self.CA3_axon_parameters["CA3"]:
                Assoc._fast_cache(self.CA3_axon_parameters["CA3"], ids)
            if "CA1" in self.CA3_axon_parameters and "pdf_parameters" in self.CA3_axon_parameters["CA1"]:
                SC._fast_cache(self.CA3_axon_parameters["CA1"], ids)

    def _local_one_post(self, postreg, posttype, postID):
        """Exactly the per-post body of generate_local_connectivity_competitive().
        Returns one array of (non-negative) presynaptic IDs per connect_competitive call."""
        results = []
        Locs = self.Locs['HC']
        post_loc = Locs[postID]
        for syntype in NS.num_syn[postreg][posttype]:
            for layer in NS.num_syn[postreg][posttype][syntype]:
                num_syn = NS.num_syn[postreg][posttype][syntype][layer][postID]

                if num_syn == 0:
                    continue

                pre_IDs = {}
                ys_pre = {}
                xs_pre = {}
                delta_ys = {}
                delta_xs = {}
                axon_length = {}
                for prename in NS.con_celltypes[postreg][syntype][layer]:
                    prereg, pretype = prename.split("-")

                    if prereg not in self.settings.N:
                        continue
                    else:
                        if pretype not in self.settings.N[prereg]:
                            continue

                    if prereg not in pre_IDs:
                        pre_IDs[prereg] = {}
                        ys_pre[prereg] = {}
                        xs_pre[prereg] = {}
                        delta_ys[prereg] = {}
                        delta_xs[prereg] = {}
                        axon_length[prereg] = {}

                    lo, hi = self.IDs[prereg][pretype]
                    if prename == "CA3-PC":
                        pre_IDs[prereg][pretype] = np.arange(lo, hi + 1)
                        ys_pre[prereg][pretype] = Locs[lo:hi+1, 1]
                        xs_pre[prereg][pretype] = Locs[lo:hi+1, 0]
                        axon_length[prereg][pretype] = NS.axon_dist[prereg][pretype][layer]
                        continue

                    if prereg == 'EC':
                        axon_length[prereg][pretype] = 10000
                    else:
                        axon_length[prereg][pretype] = NS.axon_dist[prereg][pretype][layer]

                    def _full():
                        pre_IDs[prereg][pretype] = np.arange(lo, hi + 1)
                        ys_pre[prereg][pretype] = Locs[lo:hi+1, 1]
                        xs_pre[prereg][pretype] = Locs[lo:hi+1, 0]
                        delta_ys[prereg][pretype] = post_loc[1] - Locs[lo:hi+1, 1]
                        delta_xs[prereg][pretype] = post_loc[0] - Locs[lo:hi+1, 0]

                    if axon_length[prereg][pretype] == 0:
                        _full()
                        continue

                    dist_type = StoC.dist_type[prereg][pretype]
                    if dist_type == 'single_gauss':
                        sigma_y = StoC.sigma_y[prereg][pretype]
                        sigma_x = StoC.sigma_x[prereg][pretype]
                        r_y = 4 * sigma_y
                        r_x = 4 * sigma_x
                    elif dist_type == 'double_gauss':
                        sigma_y, mu1, mu2 = StoC.sigma_y[prereg][pretype]
                        sigma_x = StoC.sigma_x[prereg][pretype]
                        r_y = mu1 + 4 * sigma_y
                        r_x = 4 * sigma_x

                    # Candidates: superset of the ellipse (|dy| <= r_y, with a rounding margin),
                    # in ascending ID order, then the identical ellipse test.
                    ys_sorted, order = self._ysort[(prereg, pretype)]
                    R = abs(r_y) * (1 + 1e-9) + 1e-12
                    a = np.searchsorted(ys_sorted, post_loc[1] - R, side="left")
                    b = np.searchsorted(ys_sorted, post_loc[1] + R, side="right")
                    cand = np.sort(order[a:b])
                    dys = post_loc[1] - Locs[lo + cand, 1]
                    dxs = post_loc[0] - Locs[lo + cand, 0]
                    ellipse = (dys / r_y) ** 2 + (dxs / r_x) ** 2
                    idx_ellipse = ellipse <= 1
                    if idx_ellipse.sum() == 0:
                        _full()      # original keeps the unfiltered population in this case
                        continue
                    sel = cand[idx_ellipse]
                    pre_IDs[prereg][pretype] = lo + sel
                    delta_ys[prereg][pretype] = dys[idx_ellipse]
                    delta_xs[prereg][pretype] = dxs[idx_ellipse]
                    xs_pre[prereg][pretype] = Locs[lo + sel, 0]
                    ys_pre[prereg][pretype] = Locs[lo + sel, 1]

                con = StoC.connect_competitive(
                    postID, post_loc, postreg, delta_ys, delta_xs, ys_pre, xs_pre, pre_IDs, num_syn, layer, axon_length, self.map_x_bounds, self.CAregion, self.CA3_axon_parameters
                )
                results.append(con[con >= 0])
        return results

    def generate_local_connectivity_fast(self):
        """Chunk k of postsynaptic neurons is computed by MPI rank (k % nhost).
        Rank 0 collects all chunks in their original order (MPI messages from
        one rank arrive in the order they were sent), so the result does not
        depend on the number of MPI processes."""
        self._prepare_local_fast()
        rank = self.settings.rank
        nhost = self.settings.nhost
        comm = self.settings.comm if nhost > 1 else None
        ntask = len(self._tasks)
        csize = int(getattr(self.settings, "posts_per_chunk", 64))
        bounds = [(i, min(i + csize, ntask)) for i in range(0, ntask, csize)]
        if rank == 0:
            self._store = _ChunkStore(getattr(self.settings, "spill_dir", None))
            for postreg in self.settings.regions_HC:
                for posttype in self.settings.N[postreg]:
                    print(postreg, posttype)
        last_state = None
        done = 0
        pending = []
        t0 = cookie.time()
        for k, bd in enumerate(bounds):
            owner = k % nhost
            if rank == 0:
                if owner == 0:
                    pre, cpost, clen, st = _local_chunk(self, bd)
                else:
                    # poll with short sleeps: a plain MPI wait keeps the CPU core busy
                    while not comm.Iprobe(source=owner, tag=_MPI_TAG):
                        cookie.sleep(0.001)
                    pre, cpost, clen, st = comm.recv(source=owner, tag=_MPI_TAG)
                self._store.add(pre, cpost, clen)
                if st is not None:
                    last_state = st
                done += 1
                if done % max(1, len(bounds) // 20) == 0:
                    print("  local connectivity: {:.0f}% ({:.0f} s)".format(100.0 * done / len(bounds), cookie.time() - t0), flush=True)
            elif owner == rank:
                # keep working while up to 8 finished chunks wait for rank 0
                pending.append(comm.isend(_local_chunk(self, bd), dest=0, tag=_MPI_TAG))
                while len(pending) > 8:
                    while not pending[0].Test():
                        cookie.sleep(0.001)
                    pending.pop(0)
        for req in pending:
            while not req.Test():
                cookie.sleep(0.001)
        if rank == 0:
            # Leave the global RNG exactly where the serial loop would have left it
            if last_state is not None:
                np.random.set_state(last_state)
            print('Local connectivity generated in %f seconds' % (cookie.time()-self.t_start))

    def generate_mossy_fiber_connectivity_fast(self):
        """Same as generate_mossy_fiber_connectivity(), but the divergence is
        appended to the chunk store (in the same order) instead of Python lists."""
        MF_path, MF_syn = MF.create_mossyfibers(self.IDs['DG']['GC'], self.settings.septotemporal_length, self.Locs['HC'], self.settings.res, self.map_x_bounds['CA3'])
        print('Mossy fiber paths finished in %f seconds' % (cookie.time()-self.t_start))

        postreg = 'CA3'
        prereg = 'DG'
        pretype = 'GC'
        x_all = {}
        y_all = {}
        IDs_all = {}
        x_all["Exc"] = np.array([])
        y_all["Exc"] = np.array([])
        IDs_all["Exc"] = np.array([], dtype=int)
        x_all["Inh"] = np.array([])
        y_all["Inh"] = np.array([])
        IDs_all["Inh"] = np.array([], dtype=int)
        for posttype in NS.receives_mossy_fibers:
            if posttype not in self.IDs[postreg]:
                continue
            if posttype == "PC":
                syntype = "Exc"
            else:
                syntype = "Inh"
            x_all[syntype] = np.hstack([x_all[syntype], self.Locs['HC'][self.IDs[postreg][posttype][0]:self.IDs[postreg][posttype][1]+1, 0]])
            y_all[syntype] = np.hstack([y_all[syntype], self.Locs['HC'][self.IDs[postreg][posttype][0]:self.IDs[postreg][posttype][1]+1, 1]])
            IDs_all[syntype] = np.hstack([IDs_all[syntype], np.arange(self.IDs[postreg][posttype][0], self.IDs[postreg][posttype][1]+1)])

        con_mf, dist_mfsyn = MF.connect_mossyfibers(MF_path, MF_syn, IDs_all, self.IDs[prereg][pretype], self.Locs['HC'], x_all, y_all, self.CAregion, self.settings.rank)
        pres = []
        posts = []
        lens = []
        for posttype in NS.receives_mossy_fibers:
            if posttype not in self.IDs[postreg]:
                continue
            for postID in range(self.IDs[postreg][posttype][0], self.IDs[postreg][posttype][1]+1):
                for layer in con_mf:
                    v = np.asarray(con_mf[layer][postID])
                    pres.append(v)
                    posts.append(postID)
                    lens.append(len(v))
            for layer in dist_mfsyn:
                if layer not in self.MFsynDist:
                    self.MFsynDist[layer] = {}
                for ID in dist_mfsyn[layer]:
                    self.MFsynDist[layer][str(ID)] = dist_mfsyn[layer][ID]
        if pres:
            self._store.add(np.concatenate(pres).astype(np.uint32), np.asarray(posts, dtype=np.uint32), np.asarray(lens, dtype=np.int64))
        print('Mossy fiber connectivity finished in %f seconds' % (cookie.time()-self.t_start))

    def _build_csr(self):
        """Per-presynaptic rows of postsynaptic IDs, in exactly the order the
        original code appended them to self.div_local."""
        N = int(self.settings.N_total)
        counts = np.zeros(N, dtype=np.int64)
        for pre, cpost, clen in self._store:
            if pre.size:
                counts += np.bincount(pre, minlength=N)
        offsets = np.zeros(N + 1, dtype=np.int64)
        np.cumsum(counts, out=offsets[1:])
        csr = self._store.csr_array(int(offsets[-1]))
        cursor = offsets[:-1].copy()
        for pre, cpost, clen in self._store:
            if pre.size == 0:
                continue
            posts = np.repeat(cpost, clen)
            order = np.argsort(pre, kind="stable")
            sp = pre[order]
            uq, first, cnt = np.unique(sp, return_index=True, return_counts=True)
            rank = np.arange(sp.size, dtype=np.int64) - np.repeat(first, cnt)
            csr[cursor[sp] + rank] = posts[order]
            cursor[uq] += cnt
        self._store.clear()
        return counts, offsets, csr

    def prune_and_write_fast(self):
        counts, offsets, csr = self._build_csr()

        # Same pruning rule and RNG use as the original (cap of 58000 per presynaptic cell)
        over = np.nonzero(counts > 58000)[0]
        if over.size:
            over_set = set(int(i) for i in over)
            # in-place forward compaction, row by row from the first pruned row
            first = int(over[0])
            w = int(offsets[first])
            for ID in range(first, counts.size):
                a, b = int(offsets[ID]), int(offsets[ID + 1])
                if ID in over_set:
                    np.random.seed(ID)
                    num_out = b - a
                    inds = np.arange(num_out)
                    np.random.shuffle(inds)
                    diff = num_out - 58000
                    idx = np.ones(num_out, dtype=bool)
                    idx[inds[:diff]] = False
                    seg = csr[a:b][idx]
                    csr[w:w + seg.size] = seg
                    w += seg.size
                elif a != w and b > a:
                    csr[w:w + (b - a)] = csr[a:b]
                    w += b - a
                else:
                    w += b - a
            csr = csr[:w]
            counts[over] = 58000
            offsets = np.zeros(counts.size + 1, dtype=np.int64)
            np.cumsum(counts, out=offsets[1:])

        self._write_divergence_fast(counts, offsets, csr)

        # Clean up empty keys (identical to parallel_write)
        with h5py.File(self.settings.div_path, 'r+', **self._h5_kwargs()) as dset:
            for precell in dset['Div']:
                for postcell in dset['Div'][precell]:
                    if len(dset['Div'][precell][postcell]) == 0:
                        del dset['Div'][precell][postcell]
        del csr
        self._store.remove_dir()
        print('Connectivity written in %f seconds' % (cookie.time()-self.t_start))

    def _write_divergence_fast(self, counts, offsets, csr):
        bits = int(getattr(self.settings, "div_id_bits", 32))
        if bits not in (24, 32):
            raise ValueError("settings.div_id_bits must be 24 or 32, got {}".format(bits))
        if bits == 24 and int(self.settings.N_total) > (1 << 24):
            raise ValueError("Neuron IDs exceed 24 bits (N_total={}); use div_id_bits = 32".format(self.settings.N_total))
        dset = h5py.File(self.settings.div_path, 'r+', **self._h5_kwargs())
        # CARLsim connectivity (identical to write_divergence)
        for ID in self.CAregion:
            dset["CAregion"][ID] = self.CAregion[ID]

        dset.create_group("MFsynDist")
        for reg in self.MFsynDist:
            dset["MFsynDist"].create_group(reg)
            for ID in self.MFsynDist[reg]:
                dset["MFsynDist"][reg][ID] = self.MFsynDist[reg][ID]

        dset.create_group("Div")

        for prereg in self.IDs:
            for pretype in self.IDs[prereg]:
                precell = prereg + "-" + pretype
                if precell not in dset["Div"]:
                    dset["Div"].create_group(precell)
                for postreg in self.IDs:
                    for posttype in self.IDs[postreg]:
                        postcell = postreg + "-" + posttype
                        if postcell not in dset["Div"][precell]:
                            dset["Div"][precell].create_group(postcell)

        # Post types in ID order (same order as the original nested loops)
        post_names = []
        post_hi = []
        for postreg in self.IDs:
            for posttype in self.IDs[postreg]:
                post_names.append(postreg + "-" + posttype)
                post_hi.append(self.IDs[postreg][posttype][1])
        post_hi = np.asarray(post_hi)
        assert np.all(np.diff(post_hi) > 0)

        if bits == 24:
            t24 = h5py.h5t.STD_U32LE.copy()
            t24.set_size(3)
            dcpl24 = h5py.h5p.create(h5py.h5p.DATASET_CREATE)
            dcpl24.set_obj_track_times(False)   # no timestamps -> reproducible file

        for prereg in self.IDs:
            for pretype in self.IDs[prereg]:
                precell = prereg + "-" + pretype
                for ID in range(self.IDs[prereg][pretype][0], self.IDs[prereg][pretype][1] + 1):
                    a, b = offsets[ID], offsets[ID + 1]
                    if a == b:
                        continue
                    # int64 row, exactly like the original (np.array of a Python list)
                    row = csr[a:b].astype(np.int64)
                    tidx = np.searchsorted(post_hi, row, side="left")
                    for k in np.unique(tidx):
                        post_targets = row[tidx == k]
                        if bits == 24:
                            grp = dset["Div"][precell][post_names[k]]
                            sp = h5py.h5s.create_simple((post_targets.size,))
                            d = h5py.h5d.create(grp.id, str(ID).encode(), t24, sp, dcpl=dcpl24)
                            d.write(h5py.h5s.ALL, h5py.h5s.ALL, np.ascontiguousarray(post_targets, dtype=np.uint32), mtype=h5py.h5t.NATIVE_UINT32)
                        else:
                            # same h5py call sequence as the original writer -> byte-identical file
                            dset["Div"][precell][post_names[k]].create_dataset(str(ID), data=post_targets, dtype="uint32")
        dset.close()

