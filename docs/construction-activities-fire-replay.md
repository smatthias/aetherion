# Batch 17 — construction transactions, activity scheduling and wildfire replay

## Construction

`engine/scenario/construction_history.hpp` stages an individual building's before/after state and the spatial index. Placement, translation, rotation and deletion use continuous coordinates, terrain correction, conservative rotated AABB bounds and actor/building overlap checks. Undo and redo validate against the current city, terrain and actor occupancy; an invalid restore does not consume history. Accepted new edits clear redo. History is bounded to 64 transactions by default (hard limit 256). This is an owning-thread API; no concurrent edits or allocation-failure recovery guarantee.

The existing native viewer calls this transaction API for its zero-yaw fixed-template houses, with additional route-reachability checks against both NPCs' authored patrol goals before publication. It exposes Z/Y in F2 mode. Scripted world capture adds, undoes and redoes an added house at tick 60, before the existing three-process checkpoint comparison. Checkpoints still contain only the accepted resulting construction state, not the undo/redo history. Rotation is verified in the engine API, not rendered or serialized in the viewer. Manual keyboard interaction has not been verified. Selection remains Tab-based.

## NPC activities

`engine/scenario/activities.hpp` introduces a bounded owner-thread activity scheduler. The engine supplies the position, destination catalogue, time, terrain, obstacles and limits. A `visit` proposal must identify exactly one allowed destination; the model cannot inject coordinates, speed, time budget or world mutation. A route is prepared and checked before committing the society authorization journal; denied, stale and duplicate responses cannot start an activity. The caller advances it at bounded speed and timestep, and activities finish on arrival or expire at a specified tick. Removed/moved target points cancel the activity. Existing local navigation handles terrain and obstacles; no general crowd avoidance. The standalone recorded-response fixture reaches a destination by 17 waypoints (arrival tick 707 starting at tick 10); duplicate and expired requests are rejected. No genuine model weights used. The existing viewer still executes authored patrols and dialogue; this scheduler is not yet a persistent graphical subsystem.

## Wildfire contract review

Reviewed upstream `smatthias/terraflux-engine` main at `4d645fa75ac7f8bfa5a9308f29d770e47661cb88`, specifically `native-compute/src/grid_spread_runner.cpp` (Git blob `25babe24f5e8a893d40bf87f4b3ea4e990ae47ea`), `native-compute/include/terraflux/grid.hpp` and `native-compute/src/grid.cpp`. The executable starts with an ignition and emits a batch of active and cumulative burned cell coordinate sets; it does not expose a resumable per-world solver state API or kg/m² fuel consumption. Component-level provenance and reuse eligibility are not yet established. No upstream source copied, linked or executed.

`adapters/terraflux-engine/fire_replay.hpp` accepts normalized sorted row-major cell-index sets from an external batch result. The caller must bind coordinate conversion, extent, scenario and provenance to the correct field; raw JSON decoding and external executable invocation remain pending. The adapter rejects duplicate/out-of-range indices, disappearing burned cells, inconsistent active sets, nonterminal empty active sets, oversized sequences and a non-burning initial ignition. Frame publication stages a field copy, checks that the current state agrees with the preceding frame and rejects burning a cell with no remaining fuel. The caller-owned cursor advances on success only. This is a coarse complete-cell fuel accounting convention, not a physical rate of spread or mass consumption forecast. A hand-authored six-cell fixture burns three cells over three frames and preserves the sum of fuel and burned density (12 initially, 6 remaining + 6 burned). Resuming a copied field and cursor produces the same result. Invalid replay leaves both field and cursor unchanged. No disk/world checkpoint integration, wind coupling or graphical fire is claimed.

## Verification

- Batch 16 remote CI run `48790586192`: all six jobs passed, including pinned upstream Linux.
- Four new default CTest cases: fire replay, invalid replay rollback, construction history and authorized activities.
- GCC Debug, Clang Release, Clang ASan/UBSan: 108/108 each.
- Combined optional OpenGL/NetCDF/HTTP/upstream water/atmosphere: 130/130, including graphical continuation and HTTP world resume.
- No new mandatory dependencies or modifications to upstream repositories.
