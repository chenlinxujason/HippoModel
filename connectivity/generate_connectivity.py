# Main script for generating connectivity for large-scale model

import mpi4py.MPI as M
print(M.__file__)

from mpi4py import MPI
comm = MPI.COMM_WORLD
nhost = int(comm.Get_size())
rank = int(comm.Get_rank())
print("{} out of {}".format(rank, nhost))

import settings
from ConnectivityGenerator import ConnectivityGenerator

settings.rank = rank
settings.nhost = nhost
settings.comm = comm
settings.MPI = M
settings.Barrier = comm.Barrier

# [fast] If one MPI process fails, stop all of them (otherwise the others wait forever)
if nhost > 1:
    import sys
    def _abort_all(*args):
        sys.__excepthook__(*args)
        sys.stderr.flush()
        comm.Abort(1)
    sys.excepthook = _abort_all

con = ConnectivityGenerator(settings)

# End of file
