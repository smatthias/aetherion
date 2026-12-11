# Batch 15: graphical continuity, upstream dry transport and authoring

## World continuation

`engine/scenario/world_checkpoint.hpp` introduces the AECWv002 envelope for the viewer's fixed scenario. It wraps the existing AECPv001 encounter state and adds simulation tick, request ID, player velocity/contact state, camera yaw, per-identity route/waypoint state, optional surface and soil water arrays with field fingerprint, and the scenario house's translated origin. Bounds, finite values, roster and identity consistency, route terrain heights, occupied footprints, and water capacity are validated before publication. The staged restore does not mutate live state; the viewer applies validated state before building render resources. The old AECPv001 and AECWv001 readers remain independent. Checkpoint integrity uses a non-cryptographic checksum; files are trusted local plaintext, create-only publication, no crash-durability guarantee.

`--walk-world INPUT OUTPUT` is the recorded-dialogue interactive mode, with `-` for a new world. Escape/normal window closure saves to a new file. `--world-capture PPM INPUT OUTPUT STEPS` runs 1–240 deterministic scripted ticks for acceptance testing, including a building translation at tick 30 and an encounter at tick 120. Three separate graphical processes compare the final SHA256 for 120+120 and uninterrupted 240 ticks. This verifies authoritative serialized state, not framebuffer equality or cross-build floating-point identity. The framebuffer's dialogue overlay is presentation-only and resets after restart. Same scenario, same solver configuration and same build are required. The envelope is not a general ECS/plugin serializer, does not persist pending model jobs, input history, renderer assets, atmospheric state or wall-clock timing, and is not yet combined with live HTTP world sessions. Water-enabled saves cannot be resumed by water-disabled builds. Solver parameters and entire scenario topology are not fingerprinted; only the water grid identity is.

## Interactive authoring

F2 toggles editing of the existing scenario house. Arrow keys move it in continuous coordinates by a small amount per input frame, sample the terrain at its center, reject occupied or out-of-extent placement and stage city plus spatial index together. The same geometry is reused and its GPU buffer rebuilt; both navigation routes are invalidated for replanning. The translated position is persisted. Selection is restricted to that one house; no picking, creation, deletion, rotation, undo, general scene graph or full footprint terrain fitting. The edit is not coupled to water obstruction physics. Keyboard controls are implemented; scripted captures exercise the same edit operation, not manual SDL keyboard injection.

## Pinned upstream atmosphere

The optional `AETHERION_TERRAFLUX_ATMOSPHERE` option uses the existing `AETHERION_TERRAFLUX_PHYSICS_SOURCE` checkout at revision `8fbe639f9530842dd9e76b59a58780200542c123`. Source files are external and checked with SHA256 in CMake. The upstream repository is public, root MIT license; no upstream code is vendored or modified. Git blob hashes verified against retrieved upstream source:

| File | Git blob |
|---|---|
| `src/weather/dry_scalar_transport.cpp` | `35042861f6710882bcd9d73128c19634aef56ec5` |
| `src/weather/transport_model_contract.cpp` | `ea3900fce0ef4f809eff921b1c7f39fed6c7605a` |
| `include/terraflux/weather/transport_model.hpp` | `78eed529789e5055231414fbf3a768101b2aa5a5` |

The bounded adapter calls the actual upstream periodic single-layer dry transport solver, with prescribed discretely divergence-free winds. It stages the result, checks positive finite temperature, unchanged wind, and conservative temperature sum, and exposes a nearest-cell local-metre sample for the existing forcing interface. Rain is supplied separately and explicitly marked synthetic. Tests compare against the upstream solver and an analytical upwind fixture (300 K / 280 K pulse, half-cell displacement: 290 K / 290 K), verify conservative transport/diffusion and rollback on unstable time steps and divergent winds, and feed the sampled forcing into the reference water balance. Eight cells, 105 simulated seconds, initial/final temperature sum 2280 K, residual 0 K in the local fixture. No claims of physical heat-energy conservation, atmospheric momentum, moist dynamics, real meteorological data assimilation, forecast skill, wildfire propagation or live atmospheric coupling in the viewer. An additional CI job checks out pinned upstream sources and runs GL/water/atmosphere checks; remote execution is pending at push.

## Acceptance

- GCC Debug 102/102; Clang Release 102/102; Clang Debug ASan/UBSan 102/102.
- Combined optional GL, NetCDF, HTTP and upstream water/atmosphere 123/123.
- Separate GL-only executable built; manual 120+120 versus 240 process capture state comparison passed without upstream dependencies (BUILD_TESTING was disabled in that build).
- Batch 14 remote CI 48784524358 completed success in five configurations.
- A timed-out intermediate viewer build was rerun to successful completion. No warning suppression was added.
