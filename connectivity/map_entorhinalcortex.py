# Code to generate entorhinal cortex locations and perforation point locations

from os import listdir
import numpy as np

# CREATE PP LOCATIONS
# Calculating the perforation points of the EC Cells and the locations on the EC
data_dir = 'EC_dist/'

# Load list of list files #
fnames = listdir(data_dir)
fnames = [f for f in fnames if f.endswith('npy')]

files = {}
files['LEC'] = [f for f in fnames if 'Lateral' in f]
files['MEC'] = [f for f in fnames if 'Medial' in f]

# Center of the injection site
center = [
9.6118421053,
9.3157894737,
8.9967105263,
8.5756578947,
8.2404761905,
7.8912698413,
7.3047619048,
6.746031746,
5.7666666667,
4.8884615385,
3.9265625,
2.875,
2.140625]

# Septotemporal extent of the injection site
size = [
0.5789473684,
0.5657894737,
0.3486842105,
0.8486842105,
0.4492063492,
0.7666666667,
0.6825396825,
0.8793650794,
0.9523809524,
1.0230769231,
1.375,
0.834375,
0.84375]

# Stretching out the injection sites to fill up the entire extent of the dentate gyrus
max_inj = center[0]+size[0]/2
min_inj = center[-1]-size[-1]/2

factor = 10/(max_inj-min_inj)
size = [size[ii]*factor for ii in range(len(size))]
center = [(center[ii]-min_inj)*factor for ii in range(len(center)) ]

# Weights normalized by size of injection version 2
weight = {}
weight['LEC'] = [
0.056114708,
0.0500756192,
0.028618477,
0.0372817827,
0.0490377171,
0.0372566607,
0.0669564341,
0.1085304132,
0.111255052,
0.1057781657,
0.1767314727,
0.1091461447,
0.0632173528]

weight['MEC'] = [
0.0484586365,
0.0610079384,
0.0261907909,
0.1375078139,
0.0624685616,
0.0470331302,
0.0799651428,
0.1186262095,
0.1285882355,
0.1086350016,
0.0879408306,
0.0461296183,
0.0474480902]

sigmaY_EC = 0.167 # 1.0 divided by 6
scale = 41.0 # 1mm per 41 pixels based on Amaral and Dolorfo figures

def gen_locations(EC_reg, ID_range, septotemporal_length, Locs):
    ID_start = ID_range[0]
    ID_stop = ID_range[1]
    N = ID_stop-ID_start+1
    ID = ID_start
    for fname in files[EC_reg]:
        np.random.seed(ID)
        data = np.load(data_dir+fname)
        
        ind = int(fname.split('-')[0])-1
        num = int(round(N*weight[EC_reg][ind]))
        for jj in range(num):
            # Generate septotemporal location of perforation point at hippocampus
            flag = 1
            while flag:
                # The injection site could label any axons that happened to overlap into the site
                # First choose a center location within the extent of the injection site
                mid = np.random.uniform(center[ind]-size[ind]/2, center[ind]+size[ind]/2)
                # The actual perforation point could fall outside the injection site
                # assuming a gaussian axon terminal field density
                pp_loc = np.random.normal(mid, sigmaY_EC)
                if 0 <= pp_loc < septotemporal_length:
                    flag = 0

            # Generate somatic position within hippocampus
            flag = 1
            while flag:
                # Choosing a location for the EC cell
                x_ind = np.random.randint(0,len(data[0])-1)
                y_ind = np.random.randint(0,len(data)-1)
                if np.isnan(data[y_ind][x_ind]) == False:
                    roll = np.random.uniform(0,1)
                    if roll < data[y_ind][x_ind]:
                        x = (x_ind+np.random.uniform(-0.5,0.5))/scale
                        y = (y_ind+np.random.uniform(-0.5,0.5))/scale
                        flag = 0
            
            Locs['HC'][ID] = (0, pp_loc)
            Locs['EC'][ID] = (x, y)
            ID += 1
            if ID > ID_stop:
                break

