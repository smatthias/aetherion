# Batch 23 — Geographic terrain, graphical driving and local voice

## Geographic exploration

When `AETHERION_NETCDF=ON` and `AETHERION_NATIVE_GL=ON`, the Linux viewer can directly load a local, compatible GEBCO-layout NetCDF file using the existing `GebcoRegion` reader. The file remains user-supplied; provenance is explicitly unverified and conservatively marked synthetic. No geographic data is downloaded. The reader accepts a restricted ascending, unpacked lon/lat grid in a local equirectangular approximation, not an ENU/ECEF projection. The viewer requires both local extents to be at least 100 m.

```
./build-gl/aetherion_native_viewer --walk-geographic REGION.nc 200 200
./build-gl/aetherion_native_viewer --geographic-capture region.ppm REGION.nc 200 200
```

Optional spawn coordinates are in local metres (default 45, 50). This is terrain-only exploration, not a fully populated geographic scenario. The fixed regional tile window stays bounded to nine resident tiles. Terrain vertex XYZ is now tile-relative; a double-precision tile-origin-minus-camera offset is cast to float for rendering. Absolute terrain elevation remains available for the color shader. Other scene geometry remains absolute float. Distant LOD, real regional data validation, reprojection, streaming large datasets, and full scene rebasing remain pending.

The regression writes a synthetic 2×2 CF-style geographic grid spanning 0.01° of longitude and latitude near 50° N. It verifies 715.473 × 1113.19 m local extents, spawn (200, 200), and final (220, 200) after 240 ticks with real offscreen OpenGL rendering. The source is not measured elevation.

## Persistent road-constrained driving

```
./build-gl/aetherion_native_viewer --walk-drive-world - first.aecw scenarios/fixtures/fire/replay.txt procedural -
./build-gl/aetherion_native_viewer --walk-drive-world first.aecw next.aecw scenarios/fixtures/fire/replay.txt procedural -
```

The opt-in mode accepts the same provider arguments as the existing network world. F attempts nearby vehicle entry or a validated stationary exit (candidate at +1.5 m local Y); W applies throttle and S brake while seated. The controller constrains speed and trajectory to the current authored route. Seat entry/exit reset the pedestrian body to a terrain-supported pose; the in-seat camera follows the road heading. The car stays stationary when unoccupied. This is not a steering, tire-contact, traffic or off-road physics implementation. Scripted capture verifies entry and occupied movement; keyboard interaction and physical GPU/display are not manually verified. Vehicle exit and blocked exit remain covered by the engine regression.

`AECWv007` wraps the existing v006 world envelope with bounded velocity and an occupancy flag. Restoration validates the nested provider/road/checkpoint, road speed limit, stopped endpoint, and seated player pose. Older modes and envelopes are unchanged. The new mode requires v007 when resuming. Uninterrupted 240-tick execution matches a separate-process save at tick 90 and resume for 150 ticks byte-for-byte, including construction, activities, wildfire replay, vehicle position and velocity. At tick 90 the first segment distance is 2.275 m and velocity 3 m/s; at tick 240 segment 1 distance is 4.78333 m and velocity 4 m/s.

## Voice-enabled graphical dialogue

```
./build-gl/aetherion_native_viewer --walk-voice /usr/bin/espeak
./build-gl/aetherion_native_viewer --walk-model-voice MODEL VERSION PORT /usr/bin/espeak
```

Use E for NPC dialogue; in the HTTP mode enter text and submit as before. X interrupts speech. Only a committed, validated NPC reply is sent to the optional local speech adapter. The caller supplies a trusted local eSpeak/eSpeak NG executable. A single worker uses `posix_spawnp` without a shell, private temporary input/output files, a 512-byte input limit and 15-second process deadline. The existing bounded WAV decoder validates the generated mono PCM16 before queued SDL audio publication. The render loop polls asynchronously. Cancellation clears queued playback and discards a late worker result; if a worker is still running, a new request is not queued. The worker is joined on teardown; no detached work. Linux-only playback header is excluded from the portable SDK installation. No additional mandatory external runtime dependency; speech modes require a local synthesizer and audio driver.

`viewer_voice_playback` synthesizes recorded Ada dialogue, queues 70,992 bytes in the local eSpeak test and verifies queue clearing. `viewer_model_voice_playback` validates a controlled loopback HTTP reply, synthesizes it, queues 68,994 bytes and clears the queue. Both use a paused SDL dummy audio device to verify queue contents without sound hardware. Actual speaker output, microphone capture, speech recognition, spatial audio and lip sync remain pending. Genuine LLM weights were not executed. The optional Linux CI job now installs eSpeak NG and enables the voice regressions.

## Verification

Batch 22 remote CI run 48886653404: all six jobs passed. Batch 23 local GCC Debug with OpenGL, NetCDF, HTTP and eSpeak: 147/147 checks, including four new graphical integration tests. A separate dependency-free OpenGL build and 10.24 km regional capture pass. The local pinned TerraFlux checkout and alternate compiler/sanitizer matrix were not rerun. Remote Batch 23 CI is the portability gate. No upstream repository or design baseline was modified. Weighted core estimates: M06 93%, M07 75%, M08 60%, M10 87%, M11 70%, M12 78%, M16 56%, M17 90%; overall 75.26%, up from 74.08%.
