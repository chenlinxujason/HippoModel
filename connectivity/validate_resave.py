import h5py
import pickle
import sys
import numpy as np
import matplotlib
import matplotlib.pyplot as plt

# [fast] Same file names as resave_neuron_subtypes.py (the old script had different ones).
#        They can also be given on the command line:
#        python validate_resave.py <original.h5> <new.h5>
fname_original = "CA1_ECscale2_data_divergence_scale10.h5"
fname_new = "data_dev_resave_v2.h5"
if len(sys.argv) > 1:
    fname_original = sys.argv[1]
if len(sys.argv) > 2:
    fname_new = sys.argv[2]

# Load ID conversion
with open("data_IDs_new.pickle", "rb") as f:
    IDs_new = pickle.load(f)

# Load divergences
dset1 = h5py.File(fname_original, "r")
dset2 = h5py.File(fname_new, "r")

locs1 = dset1["Locs"]["HC"][:]
locs2 = dset2["Locs"]["HC"][:]

for reg in dset2["N"]:
    for cell in dset2["N"][reg]:
        print(reg, cell, dset2["N"][reg][cell][()])

# [fast] Without a screen (e.g. over ssh), save the figures as png files instead of showing them
show = matplotlib.get_backend().lower() != "agg"

# Plot examples
IDs1 = list(IDs_new.keys())
IDs2 = list(IDs_new.values())

for ii in range(0, len(IDs1), len(IDs1) // 20):
    ID1 = IDs1[ii]
    ID2 = IDs2[ii]
    print(ID1, ID2)
    postIDs1 = []
    for precell in dset1["Div"]:
        for postcell in dset1["Div"][precell]:
            if str(ID1) in dset1["Div"][precell][postcell]:
                # [fast] astype("uint32") also reads 24-bit files
                postIDs1 += list(dset1["Div"][precell][postcell][str(ID1)].astype("uint32")[()])
    postIDs2 = []
    for precell in dset2["Div"]:
        for postcell in dset2["Div"][precell]:
            if str(ID2) in dset2["Div"][precell][postcell]:
                postIDs2 += list(dset2["Div"][precell][postcell][str(ID2)].astype("uint32")[()])
    if (len(postIDs1) == 0) or (len(postIDs2) == 0):
        continue
    postIDs1 = np.array(postIDs1)
    postIDs1 = postIDs1[np.argsort(postIDs1)]
    postIDs2 = np.array(postIDs2)
    postIDs2 = postIDs2[np.argsort(postIDs2)]
    plot1 = locs1[postIDs1]
    plot2 = locs2[postIDs2]
    _=plt.scatter(plot1[:, 0], plot1[:, 1], 5, label="Original")
    _=plt.scatter(plot2[:, 0], plot2[:, 1], 5, label="Resaved")
    _=plt.legend()
    _=plt.axis("equal")
    if show:
        plt.show()
    else:
        plt.savefig("validate_resave_{}_{}.png".format(ID1, ID2))
        plt.clf()
