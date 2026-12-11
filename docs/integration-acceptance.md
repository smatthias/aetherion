# Batch 08 — integration acceptance

## Rendering (M10/M19)

Optional Linux SDL2 runtime loader and real OpenGL core profile context, shader compile/link, vertex/index buffers, depth-tested indexed terrain rendering, keyboard orbit/zoom and offscreen PPM readback. The viewer renders a fixed 4×4 set of procedural terrain tiles. Its capture test rejects an empty frame and checks GL errors. This is a standalone experimental viewer, not a general RHI implementation. SDL2 ABI declarations and numeric constants are Linux-specific; Windows, hardware GPU, streaming LOD, input abstraction, asset pipeline, and TerraFlux renderer extraction remain unverified. No upstream graphics code copied.

## Environmental integration (M08/M13)

Optional source dependency for TerraFlux Physics infiltration, pinned to observed upstream main commit `8fbe639f9530842dd9e76b59a58780200542c123`:

- `include/terraflux/weather/infiltration.hpp`, Git blob `36fccf1be3f6b3fbc8ea451dbe118b67cf01e0b0`.
- `src/weather/infiltration.cpp`, Git blob `4a4a1d45d9cc5fa770a1a0911c93089cf260b1c6`.

CMake verifies SHA-256 of both files. Local test built exact matching blobs from the upstream repository outside the Aetherion tree. No vendor copy or redistribution. The upstream root MIT license was previously verified; broader component ownership review remains a release gate. Adapter adds rainfall, converts depths to total volumes using the canonical cell area, calls the actual upstream solver, validates conservation, and commits both soil and surface state atomically. Fixture parity against direct upstream invocation covers four cells with varying saturation. No hydrodynamic or wildfire propagation claim.

Optional NetCDF reader accepts a small ascending `lat`, `lon`, `elevation(lat,lon)` regional subset with explicit degrees and metre units. It rejects packed fields, explicit missing/fill metadata, invalid elevations, polar and wrapped/large regions. Uses a documented regional equirectangular approximation, not ENU. Caller supplies provenance including source datum and synthetic flag; not a verified external agency metadata record. Tested with synthetic NetCDF fixture and unit rejection, not actual GEBCO dataset; global/descending grids, geoid conversion and NOAA GRIB remain pending.

## Dialogue (M14–M16)

Single async provider worker with bounded queue and nonblocking polling on the owner thread. Cancellation invalidates the response, not the underlying provider call. Destruction joins outstanding work; providers must impose finite timeouts. The dialogue-domain executor stages permission journal and both player/NPC memories and commits atomically only for a valid current talk target. It does not implement movement, inventory or other world actions. The optional local HTTP CLI supplies multi-turn context to a configured local server. Controlled mock tests verify two turns, memory continuity, cancellation, stale revision and duplicate action rejection. No real model weights or STT/TTS were executed.

## Next

Generalize real rendering behind RHI, connect dynamic streaming and camera platform input; actual upstream wildfire/hydrodynamic and GEBCO/NOAA datasets; real local model execution plus domain action integration. Original design baseline remains unchanged.
