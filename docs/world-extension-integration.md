# Batch 16 — editable persistent world and atmosphere

## State and authoring

AECWv003 wraps the previous AECWv002 envelope and adds a bounded ordered roster of up to 32 additional houses (reserved IDs 100+, fixed 4 m house template, zero yaw), elapsed atmospheric seconds and the scalar temperature array. The decoder accepts v002 with no extra fields. Atmospheric-enabled world sessions reject checkpoints without the expected atmospheric array/time instead of silently reconstructing history. Non-atmospheric builds reject saves containing atmospheric state. Same-build, same-scenario continuation is the supported verification target. Winds, grid topology, diffusivity and provenance are fixed by the synthetic viewer scenario, not independently serialized. Checkpoints remain trusted local plaintext, non-cryptographic checksummed and cooperative no-overwrite publication; not crash-durable.

F2 enables the existing building editor. Tab cycles through houses, Insert places the shared house template 6 m ahead, arrows translate the selection, and Delete removes an added house. The original house is protected. Placement validates terrain bounds, actor occupancy, building overlaps and route reachability for the authored NPC patrol destinations. Geometry and obstacle index are rebuilt, and routes are invalidated after changes. IDs of removed added houses may be reused; there is no general object identity service, rotation, arbitrary asset catalog, undo/redo or manual keyboard interaction verification yet. Saved extra houses are staged and validated on restore, including remaining route clearance.

## Environmental coupling

The existing hash-pinned upstream dry scalar transport solver is now linked into the optional OpenGL viewer. World sessions advance an 8 x 4 temperature grid at 2 Hz; periodic domain 100 x 100 m, initial 285 K except one 300 K cell, uniform prescribed east/north winds 1.5/0.4 m/s, diffusivity 0.1 m²/s. The player-local sampled forcing supplies the viewer and water update, preserving prescribed timeline rainfall. Spatial temperature is not yet a graphical heatmap; rain is visual-only and water is a reference routing model. No moist atmospheric physics, wildfire, prognostic wind, real forecast, or real-world accuracy claim.

At tick 240, 32 cells have elapsed 4 s; temperature scalar sum 9135 K, min 285.0000000178374 K, max 293.4916955691646 K. This is a scalar conservation diagnostic, not energy conservation. The scripted run contains two houses and both NPC routes. Separate-process continuation at tick 120 to 240 yields byte-identical checkpoint output to the uninterrupted run, both with and without optional upstream solvers. The capture at tick 240 shows the building edge, terrain, rain and dialogue; NPCs and water are outside the visible frame.

## Live model world sessions

`--walk-world-model INPUT OUTPUT MODEL VERSION PORT` shares the full world envelope with the existing asynchronous local HTTP transport. The test-specific `--world-model-capture FRAME INPUT OUTPUT TICKS MODEL VERSION PORT` exercises the same full checkpoint path across two processes. Revisions for committed memory use simulation ticks; no second turn may be submitted in the same committed tick. Request IDs recover from the world checkpoint; proximity, current target and permissions are revalidated before committing a response. In-flight model work is not serialized and is discarded on exit; no external model context beyond committed NPC memory is persisted. The controlled HTTP test saves at tick 120, resumes to 180, and verifies that the prior response is included in the second request. No genuine model execution or autonomous model-selected movement claim.

## Verification

- Batch 15 remote CI run 48787118896 passed all six jobs, including pinned upstream Linux.
- GCC Debug, Clang Release, Clang ASan/UBSan: 104/104 each.
- Combined OpenGL/NetCDF/HTTP/upstream water/atmosphere: 126/126.
- OpenGL-only executable built; direct CMake three-process continuation fixture passed (that build has BUILD_TESTING disabled).
- A strict compiler warning and invalid overlapping scripted house location were fixed; the timed-out optional rebuild succeeded on retry.
- No upstream source copied or upstream repository modified. No mandatory dependency added.
