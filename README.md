# Aetherion — OpenWorld Scenario Engine

Independent native C++20 engine. The [v0.9 Alpha baseline](docs/design/openworld-engine-design-v0.9-alpha.md) governs development. Aetherion is publicly available under the [MIT License](LICENSE). See [licensing and attribution](docs/licensing.md) for details. No database, model runtime, graphics stack or third-party library is required by the foundation.

## Build and test

Requires CMake 3.20+ and a C++20 compiler.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Run `build/debug/aetherion_probe headless` (on multi-config Windows: `build/debug/Debug/aetherion_probe.exe headless`). Profiles: linux, windows, headless, ps4, ps5, xbox-one, xbox-series-s, xbox-series-x. All profiles are synthetic; the probe uses the host clock/thread discovery and Null RHI, not a native console or GPU backend. This is a foundation probe, not the M05 scenario runner.

Core uses double precision, SI units, right-handed Z-up. The platform and RHI interfaces are internal C++ contracts; the versioned C plugin ABI is M04. Unsupported services return explicit errors. See [decisions](docs/ADRs/initial.md) and [reuse audit](adapters/README.md).

## Batch 02 — runtime and spatial foundations

Run `build/debug/aetherion_scenario scenarios/fixtures/reference.scenario` (multi-config Windows: use `build/debug/Debug/aetherion_scenario.exe`). The runner executes a fixed-step headless fixture with the statically registered reference plugin. The selected world provider is metadata until the terrain/provider milestones. See [runtime contracts](docs/runtime-foundation.md) for limitations and interfaces.

## Batch 03 — terrain and world sources

`aetherion_scenario` now loads four CPU terrain tiles and runs the selected provider. The procedural fixture uses a seeded, continuous local heightfield. Earth and hybrid scenarios require an explicit normalized elevation file; an optional normalized weather time series may also be supplied. The checked-in elevation/weather data are synthetic GEBCO/NOAA-shaped fixtures, not agency measurements or forecasts.

```sh
build/debug/aetherion_scenario scenarios/fixtures/earth.scenario scenarios/fixtures/world/elevation.txt scenarios/fixtures/world/weather.txt
build/debug/aetherion_scenario scenarios/fixtures/hybrid.scenario scenarios/fixtures/world/elevation.txt
```

See [terrain/provider contracts](docs/world-foundation.md). No raw NetCDF/GRIB reader, global terrain or GPU terrain renderer is claimed.

## Batch 04 — world interaction reference

```sh
build/debug/aetherion_world_demo terrain.obj
```

A separate headless executable generates a procedural terrain mesh, validates a Null RHI frame, runs 120 ticks of gravity/contact, places a reference building and advances a vehicle along a spline road. Optional OBJ output is local Z-up metres. This is a CPU reference demo, not an interactive graphical viewer. See [interaction contracts and reuse review](docs/interaction-foundation.md).

## Batch 05 — environmental coupling and cognition

```sh
build/debug/aetherion_cognition_demo
```

This default demo uses recorded responses and reports `genuine=0`. Optional native localhost chat-completions transport (requires pkg-config, libcurl and json-c; Python for optional tests):

```sh
cmake -S . -B build-local-http -DAETHERION_LOCAL_HTTP=ON
cmake --build build-local-http
ctest --test-dir build-local-http --output-on-failure
# Start a compatible local model server separately, then:
build-local-http/aetherion_live_dialogue MODEL_NAME MODEL_VERSION 8080
```

The local transport fails explicitly if the server is unavailable or the reply fails validation; it does not fall back to recorded speech. No real model weights or actual TerraFlux solver integration were tested in this batch. See [environment and cognition contracts](docs/cognition-environment-foundation.md).

## Batch 06 — interaction, checkpoints and scientific authoring

```sh
build/debug/aetherion_editor scenarios/fixtures/reference.scenario 21 30 10
build/debug/aetherion_scientific 42001 > sweep.csv
```

The editor emits a validated canonical fixture manifest to stdout; the scientific runner emits six synthetic closed-cell water-balance cases. New speech contracts support ordered text cues and interruption; reference checkpoints store explicit positions and NPC state with a corruption checksum and validated restore. Real speech, arbitrary ECS/plugin snapshots, upstream adapter transport and a graphical editor remain unimplemented. See [persistence and authoring contracts](docs/persistence-authoring-foundation.md).

### Batch 07: spatial acceleration, development SDK package and integrated demo

```sh
./build/debug/aetherion_benchmark
./build/debug/aetherion_integrated_demo
cmake --install build/debug --prefix ./out/sdk
cmake -S tests/sdk-consumer -B out/consumer -DCMAKE_PREFIX_PATH="$PWD/out/sdk"
cmake --build out/consumer
ctest --test-dir out/consumer --output-on-failure
```

The install exports `Aetherion::core` and `Aetherion::platform`, the C plugin ABI, native headers, default CLI binaries and fixture scenarios. The SDK is intended for development and its API may change. Optional HTTP transport is intentionally excluded from the installed default SDK. The static BVH accelerates AABB overlap queries; moving objects and ray/nearest acceleration remain pending. The integrated demo uses the Null RHI and recorded dialogue, not live inference or GPU rendering. See `docs/sdk-consolidation.md` for measured results and acceptance gaps.

### Batch 08 — integration acceptance

The optional Linux viewer renders terrain with SDL2/OpenGL. With SDL2 runtime and Mesa installed:

```sh
cmake -S . -B build-gl -DAETHERION_NATIVE_GL=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-gl --target aetherion_native_viewer
./build-gl/aetherion_native_viewer
# Left/right orbit, up/down zoom, Escape exits.
SDL_VIDEODRIVER=offscreen LIBGL_ALWAYS_SOFTWARE=1 ./build-gl/aetherion_native_viewer --capture terrain.ppm
```

This standalone renderer is not the final RHI backend or extracted TerraFlux renderer. Optional NetCDF regional input and pinned external TerraFlux Physics infiltration can be enabled with `AETHERION_NETCDF=ON` and `AETHERION_TERRAFLUX_PHYSICS_SOURCE=/path/to/terraflux-physics` respectively. The latter checks exact upstream file hashes. See [integration details](docs/integration-acceptance.md).

With `AETHERION_LOCAL_HTTP=ON`, `aetherion_live_session MODEL VERSION PORT` accepts up to 16 user turns on stdin. The local model server must already be running. No model is downloaded or bundled. A controlled HTTP fixture verifies multi-turn context; genuine inference is still an external acceptance gate.

### Batch 09 — first-person world integration

```sh
./build-gl/aetherion_native_viewer --walk
SDL_VIDEODRIVER=offscreen LIBGL_ALWAYS_SOFTWARE=1 ./build-gl/aetherion_native_viewer --walk-capture walk.ppm
```

WASD moves, left/right turns, Space jumps, E starts a proximity-checked **recorded** NPC interaction in the terminal, Escape exits. The scripted capture tests movement, tile replacement, building/NPC marker rendering and an in-memory dialogue checkpoint restore. Optional pinned TerraFlux surface-water routing is enabled with `AETHERION_TERRAFLUX_SURFACE_WATER=ON` and the existing external source path. See [integration round 02](docs/interactive-integration.md) for precise limitations and the upstream pin.

### Integration batch 10: incremental rendering, coupled water, persistent dialogue

The experimental OpenGL viewer retains one RAII vertex/index buffer pair and VAO per terrain tile. A one-tile horizontal boundary crossing uploads three new tiles, retains six, and retires three; the primitive building/NPC buffer is independent. CPU tile generation is still synchronous and the standalone viewer is not a general RHI implementation. Imported assets and upstream renderer extraction remain pending.

When both pinned TerraFlux Physics water solvers are enabled, `adapters/terraflux-physics/coupled_water.hpp` provides a transactional rainfall → infiltration → closed-boundary routing step. Rainfall is applied exactly once, soil and surface states commit together, and total volume is checked. This is not a validated hydrodynamic model or weather visualization.

With `AETHERION_LOCAL_HTTP=ON`, a dialogue session can persist between separate process invocations:

```sh
printf 'My name is Pat\n' | ./build-local-http/aetherion_live_session MODEL VERSION 8080 --checkpoint - first.aecp
printf 'Do you remember me?\n' | ./build-local-http/aetherion_live_session MODEL VERSION 8080 --checkpoint first.aecp second.aecp
```

Checkpoint outputs must be new paths; inputs are trusted local plaintext files. Positions, memory and committed request IDs are restored; pending requests and full physics state are not persisted. The CLI uses fixed spatial participants and does not yet connect genuine model dialogue or autonomous navigation to the graphical viewer. Actual model weights are not part of the controlled HTTP tests.

## Batch 11 — imported assets, water rendering and graphical NPC sessions

The Linux OpenGL walk viewer now parses a bounded local-metre Z-up OBJ subset, renders independent wall/roof material groups, and advances a terrain-following NPC along deterministic local waypoints. The existing per-tile GPU resources are retained. Run an external checked-in fixture with:

```sh
./build-gl/aetherion_native_viewer --walk-obj scenarios/fixtures/assets/house.obj
```

When `AETHERION_TERRAFLUX_SURFACE_WATER=ON` and the pinned upstream source is supplied, the viewer advances coupled infiltration and routing at 0.5-second simulation intervals and draws opaque terrain-following water patches in a small synthetic rainfall demonstration region. The forcing is intentionally exaggerated, not an actual forecast or physical free-surface visualization.

With `AETHERION_LOCAL_HTTP=ON` and `AETHERION_NATIVE_GL=ON`, a compatible local model server can be used without blocking the interactive viewer's main thread:

```sh
./build-gl/aetherion_native_viewer --walk-model MODEL VERSION 8080 --memory - first.aecp
./build-gl/aetherion_native_viewer --walk-model MODEL VERSION 8080 --memory first.aecp second.aecp
```

Press E to enter text, Return to submit, and Backspace to edit. Text and replies are displayed in the window title and accepted replies in stdout. The `--memory INPUT OUTPUT` option restores dialogue memory and request history, not the player or NPC spawn position; on exit it publishes a new checkpoint (no overwrite). The server is loopback-only. Without explicit model mode, E still uses the recorded provider. Actual model weights, a graphical conversation overlay, navmesh pathfinding and full world save/load remain pending. See [world content integration](docs/world-content-integration.md).

### Batch 12: materials, rain and multiple inhabitants

The optional Linux OpenGL viewer now draws a projected wall texture from a bounded P3 RGB texture, uses a parsed diffuse material fixture and caches immutable OBJ assets by content. The first-person world contains Ada and Ben with independent waypoint patrols, nearest-visible interaction selection and separate persistent dialogue histories. Visual wind-slanted rain uses the same exaggerated synthetic forcing as optional TerraFlux coupled water. Interactive model sessions restore player and NPC positions from trusted checkpoints (velocity resets); deterministic capture tests reset spawn positions while retaining dialogue memory. See [visual and cast integration](docs/visual-cast-integration.md) for limitations and verified tests. Actual model weights, graphical dialogue overlay, UV/PBR import, atmosphere, wildfire and full world persistence remain pending.

### Batch 13 integration

The viewer patrols use a bounded obstacle-aware local route planner, and dialogue is shown in a small bitmap overlay (ASCII, at most three lines). The optional water-cycle build also supports prescribed evaporation and soil drainage via a third pinned TerraFlux Physics solver: add `-DAETHERION_TERRAFLUX_WATER_LOSSES=ON` to the existing pinned source / surface-water configuration. See [integration notes](docs/navigation-dialogue-water-cycle.md) for limitations and the conservation fixture. Default tests: 94; combined optional tests: 110.

### Batch 14: dynamic-state continuation and authored assets

Reference simulation checkpoints (`AECWv001`) retain the independent simulation tick, player motion, one NPC navigation route, water and soil storage, and the original encounter payload. Separate-process continuation is tested against an uninterrupted 600-tick reference run. The existing viewer encounter save format is unchanged. External OBJ UVs and explicit MTL/PPM wall assets are supported in the experimental viewer (`--walk-obj-material OBJ MTL PPM`). Authored synthetic weather keyframes now drive rain and optional water updates. See [continuation and asset integration](docs/continuation-assets-weather.md) for limitations.

### Multi-character world continuation and building authoring (Batch 15)

The native GL viewer now has an experimental recorded-dialogue world session mode. Use a new output file on each run (existing files are never overwritten):

```sh
./build-gl/aetherion_native_viewer --walk-world - first.aecw
./build-gl/aetherion_native_viewer --walk-world first.aecw next.aecw
```

F2 toggles editing of the existing house; arrow keys translate it in continuous horizontal coordinates, with terrain-height correction and occupancy validation. F2 exits editing. Escape exits the viewer and saves its world state. The new AECWv002 envelope includes the two NPC routes, cognition, player motion, camera heading, building location, simulation time and optional water/soil storage. Same-build scripted captures verify byte-identical continuation (120+120 versus 240 ticks). Legacy live HTTP encounter saves retain their earlier format; active inference, general ECS/plugin state, the visual dialogue overlay and atmospheric state are not serialized by this envelope.

The optional `AETHERION_TERRAFLUX_ATMOSPHERE=ON` target links pinned upstream TerraFlux Physics dry periodic scalar transport with a local spatial forcing sampler. This is a prescribed-wind, single-layer temperature transport model, not atmospheric dynamics or forecast generation. See `docs/world-continuation-atmosphere-authoring.md` for limits and acceptance tests.

### Batch 16: persistent editable worlds with local model dialogue

`--walk-world` now writes the AECWv003 envelope (legacy v002 remains readable for builds without the atmospheric option). In F2 authoring mode, Tab cycles houses, Insert places another reusable house six metres ahead, arrows translate the selected house, and Delete removes an added house; F2 exits authoring mode. The original house is protected from deletion. Edits reject actor/building overlap and unreachable patrol goals. Up to 32 additional houses are supported.

With `AETHERION_TERRAFLUX_ATMOSPHERE=ON`, world sessions advance a pinned dry scalar transport field every 30 ticks and sample its temperature and prescribed wind; rain remains the authored timeline. Its 32-cell temperature field and elapsed time persist in the world envelope. Resume with the same solver configuration; atmospheric builds reject old saves missing the field rather than inventing history.

With `AETHERION_LOCAL_HTTP=ON`, use `aetherion_native_viewer --walk-world-model - first.aecw MODEL VERSION PORT` and resume with `aetherion_native_viewer --walk-world-model first.aecw next.aecw MODEL VERSION PORT`. Committed dialogue is stored with dynamic world state; outstanding HTTP requests are not resumed. The integration test uses a controlled HTTP endpoint, not actual language-model weights. See [Batch 16 integration notes](docs/world-extension-integration.md).

### Batch 17: construction transactions and activity/replay boundaries

In the existing F2 building editor, Z undoes and Y redoes the last accepted edit. History is session-local (up to 64 transactions) and each operation revalidates current actor occupancy, terrain and both authored patrol routes. Scripted capture exercises add/undo/redo and checkpoint continuation; manual key interaction remains unverified. The engine-side transaction API also supports conservative rotated building bounds, but viewer house geometry and v003 checkpoints still require zero yaw.

The new engine-side NPC activity scheduler accepts only authorized `visit` proposals targeting scenario-owned points of interest, plans bounded obstacle-aware routes and expires activities on a simulation tick deadline. The wildfire replay adapter validates normalized cumulative batch-runner frames and applies coarse complete-cell fuel bookkeeping with rollback and a caller-owned replay cursor. Neither subsystem is yet connected to the interactive viewer's model/simulation loop. No actual TerraFlux wildfire execution or physical burn-rate prediction is claimed. See [Batch 17 integration notes](docs/construction-activities-fire-replay.md).

### Batch 18: wildfire replay visualization and persistent rotations

`python3 tools/normalize_fire.py scenarios/fixtures/fire/runner-result.json --grid-key synthetic-replay-fixture --nx 3 --ny 2 --ignition 0 0 > replay.txt` converts a **hand-authored synthetic** runner-format fixture. With the optional native viewer built, `aetherion_native_viewer --fire-capture burned.ppm replay.txt` displays cumulative burned-area patches over synthetic terrain. This is not solver execution or a geographically registered forecast.

In F2 construction mode, R rotates a selected additional house by 15 degrees. The AECWv004 envelope persists these rotations and reads v002/v003 checkpoints. The original scenario house is not rotatable. The separate AEACv001 activity envelope serializes authorized routes, destination and expiry; restore revalidates the scenario catalogue and grants. Activity persistence is not yet wired into the live graphical world.

### Batch 19: persistent graphical world systems

With the native viewer enabled, `aetherion_native_viewer --walk-world-systems - first.aecw scenarios/fixtures/fire/replay.txt` starts an opt-in world with scheduled reference NPC activities, a fixed road with a kinematic vehicle, and time-dependent external wildfire replay. Resume with `--walk-world-systems first.aecw next.aecw scenarios/fixtures/fire/replay.txt`. The `AECWv005` envelope embeds the previous v004 world and the activity snapshot, vehicle parameter/speed and replay input checksum/cursor. The same replay file and scenario build are required. The demonstration uses controlled visit proposals, a hand-authored replay, and a single fixed road; it does not run a wildfire solver, supply live-model autonomous activities or simulate traffic. See [Batch 19 integration notes](docs/world-systems-integration.md).

### Batch 20: connected road plans, model-selected activities and terrain providers

The reference road-network integration supports validated whole-plan replacement, multi-segment journeys and a separate `AERTv001` transport checkpoint. The optional `aetherion_live_activity MODEL VERSION PORT` executable validates asynchronous local-model visit proposals and executes the authorized activity. With the optional native viewer, run `aetherion_native_viewer --earth-capture earth.ppm scenarios/fixtures/world/local-earth.txt` or `--hybrid-capture hybrid.ppm scenarios/fixtures/world/local-earth.txt` for native terrain captures from synthetic local elevation data. Multi-road and live-model activity APIs are not yet part of the graphical world loop. See [Batch 20 integration notes](docs/network-activity-terrain.md).

### Batch 21: integrated network worlds

`aetherion_native_viewer --walk-world-network - first.aecw scenarios/fixtures/fire/replay.txt earth scenarios/fixtures/world/local-earth.txt` starts a first-person Earth terrain world with connected roads, NPC activities and timed wildfire playback. Replace `earth` with `hybrid` for the blended provider, or use `procedural -` instead of an elevation file. Resume by replacing `- first.aecw` with `first.aecw next.aecw`. The `AECWv006` envelope binds the world and transport state to the exact provider input. Same-build continuation is verified; the terrain fixture is synthetic and constrained to the existing 100 m square village layout.

In F2 authoring mode, F3 appends a directed road from the last network node to a position six metres ahead of the player if the new plan passes terrain and building checks. Existing vehicle journeys are preserved; the new road is not automatically added to a journey. With `AETHERION_LOCAL_HTTP=ON`, use `--walk-world-network-model` with the same arguments followed by `MODEL VERSION PORT` for bounded background NPC visit decisions. Only controlled loopback HTTP responses have been tested. See [Batch 21 integration notes](docs/network-world-integration.md).

### Batch 22: regional exploration and communication foundations

Explore a configurable procedural region (size in metres):

```sh
./build-gl/aetherion_native_viewer --walk-regional 10240
./build-gl/aetherion_native_viewer --regional-capture regional.ppm 10240
```

Walk terrain retains overlapping CPU and GPU tiles and uses camera-relative tile XY offsets. The regional reference is not real Earth data; only the local terrain window is resident. The road-bound driving API is tested independently of graphical controls. For optional local speech synthesis with installed eSpeak/eSpeak NG:

```sh
python3 tools/synthesize_speech.py speech.wav "Welcome to Aetherion."
```

Configure `-DAETHERION_ESPEAK=ON` to enable real speech synthesis/PCM validation in CTest. Speech recognition and in-viewer playback remain pending. See [regional, driving and speech integration](docs/regional-driving-speech.md).

### Batch 23: geographic exploration, graphical driving and local voice

With NetCDF and OpenGL enabled, load a compatible user-supplied regional elevation file (local metre spawn coordinates optional):

```sh
./build-gl/aetherion_native_viewer --walk-geographic REGION.nc 200 200
./build-gl/aetherion_native_viewer --walk-drive-world - first.aecw scenarios/fixtures/fire/replay.txt procedural -
./build-gl/aetherion_native_viewer --walk-voice /usr/bin/espeak
./build-gl/aetherion_native_viewer --walk-model-voice MODEL VERSION PORT /usr/bin/espeak
```

The geographic mode is terrain-only with unverified source provenance. Terrain XYZ is camera-relative; other scene geometry still needs rebasing. The driving mode uses F for entry/exit, W throttle, S brake and the v007 checkpoint envelope; movement is constrained to the authored road. Voice modes use a trusted installed eSpeak/eSpeak NG binary, asynchronous synthesis and SDL queued PCM; X interrupts. Audio queue acceptance is verified with the SDL dummy driver, not physical speakers. See [geographic, driving and voice integration](docs/geographic-driving-voice.md) for limitations and regression details.

### Batch 24 — Indexed meshes, free vehicles and recognition

The native OBJ cache now retains indexed geometry without welding hard-normal or UV seams. A bounded reusable mesh catalogue exposes camera-relative CPU instance transforms. A separate terrain-following free-driving reference supports steering, reverse and staged fleet updates with its own `AEFVv001` checkpoint. Existing graphical driving remains road-constrained. The optional Linux `aetherion_local_capture` executable records one second of PCM16 on explicit request or recognizes a supplied WAV using local FFmpeg/PocketSphinx. Enable `AETHERION_POCKETSPHINX` with native GL/eSpeak/testing for the optional local recognition-path test. No physical microphone or recognition accuracy validation is implied. See [Batch 24 design and tests](docs/mesh-vehicle-recognition.md). Distant LOD is deferred until the real mesh pipeline is established.

### Batch 25 — Graphical free fleet and voice input

```sh
./build-gl/aetherion_native_viewer --walk-free-world - first.aecw scenarios/fixtures/fire/replay.txt procedural - scenarios/fixtures/assets
./build-gl/aetherion_native_viewer --walk-model-talk MODEL VERSION PORT /usr/bin/ffmpeg /usr/share/pocketsphinx/model/en-us /usr/bin/espeak
```

The opt-in free-world mode renders original reference vehicle, character and vegetation OBJ meshes and persists two off-road vehicles and driver occupancy in `AECWv008`. F enters/exits, W/S forward/reverse throttle, A/D steering, Space brake; the occupied vehicle uses a chase camera. The separate voice mode accepts explicit V push-to-talk (up to three seconds), sends the validated recognition transcript through the existing nearby NPC dialogue path, and synthesizes the response. X interrupts. Actual recognition-to-HTTP-to-SDL playback is verified using a generated audio file, a controlled HTTP endpoint and dummy audio device; recognition accuracy and physical devices remain unverified. See [graphical fleet, voice and assets](docs/graphical-fleet-voice-assets.md). LOD remains deferred.

### Batch 26 — articulated characters, vegetation and wheel poses

The existing `--walk-free-world` mode now animates the reference character's rigid arms and legs from actual per-tick displacement, renders independently steered front wheels and rolling rear/front wheels, and tilts the vehicle mesh using local terrain samples. The vehicle remains kinematic. In construction mode (F2), F4 plants a tree four metres ahead and F5 removes the nearest tree within eight metres. Trunks participate in conservative collision and route checks; vegetation edits are validated before publication. `AECWv009` persists the tree layout and embeds `AEFVv002`, including wheel roll and steering. The new reader also accepts v008/v001; old saves get default trees and zero wheel phases, subject to current collision validation. See [Batch 26 integration](docs/articulation-vegetation.md). Full skinning, jaw geometry, canopy physics and LOD are not implemented.

### Batch 27 — joint hierarchy, movable objects and weather response

The existing free-world viewer uses a bounded rigid joint hierarchy and deterministic wind-driven canopy sway. A separate clip sampling/blending API and `AEOBv001` movable-sphere snapshot provide reference pickup, carry, drop, mass-dependent impulse, gravity, swept static collision and simplified rain-dependent horizontal damping. Movable objects and animation clips remain independently tested APIs, not yet integrated into the graphical editor/animation state machine. See [Batch 27 integration](docs/joint-object-weather.md). Distant LOD remains deferred.
