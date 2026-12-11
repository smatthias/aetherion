# Core roadmap — v0.9 Alpha

Weights are from the architecture baseline; separate life, reality bridge, cognitive and console workstreams are not included in this denominator.

| ID | Deliverable | Weight |
| --- | --- | ---: |
| M01 | Repo, CMake, ADRs, license/provenance audit and CI | 3% |
| M02 | Core types, math, memory, logging, errors; unit tests | 3% |
| M03 | Platform/RHI contracts, desktop/headless/PS/Xbox mock profiles | 4% |
| M04 | Plugin SDK, dependency resolver, lifecycle and test plugin | 5% |
| M05 | ECS, jobs, events, clocks, scenario manifest and runner | 5% |
| M06 | Coordinate frames, spatial queries, precision tests | 4% |
| M07 | Adaptive terrain, streaming, residency and seam tests | 7% |
| M08 | Earth provider, GEBCO/NOAA ingestion and provenance | 6% |
| M09 | Generated world provider, seed/constraints and hybrid layers | 6% |
| M10 | Extract renderer, cooked assets, scene and profiling | 5% |
| M11 | Rigid bodies, character movement, navigation and roads | 5% |
| M12 | Construction, city, vehicles and transport reuse | 5% |
| M13 | TerraFlux Physics and wildfire coupling; parity checks | 5% |
| M14 | Model SDK, local inference, context/action validation | 7% |
| M15 | NPC perception, memory, goals, dialogue and social simulation | 7% |
| M16 | Speech, interruption, animation and inference scheduling | 4% |
| M17 | Local snapshots, replay, Matrix DB and Terratec adapters | 5% |
| M18 | Scenario editor, world authoring and scientific batch runner | 5% |
| M19 | Optimization, explicit graphics backend, portability tests | 5% |
| M20 | Public SDK/package release and end-to-end verification | 4% |

Batch 01: local GCC Debug, Clang Release and Clang ASan/UBSan Debug each passed 8/8 CTest checks. Windows CI and component-level provenance remain unverified. M03 mock profiles do not establish native console compatibility. Next batch: M04–M06. M14/M15 interface prototypes should start after M04/M05 stabilize, as specified by the baseline.

Batch 02: M04–M06 reference implementations, 21 CTest suites (13 new). Batch 01 GitHub Actions run 48750321906 passed Ubuntu and Windows Debug/Release. The plugin registry supports one version per ID, static registration and ordered rollback; cryptographic package lockfiles and dynamic loading are not implemented. Scenario runtime is serial, with a bounded event queue, job DAG and isolated fixed-step worlds. The v1 text manifest is a fixture format, not the full authored scenario schema. WGS84/ECEF/ENU and camera-relative transforms plus deterministic reference spatial queries are implemented; accelerated spatial trees, non-Earth planetary transforms and geoid conversions remain pending. Next: M07–M09.

Batch 03: M07–M09 reference terrain, normalized Earth/forecast fixtures, procedural and hybrid source composition, headless provider integration. Batch 02 Linux CI passed, Windows failed C4459; fix included, remote verification pending. See docs/world-foundation.md for explicit limitations. Next: M10–M12; code reuse remains gated on component provenance.

Batch 04: M10–M12 reference mesh/OBJ, immutable scene snapshots and Null RHI frame validation; translational terrain-contact bodies, character movement, spline routing, continuous building placement and kinematic single-segment vehicles. 45 CTest checks pass in GCC Debug, Clang Release and ASan/UBSan Debug. See docs/interaction-foundation.md for explicit limitations and candidate reuse components. Batch 03 remote CI passed 3/4 jobs; Windows Release C4756 candidate fix included. Next: M13–M15. No native GPU or console compatibility claim.

Batch 05: M13–M15 reference coupling and cognition. Batch 04 CI run 48758726026 passed all four Linux/Windows configurations. 57/57 checks pass in GCC Debug, Clang Release and ASan/UBSan Debug; optional local HTTP build passes 61/61 including four loopback contract tests. Reference water/fuel balance is not TerraFlux numerical parity. Model transport can connect to a configured local server but no real model has been run; recorded demo is not inference. See docs/cognition-environment-foundation.md. Next: M16–M18. Estimates M13 30%, M14 50%, M15 35%; weighted core estimate 45.65% (previous 38.20%). Separate life/console/cognitive expansion gates remain excluded.

Batch 06: M16–M18 reference speech contracts, ordered/interrupted turns, bounded checkpoint/restore with NPC permission and duplicate-request history, reference position replay, neutral ecosystem adapter interfaces, fixture manifest CLI and synthetic water-balance sweeps. Batch 05 CI run 48760749320 passed all four Linux/Windows configurations. 71/71 checks pass GCC Debug, Clang Release and ASan/UBSan Debug; optional HTTP configuration 75/75. Estimates M16 35%, M17 45%, M18 40%, weighted overall 51.30% (previous 45.65%). See docs/persistence-authoring-foundation.md for explicit limitations. Next: M19–M20, then close outstanding acceptance gates; no new milestone added to the baseline.

Batch 07: M19 static BVH overlap queries with deterministic reference parity, measurable CPU/storage benchmark; M20 relocatable CMake install/export, external SDK consumer and end-to-end recorded dialogue/checkpoint demo. Batch 06 CI run 48762033676 passed all four Linux/Windows configurations. 76/76 checks pass GCC Debug, Clang Release and ASan/UBSan Debug; optional HTTP 80/80. Estimates M06 90%, M19 30%, M20 50%; weighted core estimate 55.00% (previous 51.30%). All 20 milestones now have a reference foundation; full acceptance remains outstanding. Next consolidation: native renderer extraction and viewer (M10/M19), real TerraFlux solver and dataset adapters (M08/M13), real model server and authoritative dialogue/action execution (M14–M16). No extra roadmap weight. No public release, native GPU backend, live LLM or console support claim.

Batch 08: real experimental Linux SDL2/OpenGL terrain viewer with software GL capture (not final RHI or TerraFlux renderer extraction), pinned actual upstream TerraFlux Physics infiltration adapter, regional NetCDF reader tested on synthetic fixture, asynchronous single-provider worker and transactional multi-turn dialogue memory with controlled HTTP tests. Batch 07 CI run 48763171073 passed all four Linux/Windows configurations. See docs/integration-acceptance.md. Estimates M08 50%, M10 60%, M13 40%, M14 60%, M15 45%, M16 40%, M19 40%; weighted core estimate 58.95% (previous 55.00%). Real agency data, live model weights, complete RHI integration, upstream renderer reuse, and native consoles remain pending.

Batch 09: first-person experimental OpenGL viewer, terrain-contact fixed-step movement, bounded fixed-level neighbourhood replacement, primitive building and NPC rendering, proximity/AABB visibility and recorded dialogue checkpoint restore, separately tested bounded authorized movement proposal, pinned upstream surface-water routing adapter and parity fixture. Batch 08 CI run 48766031163 passed all five jobs. Default local 83/83 in GCC Debug, Clang Release and ASan/UBSan; combined optional configuration 93/93. Estimates M07 70%, M10 65%, M11 50%, M12 40%, M13 45%, M15 55%; weighted core estimate 61.00% (previous 58.95%). See docs/interactive-integration.md; wildfire, weather visualization, live model integration into viewer, general RHI, true async streaming and full persistence remain pending. Next: modular renderer/terrain backend and actual asset reuse; expanded TerraFlux coupling; persistent live NPC sessions and bounded navigation.

Batch 10: per-tile OpenGL VAO/VBO/EBO ownership and incremental uploads, transactional combined upstream infiltration and surface-water routing (single rainfall application), checkpoint-backed spatial dialogue CLI with committed request-ID recovery and two-process controlled HTTP integration. Batch 09 CI run 48768863877 passed all five jobs. Local 84/84 GCC Debug, Clang Release and ASan/UBSan, combined optional 96/96. Estimates M10 70%, M13 50%, M15 60%, M17 50%, M19 45%; weighted core estimate 62.35% (previous 61.00%). General RHI, imported assets, weather visualization, wildfire, live LLM in graphical viewer, autonomous navigation and full world persistence remain pending. See docs/incremental-integration.md.

Batch 11: bounded OBJ ingestion (positive position and position//normal faces, convex planar quads, named material groups), external building fixture and fixed material palette, deterministic terrain-following NPC patrol, coupled upstream water visualization, graphical async local HTTP dialogue and cross-process encounter-memory restore. Batch 10 CI run 48771742377 succeeded. Default local 87/87 in GCC Debug, Clang Release and ASan/UBSan; combined optional 101/101; OpenGL-only capture passes. Estimates M10 75%, M11 55%, M12 45%, M13 55%, M14 65%, M15 65%, M17 55%; weighted core estimate 64.30% (previous 62.35%). See docs/world-content-integration.md. Actual model weights, broad asset formats/materials, navmesh, rain particles, wildfire, true free-surface rendering and full world persistence remain pending.
