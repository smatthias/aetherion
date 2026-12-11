# Integration batch 10 acceptance notes

## Rendering (M10/M19)

`rendering/opengl/mesh_buffer.hpp` owns one GL vertex array and two buffers, validates vertex layout and indices, and releases allocated handles on normal destruction or constructor failure. The caller owns a current context and render thread. The experimental viewer stages the next map of tile buffers, retaining shared handles for unchanged IDs and releasing departed tiles after commit. This assumes immutable terrain for the lifetime of the cache. No dynamic terrain revision invalidation or general RHI implementation is claimed. CPU terrain generation is still synchronous, and the window may be updated before a GL upload failure aborts the viewer.

Scripted 120-tick first-person run (Mesa llvmpipe): 9 initial uploads, 3 incremental uploads, 6 retained, 3 evicted, 9 resident; 1,176 rendered triangles. Building/NPC geometry remains primitive. No physical GPU benchmark or Windows graphical backend claim.

## Environmental coupling (M13)

The existing pinned TerraFlux Physics source hashes and CMake gates remain unchanged. `upstream_coupled_water` stages copies of the field and soil storage, applies precipitation via infiltration, routes remaining surface water with zero additional precipitation, checks total storage and publishes both states only after both operations succeed. Ten steps of a synthetic 2×2 closed-domain case conserve 5 m³ (1 m³ initial + 10 × 0.4 m³ rain). Invalid routing speed rejects the entire step, even after infiltration ran on the staging copy. This does not claim coupled hydrodynamics, wildfire propagation or visualization.

## Dialogue persistence (M15/M17)

`PersistentNpc` restores a checkpoint for a fixed two-participant reference session, validates world/seed/identities, recovers the maximum committed request ID and conversation revision, and rechecks proximity and obstacle visibility before commit. The optional CLI accepts `--checkpoint INPUT OUTPUT` (`-` means start fresh). It writes only a new output file, and restores bounded memory and permissions from trusted local storage. No pending inference is carried between processes. Use access-controlled storage; no cryptographic integrity or crash durability. The controlled HTTP test runs two distinct processes, verifies saved files, and checks prior dialogue in the second request. No genuine model inference is claimed. This is not yet a graphical dialogue UI or general autonomous navigation implementation.

## Verification

Previous CI: run 48768863877, all five jobs passed. Final local regression: GCC Debug 84/84, Clang Release 84/84, Clang ASan/UBSan 84/84, combined optional Linux 96/96. Initial compiler warning in the new checkpoint test fixed without weakening warnings. No upstream repository modified, no new mandatory dependency, original architecture unchanged.
