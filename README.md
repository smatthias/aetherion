# Aetherion — OpenWorld Scenario Engine

Independent native C++20 engine. The [v0.9 Alpha baseline](docs/design/openworld-engine-design-v0.9-alpha.md) governs development. This repository is not an RCS submission. No database, model runtime, graphics stack or third-party library is required by the foundation.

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
