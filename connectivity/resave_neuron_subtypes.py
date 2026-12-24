import h5py
import numpy as np
import time as cookie
import datetime
import pickle
import sys

fname_original = "CA1_ECscale2_data_divergence_scale10.h5"
fname_new = "data_dev_resave_v2.h5"

# [fast] The file names can also be given on the command line:
#        python resave_neuron_subtypes.py <original.h5> <new.h5>
if len(sys.argv) > 1:
    fname_original = sys.argv[1]
if len(sys.argv) > 2:
    fname_new = sys.argv[2]

print("Converting {}".format(fname_original))
print("New file called {}".format(fname_new))

p_total = {}
p_bursting = {}
subtypes = {}

## CA3 PC subtype probabilities
# Bilkey, D. K., & Schwartzkroin, P. A. (1990).
# Variation in electrophysiology and morphology of hippocampal CA3 pyramidal cells.
# Brain Research, 514(1), 7783. https://doi.org/10.1016/0006-8993(90)90437-g 
p_bursting["CA3-PC"] = {}
p_bursting["CA3-PC"]["a"] = 0.59
p_bursting["CA3-PC"]["b"] = 0.45
p_bursting["CA3-PC"]["c"] = 0.38

# Hemond, P., Epstein, D., Boley, A., Migliore, M., Ascoli, G. A., & Jaffe, D. B. (2008).
# Distinct classes of pyramidal cells exhibit mutually exclusive firing patterns in hippocampal area CA3b.
# Hippocampus, 18(4), 411424. https://doi.org/10.1002/hipo.20404
p_total["CA3-PC"] = {}
p_total["CA3-PC"]["b"] = {}
p_total["CA3-PC"]["b"]["burst"] = 0.17
p_total["CA3-PC"]["b"]["sfa"] = 0.37
p_total["CA3-PC"]["b"]["wfa"] = 0.46

# Assumption: sfa and burst from Hemond are same as burst from Bilkey
# Scaling relative to CA3b based on Hemond and Bilkey data
p_total["CA3-PC"]["a"] = {}
p_total["CA3-PC"]["a"]["burst"] = 0.17 * p_bursting["CA3-PC"]["a"] / p_bursting["CA3-PC"]["b"]
p_total["CA3-PC"]["a"]["sfa"] = 0.37 * p_bursting["CA3-PC"]["a"] / p_bursting["CA3-PC"]["b"]
p_total["CA3-PC"]["a"]["wfa"] = 1 - (p_total["CA3-PC"]["a"]["burst"] + p_total["CA3-PC"]["a"]["sfa"])

p_total["CA3-PC"]["c"] = {}
p_total["CA3-PC"]["c"]["burst"] = 0.17 * p_bursting["CA3-PC"]["c"] / p_bursting["CA3-PC"]["b"]
p_total["CA3-PC"]["c"]["sfa"] = 0.37 * p_bursting["CA3-PC"]["c"] / p_bursting["CA3-PC"]["b"]
p_total["CA3-PC"]["c"]["wfa"] = 1 - (p_total["CA3-PC"]["c"]["burst"] + p_total["CA3-PC"]["c"]["sfa"])

subtypes["CA3-PC"] = list(p_total["CA3-PC"]["c"].keys())
cdf_total = {}
for reg in p_total["CA3-PC"]:
    p = np.array([p_total["CA3-PC"][reg][subtype] for subtype in subtypes["CA3-PC"]])
    cdf_total[reg] = np.cumsum(p)

## CA1 PC subtype probabilities
# Jensen, M., Azouz, R., & Yaari, Y. (1994)
# Variant Firing Patterns in Rat Hippocampal Pyramidal Cells Modulated by Extracellular Potassium
# Journal of Neurophysiology. https://doi.org/10.1152/jn.1994.71.3.831
p_total["CA1-PC"] = {}
p_total["CA1-PC"]["burst"] = 0.17
p_total["CA1-PC"]["wfa"] = 0.83
subtypes["CA1-PC"] = ["burst", "wfa"]

# Load connectivity file
IDranges = {}
with h5py.File(fname_original, "r") as dset:
    IDranges["DG-GC"] = dset["IDranges"]["DG"]["GC"][()]
    IDranges["CA3-PC"] = dset["IDranges"]["CA3"]["PC"][()]
    IDranges["CA1-PC"] = dset["IDranges"]["CA1"]["PC"][()]
    CAregion = {}
    for ID in range(IDranges["CA3-PC"][0], IDranges["CA3-PC"][1] + 1):
        CAregion[ID] = dset["CAregion"][str(ID)][()].decode("utf")
    locs = dset["Locs"]["HC"][:]

assigned_subtypes = {}
# Assign assigned_subtypes to DG-GC
for ID in range(IDranges["DG-GC"][0], IDranges["DG-GC"][1] + 1):
    x = locs[ID, 0]
    if x < 0:
        assigned_subtypes[ID] = "infra"
    else:
        assigned_subtypes[ID] = "supra"
subtypes["DG-GC"] = ["infra", "supra"]

# Assign assigned_subtypes to CA3-PC
for ID in CAregion:
    reg = CAregion[ID]
    np.random.seed(ID)
    roll = np.random.uniform(0, 1)
    choice = np.arange(len(subtypes["CA3-PC"]))[roll < cdf_total[reg]][0]
    np.random.seed(ID)
    assigned_subtypes[ID] = subtypes["CA3-PC"][choice]

# Assign assigned_subtypes to CA1-PC
for ID in range(IDranges["CA1-PC"][0], IDranges["CA1-PC"][1] + 1):
    np.random.seed(ID)
    roll = np.random.uniform(0, 1)
    if roll < p_total["CA1-PC"]["burst"]:
        assigned_subtypes[ID] = "burst"
    else:
        assigned_subtypes[ID] = "wfa"

# Group and reassign ID ranges
ID_groups = {}
for celltype in IDranges:
    ID_groups[celltype] = {}
    for subtype in subtypes[celltype]:
        ID_groups[celltype][subtype] = []
        for ID in range(IDranges[celltype][0], IDranges[celltype][1] + 1):
            if assigned_subtypes[ID] == subtype:
                ID_groups[celltype][subtype].append(ID)

# Make IDs successive and store conversion keys
IDs_new = {}
IDranges_new = {}
for celltype in subtypes:
    ID_new = IDranges[celltype][0]
    IDranges_new[celltype] = {}
    for subtype in subtypes[celltype]:
        IDranges_new[celltype][subtype] = (ID_new, ID_new + len(ID_groups[celltype][subtype]) - 1)
        for ID in ID_groups[celltype][subtype]:
            IDs_new[ID] = ID_new
            ID_new += 1

# Make arrays to exchange locations
inds_old = np.array(list(IDs_new.keys()))
inds_new = np.array(list(IDs_new.values()))

# Save ID conversion for validation
with open("data_IDs_new.pickle", "wb") as f:
    pickle.dump(IDs_new, f)

# [fast] Lookup tables, so that every post ID is converted with one array lookup
# instead of a search through a Python list (same result, much faster).
#   new_ID_table[ID]  = new ID (unchanged for IDs that are not re-grouped)
#   group_table[ID]   = which (celltype, subtype) group the ID belongs to (-1 = none)
with h5py.File(fname_original, "r") as dset0:
    ID_max = max(int(np.max(dset0["IDranges"][reg][cell][()]))
                 for reg in dset0["IDranges"] for cell in dset0["IDranges"][reg])
    # 24-bit files from the fast generator are resaved as 24-bit as well; 32-bit files exactly as before
    div_bits = 32
    for precell in dset0["Div"]:
        for postcell in dset0["Div"][precell]:
            for preID in dset0["Div"][precell][postcell]:
                if dset0["Div"][precell][postcell][preID].id.get_type().get_size() == 3:
                    div_bits = 24
                break
            break
        break
new_ID_table = np.arange(ID_max + 1, dtype=np.int64)
new_ID_table[inds_old] = inds_new
group_table = np.full(ID_max + 1, -1, dtype=np.int64)
group_code = {}
for celltype in ID_groups:
    for subtype in subtypes[celltype]:
        group_code[(celltype, subtype)] = len(group_code)
        group_table[np.array(ID_groups[celltype][subtype], dtype=np.int64)] = group_code[(celltype, subtype)]

if div_bits == 24:
    t24 = h5py.h5t.STD_U32LE.copy()
    t24.set_size(3)
    dcpl24 = h5py.h5p.create(h5py.h5p.DATASET_CREATE)
    dcpl24.set_obj_track_times(False)

def write_div(group, name, data):
    # 32-bit: exactly the same h5py call as the original script
    if div_bits == 32:
        group[name] = data
        return
    data = np.ascontiguousarray(data, dtype=np.uint32)
    space = h5py.h5s.create_simple((data.size,))
    d = h5py.h5d.create(group.id, name.encode(), t24, space, dcpl=dcpl24)
    if data.size:
        d.write(h5py.h5s.ALL, h5py.h5s.ALL, data, mtype=h5py.h5t.NATIVE_UINT32)
    d.close()

# Resave all IDs with new grouping
print("Starting resave at {}".format(datetime.datetime.now()))
ST = cookie.time()
with h5py.File(fname_new, "w") as dset:
    # Reorder locations and compute new cell type numbers
    locs_new = locs.copy()
    locs_new[inds_new] = locs[inds_old]
    dset.create_group("Locs")
    dset["Locs"]["HC"] = locs_new
    dset.create_group("IDranges")
    dset.create_group("N")
    for celltype in IDranges_new:
        reg, cell = celltype.split("-")
        dset["IDranges"].create_group(reg)
        dset["N"].create_group(reg)
        for subtype in IDranges_new[celltype]:
            cellnew = cell + "-" + subtype
            dset["IDranges"][reg][cellnew] = IDranges_new[celltype][subtype]
            dset["N"][reg][cellnew] = IDranges_new[celltype][subtype][1] - IDranges_new[celltype][subtype][0] + 1

    dset.create_group("CAregion")
    dset.create_group("MFsynDist")
    dset.create_group("Div")
    with h5py.File(fname_original, "r") as dset0:
        # Save old IDranges
        for reg in dset0["IDranges"]:
            if reg not in dset["IDranges"]:
                dset["IDranges"].create_group(reg)
            for cell in dset0["IDranges"][reg]:
                celltype = "{}-{}".format(reg, cell)
                if celltype in ["DG-GC", "CA3-PC", "CA1-PC"]:
                    continue
                dset["IDranges"][reg][cell] = dset0["IDranges"][reg][cell][:]
        # Reorder CAregion data
        for ID in dset0["CAregion"]:
            if int(ID) in IDs_new:
                ID_new = str(IDs_new[int(ID)])
                dset["CAregion"][ID_new] = dset0["CAregion"][ID][()]
            else:
                dset["CAregion"][ID] = dset0["CAregion"][ID][()]
        # Copy mossy fiber synapse distance info 
        for layer in dset0["MFsynDist"]:
            dset["MFsynDist"].create_group(layer)
            for ID in dset0["MFsynDist"][layer]:
                dset["MFsynDist"][layer][ID] = dset0["MFsynDist"][layer][ID][:]
        for precell in dset0["Div"]:
            print(precell)
            for postcell in dset0["Div"][precell]:
                for preID in dset0["Div"][precell][postcell]:
                    # Check to see if precell or postcell needs to be separated into subtypes
                    if int(preID) in IDs_new:
                        ID_save = str(IDs_new[int(preID)])
                        precell_save = precell + "-" + assigned_subtypes[int(preID)]
                    else:
                        ID_save = preID
                        precell_save = precell
                    # [fast] astype("uint32") also reads 24-bit files (plain [:] cannot)
                    div = dset0["Div"][precell][postcell][preID].astype("uint32")[()]
                    if postcell in ["DG-GC", "CA3-PC", "CA1-PC"]:
                        div_split = {}
                        div_group = group_table[div]
                        for subtype in subtypes[postcell]:
                            postcell_save = postcell + "-" + subtype
                            # [fast] same list as [IDs_new[postID] for postID in div if postID in ID_groups[postcell][subtype]]
                            div_split[postcell_save] = new_ID_table[div[div_group == group_code[(postcell, subtype)]]].tolist()
                            if precell_save not in dset["Div"]:
                                dset["Div"].create_group(precell_save)
                            if postcell_save not in dset["Div"][precell_save]:
                                dset["Div"][precell_save].create_group(postcell_save)
                            write_div(dset["Div"][precell_save][postcell_save], ID_save, div_split[postcell_save])
                    else:
                        # [fast] same as: for each postID in div, if postID in IDs_new: replace it by IDs_new[postID]
                        div = new_ID_table[div].astype(div.dtype)
                        if precell_save not in dset["Div"]:
                            dset["Div"].create_group(precell_save)
                        if postcell not in dset["Div"][precell_save]:
                            dset["Div"][precell_save].create_group(postcell)
                        write_div(dset["Div"][precell_save][postcell], ID_save, div)

ET = cookie.time()

print("Took {} seconds".format(ET - ST))

