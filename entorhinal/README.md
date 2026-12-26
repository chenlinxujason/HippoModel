# Entorhinal spike trains

For the trajectory and MEC grid-cell generator, follow [Entorhinal input](../README.md#entorhinal-input). To connect the recordings to DG, CA3 and CA1, see [Connectivity and spike files](../README.md#connectivity-and-spike-files).

## Reference recordings

The recordings are external data. The [Run and Optimize configurations](../network/config/) resolve relative paths from the directory where you launch the program. Use the following names when placing files or symbolic links in `HippoModel/network/inputs/`.

| Step 1 path | Original recording | Neurons | Bytes | Last spike (ms) |
| --- | --- | ---: | ---: | ---: |
| `inputs/LEC2.dat` | `spk_EC_LEC_1200sec.dat` | 46,000 | 927,360,932 | 1,199,999 |
| `inputs/MEC2.dat` | `MEC_66000cells_1200.0sec…MCscale5.dat` | 66,000 | 1,347,598,788 | 1,199,990 |
| `inputs/MEC3.dat` | `MEC_128000cells_1200.0sec…MCscale5.dat` | 128,000 | 2,613,682,900 | 1,199,995 |
| `inputs/LEC3.dat` | `spk_EC_LEC3.dat` | 119,000 expected | — | — |

CA1 requires a separate layer III LEC recording. The reference set lacks that file. The [candidate below](#related-workstation-files) has the expected neuron count, but its provenance is unconfirmed.

DG Run records layer II EC activity to `results/spk_EC_LEC.dat` and `results/spk_EC_MEC.dat` for CA3. The [checksum manifest](EC_INPUTS.sha256) also includes an earlier 40-second `spk_EC_MEC.dat` recording (66,000 neurons, 45,428,300 bytes, last spike at 39,999 ms). DG Run can overwrite that file. Keep the original recordings separate.

## Verify the Step 1 files

From `HippoModel/network/`, use the following command for the three source recordings with known checksums. It maps the original names in the manifest to the Step 1 aliases. Expect three `OK` lines. This check excludes `LEC3.dat` and the DG output.

```bash
awk '
  /  results\/spk_EC_LEC_1200sec\.dat$/ {print $1 "  inputs/LEC2.dat"}
  /  results\/MEC_66000cells_/          {print $1 "  inputs/MEC2.dat"}
  /  results\/MEC_128000cells_/         {print $1 "  inputs/MEC3.dat"}
' ../entorhinal/EC_INPUTS.sha256 | sha256sum -c -
```

## Verify the original files

To verify all four original recordings including the earlier DG output, run `sha256sum -c /absolute/path/to/HippoModel/entorhinal/EC_INPUTS.sha256` from the directory containing their original `results/` folder. Substitute the actual manifest path. The literal asterisk in the original MEC3 filename is part of the Linux filename. Quote it when creating symbolic links. A new simulation can produce a different digest.

## Related workstation files

On the USC Neural Modeling and Interface Lab workstation, the following **candidate** inputs are in a sibling project. These paths are relative to `HippoModel/network/` on that workstation.

| Path from `HippoModel/network/` | Local check |
| --- | --- |
| `../../largescalemodel/connectivity/CA1EC_scale2_DGMC_scale5_data_divergence_scale10.h5` | 120,000 DG granule cells and 25,000 CA3 pyramidal cells |
| `../../largescalemodel/results/spk_EC_LEC.dat` | 46,000 cells, last spike at 39,999 ms |
| `../../largescalemodel/results/spk_EC_LEC3.dat` | 119,000 cells, last spike at 39,999 ms |

The LEC counts match the corresponding 1/10 HDF5 ID ranges. Counts and duration alone do not establish dataset provenance. Confirm the files with the data authors before using them as publication inputs.

## Recording format

The input format used here has a 20-byte header (signature, version and three grid dimensions), followed by pairs of 32-bit integers (time in ms, zero-based neuron ID). The programs compare the header count to the HDF5 group size. The coverage check scans timestamps and rejects incomplete events and out-of-range IDs. This does not prove that a file represents the intended experiment.

For publication, archive the original inputs, their generation parameters, attribution and redistribution terms with a persistent identifier. The [grid-cell scripts](test_GridCell_adjustmean.py) have not been verified to regenerate these exact files. Record the generator revision, trajectory, random seeds, cell selection, layer and firing-rate settings separately for each input. The synthetic DG generator is included in [the small example](../network/example_networks/README.md).
