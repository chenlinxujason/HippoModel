import num_synapses_DG as NS_DG
import num_synapses_CA3 as NS_CA3
import num_synapses_CA1 as NS_CA1

num_syn = {}
calc_num = {}
con_celltypes = {}
axon_dist = {}

receives_mossy_fibers = NS_CA3.receives_mossy_fibers

for postreg in NS_DG.num_syn:
    num_syn[postreg] = {}
    calc_num[postreg] = {}
    con_celltypes[postreg] = {}
    axon_dist[postreg] = {}
    for postcell in NS_DG.num_syn[postreg]:
        num_syn[postreg][postcell] = {}
        calc_num[postreg][postcell] = NS_DG.calc_num[postreg][postcell]
        axon_dist[postreg][postcell] = NS_DG.axon_dist[postreg][postcell]
        for prereg in NS_DG.num_syn[postreg][postcell]:
            num_syn[postreg][postcell][prereg] = {}
            for precell in NS_DG.num_syn[postreg][postcell][prereg]:
                num_syn[postreg][postcell][prereg][precell] = {}
                for layer in NS_DG.num_syn[postreg][postcell][prereg][precell]:
                    num_syn[postreg][postcell][prereg][precell][layer] = {}

    for syntype in NS_DG.con_celltypes[postreg]:
        con_celltypes[postreg][syntype] = {}
        for layer in NS_DG.con_celltypes[postreg][syntype]:
            con_celltypes[postreg][syntype][layer] = NS_DG.con_celltypes[postreg][syntype][layer]

for postreg in NS_CA3.num_syn:
    num_syn[postreg] = {}
    calc_num[postreg] = {}
    con_celltypes[postreg] = {}
    axon_dist[postreg] = {}
    for postcell in NS_CA3.num_syn[postreg]:
        num_syn[postreg][postcell] = {}
        calc_num[postreg][postcell] = NS_CA3.calc_num[postreg][postcell]
        axon_dist[postreg][postcell] = NS_CA3.axon_dist[postreg][postcell]
        for prereg in NS_CA3.num_syn[postreg][postcell]:
            num_syn[postreg][postcell][prereg] = {}
            for precell in NS_CA3.num_syn[postreg][postcell][prereg]:
                num_syn[postreg][postcell][prereg][precell] = {}
                for layer in NS_CA3.num_syn[postreg][postcell][prereg][precell]:
                    num_syn[postreg][postcell][prereg][precell][layer] = {}
    
    for syntype in NS_CA3.con_celltypes[postreg]:
        con_celltypes[postreg][syntype] = {}
        for layer in NS_CA3.con_celltypes[postreg][syntype]:
            con_celltypes[postreg][syntype][layer] = NS_CA3.con_celltypes[postreg][syntype][layer]

for postreg in NS_CA1.num_syn:
    num_syn[postreg] = {}
    calc_num[postreg] = {}
    con_celltypes[postreg] = {}
    axon_dist[postreg] = {}
    for postcell in NS_CA1.num_syn[postreg]:
        num_syn[postreg][postcell] = {}
        calc_num[postreg][postcell] = NS_CA1.calc_num[postreg][postcell]
        axon_dist[postreg][postcell] = NS_CA1.axon_dist[postreg][postcell]
        for prereg in NS_CA1.num_syn[postreg][postcell]:
            num_syn[postreg][postcell][prereg] = {}
            for precell in NS_CA1.num_syn[postreg][postcell][prereg]:
                num_syn[postreg][postcell][prereg][precell] = {}
                for layer in NS_CA1.num_syn[postreg][postcell][prereg][precell]:
                    num_syn[postreg][postcell][prereg][precell][layer] = {}
    
    for syntype in NS_CA1.con_celltypes[postreg]:
        con_celltypes[postreg][syntype] = {}
        for layer in NS_CA1.con_celltypes[postreg][syntype]:
            con_celltypes[postreg][syntype][layer] = NS_CA1.con_celltypes[postreg][syntype][layer]

# End of file
