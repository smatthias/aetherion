# Batch 19 — persistent graphical world systems

The optional native viewer has two additional modes:

```
aetherion_native_viewer --walk-world-systems - first.aecw scenarios/fixtures/fire/replay.txt
aetherion_native_viewer --walk-world-systems first.aecw next.aecw scenarios/fixtures/fire/replay.txt
aetherion_native_viewer --world-systems-capture frame.ppm - first.aecw 150 scenarios/fixtures/fire/replay.txt
```

The legacy viewer modes and v004 checkpoints remain separate and unchanged in format. Systems mode requires v005 when resuming. It nests a complete v004 checkpoint and a bounded AEACv001 snapshot. It also stores a noncryptographic checksum of the exact normalized fire input, the replay cursor, and vehicle progress/speed. Trusted local inputs only; this is not authenticated or crash-durable storage. Static scenario topology, initial fuel, road geometry, terrain, solver build/configuration and replay bytes must remain unchanged across resume. The fuel field is deterministically reconstructed by replaying the immutable input up to the saved cursor; arbitrary edited fuel is not serialized.

* The two NPCs are granted separate scenario-owned destination IDs and receive controlled `visit` proposals at tick 121. The existing Activities scheduler authorizes, plans and executes the routes at fixed simulation ticks; the original patrol resumes after arrival. Full world restoration revalidates the activities. No actual model runtime chooses these activities. Live-model dialogue still uses the separate `--walk-world-model` mode.
* The external replay is applied at one frame per 60 simulation ticks, and only the changed burned-area mesh is rebuilt. The input fixture is synthetic. No wildfire propagation, flame/smoke effects or interactions with hydrology are claimed. A normalized replay covers the reference terrain; it is not georeferenced.
* One authored 24 m straight road is registered in the existing network and represented by a 128-triangle, terrain-sampled ribbon. The existing kinematic vehicle advances at 3 m/s, stops at the endpoint and restores its arc parameter. The vehicle mesh is a box, not a physical vehicle. The construction editor protects the sampled road corridor and revalidates remaining activity routes before accepting edits. General curved-road collision guarantees, road authoring, traffic, vehicle/actor collision and dynamic route assignment remain outstanding.

## Verification

Batch 18 remote CI run 48797680919 passed all six jobs, including the upstream solver checkout. Batch 19 local GCC Debug build with OpenGL, NetCDF and HTTP: 129/129 registered tests passed; pinned upstream sources were not present and other compiler/sanitizer configurations were not rerun. New core tests verify timed replay, wrong input/cursor rollback, deterministic fuel reconstruction, road mesh bounds and sampled corridor collision, and vehicle progression. New graphical integration test runs three separate processes: at tick 150, two fire frames, two active activities and vehicle parameter 0.3125; at tick 240 after resume, three frames, two active activities and parameter 0.5. Final checkpoint hashes match. A fourth process with altered input bytes is rejected and creates no save. This is serialized simulation state parity, not framebuffer parity (transient dialogue overlay is not restored).
