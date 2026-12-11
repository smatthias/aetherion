# Batch 12 — Visual content and multi-character encounters

## Materials and rain

`engine/assets/materials.hpp` implements an explicit-stream MTL subset (`newmtl`, `Kd`) and P3 RGB PPM images (max value 255, dimensions up to 512×512, bounded input). It does not follow implicit file references or MTL `map_Kd`. `ObjCache` reuses immutable parsed geometry for exact source content; source bytes and entry count are bounded, not full heap consumption. No eviction or global GPU asset cache yet. The viewer parses a built-in material library and 4×4 texture, uploads RGB texture data to OpenGL and uses world-position projected texture coordinates for walls. This is not authored OBJ UV import, general MTL linking, or PBR. The external OBJ path remains unchanged. Sky is a simple overcast clear colour, not atmospheric scattering.

`rain_mesh.hpp` creates up to 96 deterministic wind-slanted streak quads in a camera-local volume. The viewer uses the same synthetic forcing parameters for visual rain and the optional coupled water step (2 Hz). Rain is exaggerated and visual-only; no atmospheric transport or impact physics, live NOAA data, or wildfire integration. Rain and NPC geometry are rebuilt when simulation steps advance. No performance claim beyond the existing incremental terrain buffers.

## Cast and persistence

Ada and Ben have separate identities, goals, grants, histories and patrol targets. `nearest_visible` performs range and registered-AABB visibility tests, with deterministic tie breaking. Manual E selection binds an identity before typing; response handling revalidates the selected character before committing. Only one dialogue can be pending. `restore_cast` checks world/seed, scenario-owned identities, position correspondence and valid serialized society state; legacy single-character checkpoints leave missing characters in caller-owned default state. Interactive viewer loads player and NPC positions after checking terrain and obstacle occupancy; player velocity resets. Scripted capture modes intentionally restart movement at the fixture spawn and restore cognition to keep regression input deterministic. Positions, permissions, action history and memories persist; physics velocities, patrol phase, water, clocks and terrain residency do not. Trusted local plaintext checkpoint format is unchanged.

The graphical controlled-server tests run Ada, then Ben, then Ada in separate processes with saved checkpoints; each identity receives only its own dialogue history. There are no actual model weights in this test. Speech, graphical text overlay, general navigation/crowds and model-selected autonomous routes remain outstanding. Dialogue continues to use the SDL window title and stdout. Native graphics remain Linux SDL2/OpenGL, tested with software Mesa, not physical GPU or native console validation.

## Acceptance

Batch 11 remote CI run 48777407369 passed all five jobs. Batch 12 local GCC Debug, Clang Release and Clang ASan/UBSan: 92/92 each. Combined optional Linux: 107/107, including viewer_cast_http. OpenGL-only capture passed. Final combined capture: 120 physics ticks, 1,446 triangles, 9 resident terrain tiles, 96 rain streaks, 890 rain-classified pixels, 1,631 Ben-classified pixels, 1.00623 m Ada and 1.01289 m Ben patrol distance, 4 upstream water updates. Pixel counts are framebuffer classification heuristics, not semantic segmentation. Capture uses recorded dialogue. Actual GL output is a separate local artifact, not committed to the repo.

Next: general authored UV/material texture binding and graphical dialogue overlay; real meteorological forcing/upstream atmospheric and wildfire integration; complete world checkpoint and navigation around obstacles.
