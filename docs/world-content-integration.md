# Batch 11 — integrated world content

## Assets and scene

The strict OBJ reader has bounded line, input, vertex, triangle and material-group counts. It accepts local-metre Z-up `v`, `vn`, `usemtl`, and positive-index `f` records (position-only or `position//normal`, triangles and convex planar quads). Unrecognized records, external MTL files, texture coordinates, relative indices and invalid geometry are rejected, rather than silently ignored. The native viewer accepts an explicit local OBJ path and checks that every vertex remains inside the conservative building collision bounds. It maps `roof` to a red material, other names to the wall material, and keeps independent building, character and terrain resources. No general asset cache, MTL/texture loading, PBR, glTF or upstream renderer extraction is claimed. The checked-in house fixture is original simple geometry, not an upstream import.

## Environment

An optional viewer path links the previously pinned TerraFlux Physics infiltration and surface-water routing solvers. A small 8×4 grid covers x=52..62 m, y=48..51 m. At 30 physics ticks (0.5 s), the coupled solver applies rainfall once and validates combined water storage before publication. The display uses per-cell terrain-following opaque patches and an intentionally exaggerated synthetic rate of 0.08 m/s for visibility. It does not represent a validated forecast, a free-surface hydrodynamic solution, precipitation particles or open boundaries. No new upstream code is copied or modified.

## NPCs

A deterministic two-way waypoint patrol follows sampled terrain with a conservative swept AABB obstacle test and speed limits; no navmesh, crowd avoidance, dynamic replanning or model-selected autonomous route is implemented. The graphical viewer supports an explicitly selected loopback HTTP model provider via the existing worker. SDL text input appears in the window title; the simulation continues while inference is in progress. A dialogue revision separate from the physics tick prevents routine simulation advancement from invalidating every response. Position, line of sight, permissions, target, request identity, deadline and token bounds are rechecked before a response can commit. Capture mode waits for the controlled response only for deterministic tests; interactive mode polls without blocking. Recorded and model transport modes are explicitly separate.

`--memory INPUT OUTPUT` loads trusted local checkpoint data, restores the conversation and committed request IDs, and saves a fresh checkpoint on exit. The demo deliberately respawns the player and NPC at the standard positions; it does not restore all world state. The file records positions but this application only restores cognition and revision. No encryption or overwrite support. The controlled two-process HTTP test verifies memory context across restarts; it does not execute actual model weights or test manual SDL input events. Genuine inference requires a running compatible model server.

## Verification

- GCC Debug, Clang Release and ASan/UBSan Debug: 87/87 each.
- Combined optional build: 101/101, including OBJ import/export round-trip, invalid input, terrain patrol collision checks, water geometry, actual OpenGL external OBJ capture and two-process HTTP memory restore.
- Separate OpenGL-only Release build and first-person capture: pass (no HTTP or water solver).
- Mesa llvmpipe 4.5 core, 640×480: 1242 triangles, 9 resident terrain tiles, 12 total uploads, 6 retained, 3 evicted, 2 imported material groups, 120 patrol ticks, 1.00623 m path length, 4 water steps, 53069 cyan-classified pixels. Pixel classifiers are approximate, not object-ID render passes. Physical GPU performance and Windows graphical support are unverified.
- Prior Batch 10 remote CI passed; Batch 11 remote CI not yet verified at publication.
