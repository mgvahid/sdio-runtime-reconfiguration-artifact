# Binary identity limitation

The recovered build files in ../recovered_current_build_not_scenario_bound were
present in the shared firmware build directory at artifact assembly time.

The retained E1–E7 scenario folders do not contain per-scenario firmware
binaries or cryptographic hashes proving that one byte-identical image was used
for all scenarios. The current recovered build therefore provides build,
linker, configuration, and static resource evidence only; it is not
scenario-bound evidence.

The Git HEAD at packaging was 6ab00902567fe35e05fff0efe0fb61780ce3be9f,
and the repository described itself as milestone_m74_end_to_end_demo-dirty.
The captured pre-artifact working-tree state is in git_status_short.txt.
