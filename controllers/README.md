# E3 controller portfolio

e3_c_sources contains the six retained C implementations. e3_wasm_artifacts
contains the six retained WASM files used by the successful E3 evidence set.

controller_build_summary.csv is the retained build summary. Its checksum is the
sum of artifact bytes modulo 2^32; it is not a cryptographic digest.
e3_artifact_checksums.csv adds SHA-256 digests computed from the copied files.

e3_common_input_outputs.csv records independent source-level function calls for
cases C1 through C9. These are host-harness outputs documenting behavioral
distinctness, not closed-loop motor measurements. The reproduction program is
host_scripts/reproduce_e3_common_input_outputs.py.
