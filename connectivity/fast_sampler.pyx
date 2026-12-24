# cython: language_level=3, boundscheck=False, wraparound=False, cdivision=True
"""
Bit-exact replay of the legacy NumPy rejection sampler used in
stochastic_connectivity.connect_competitive():

    for ii in range(num_syn):
        while True:
            ind  = np.random.randint(0, len(p))
            roll = np.random.uniform(0, 1)
            if roll < p[ind]:
                con[ii] = all_IDs[ind]; break

It consumes the raw 32-bit MT19937 words of numpy's global RandomState in
exactly the same order as the legacy calls do:
  * randint(0, n)  -> masked rejection on 32-bit words (rng = n-1, mask = next 2^k-1)
                      (no word consumed when n == 1)
  * uniform(0, 1)  -> two words: ((a>>5)*67108864 + (b>>6)) / 2^53
After sampling, the generator is left in exactly the state the legacy loop
would have left it in, so everything downstream that uses np.random is unchanged.
"""
import numpy as np
cimport numpy as cnp
from libc.stdint cimport uint32_t, uint64_t, int64_t

cnp.import_array()

cdef inline uint32_t _mask(uint32_t rng):
    cdef uint32_t m = rng
    m |= m >> 1
    m |= m >> 2
    m |= m >> 4
    m |= m >> 8
    m |= m >> 16
    return m


def rejection_sample(double[::1] p, Py_ssize_t num_syn):
    """Return the indices into p chosen by the legacy rejection loop (int64 array)."""
    rs = np.random.mtrand._rand
    bitgen = rs._bit_generator
    saved_state = bitgen.state

    cdef Py_ssize_t n = p.shape[0]
    cdef uint32_t rng = <uint32_t>(n - 1)
    cdef uint32_t mask = _mask(rng)
    cdef cnp.ndarray[int64_t, ndim=1] out = np.empty(num_syn, dtype=np.int64)
    cdef int64_t[::1] outv = out

    cdef Py_ssize_t chunk = 4 * num_syn + 1024
    if chunk > 1 << 24:
        chunk = 1 << 24
    cdef cnp.ndarray[uint64_t, ndim=1] buf = bitgen.random_raw(chunk)
    cdef uint64_t[::1] w = buf
    cdef Py_ssize_t pos = 0, avail = chunk
    cdef long long consumed = 0
    cdef Py_ssize_t filled = 0
    cdef uint32_t v, a, b
    cdef Py_ssize_t ind
    cdef double roll

    while filled < num_syn:
        # ---- randint(0, n) ----
        if rng == 0:
            ind = 0
        else:
            while True:
                if pos >= avail:
                    buf = bitgen.random_raw(chunk); w = buf; pos = 0; avail = chunk
                v = (<uint32_t>w[pos]) & mask
                pos += 1
                consumed += 1
                if v <= rng:
                    break
            ind = v
        # ---- uniform(0, 1) ----
        if pos >= avail:
            buf = bitgen.random_raw(chunk); w = buf; pos = 0; avail = chunk
        a = (<uint32_t>w[pos]) >> 5
        pos += 1
        if pos >= avail:
            buf = bitgen.random_raw(chunk); w = buf; pos = 0; avail = chunk
        b = (<uint32_t>w[pos]) >> 6
        pos += 1
        consumed += 2
        roll = (a * 67108864.0 + b) / 9007199254740992.0
        if roll < p[ind]:
            outv[filled] = ind
            filled += 1

    # Leave the generator exactly where the legacy loop would have left it
    bitgen.state = saved_state
    cdef long long left = consumed
    while left > 0:
        if left > (1 << 24):
            bitgen.random_raw(1 << 24)
            left -= (1 << 24)
        else:
            bitgen.random_raw(left)
            left = 0
    return out
