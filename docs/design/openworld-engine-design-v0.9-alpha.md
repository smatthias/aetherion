# OpenWorld Scenario Engine — v0.9 Alpha

Architecture baseline, 10 December 2026. Text transcription from the original 45-page design DOCX in the project conversation library; figures are represented by their captions. The original illustrated document remains authoritative. No architectural changes are implied by this transcription. The older v0.2 filename referenced within the text is superseded by this v0.9 filename.

## Original page 1

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




OpenWorld Scenario Engine
Design document | v0.9 Alpha
Date: 10 December 2026
Status: Architecture baseline; implementation not started in the new repository
Classification: Independent long-term project; not an RCS v2 submission
Current core license: [MIT](../../LICENSE). Review each external dependency separately before reuse.

Vision
Create a native C++ simulation and game engine in which the programmer defines the world, its physical laws, its
inhabitants and its rules. The engine is not tied to one game genre or one environmental model. It must support
real Earth, invented worlds, interactive games, scientific batch runs and digital twins using the same runtime.
Two world sources are equally fundamental: real-world geography and environmental forcing (GEBCO, NOAA and
TerraFlux Physics), and programmer-defined, procedurally generated worlds. Both feed a continuous 3D world
model. A third, hybrid composition is supported explicitly, not by silently blending real and synthetic data.
Characters must be capable of genuine runtime-generated conversation and context-sensitive behavior. Actual
language models, not exclusively prerecorded lines or dialogue trees, provide the language and reasoning layer.
Their proposals remain subject to the world's rules, physics, access permissions and authoritative state.

Baseline principles
   Reuse existing TerraFlux, Terratec and Matrix DB capabilities before writing replacements. Keep their projects
    independently useful and independently versioned.
   Native C++20 public core; optional adapters, no compulsory database, Python runtime, graphics stack or
    model provider in the headless core.
   Continuous coordinates, adaptive spatial resolution, explicit world streaming and independent simulation
    residency.
   PC, PS4/PS5 and Xbox One/Series X/S interfaces from day one; Nintendo is an evaluation target. Restricted
    console code stays outside public repositories.
   Reproducible simulation, auditable data and model provenance; no claim of validated science or console
    support without verification.

Document governance
This is the living design baseline. Future revisions append decisions, superseded assumptions, acceptance criteria
and newly proposed features. Store the Markdown source under docs/design/ and use architecture decision
records (ADRs) for changes. Preserve existing independent repositories; do not make integration commits until
authorized.
Revision history: v0.1 Alpha — original dual-world and LLM architecture. v0.2 Alpha — Xbox profiles, console
portability gates and embedded architecture figures. v0.1 remains archived. v0.3 Alpha — seasonal ecology, sports,
services, economy, education, travel and persistent multiplayer life. Prior revisions remain archived. v0.4 Alpha —
Reality Bridge, real learning, research and transferable outputs. v0.5 Alpha — contained simulation and controlled
artifact export. v0.6 Alpha — portable intellectual work, missions, social discovery and subscription model. v0.7
Alpha — venture laboratory, prototypes and independent real-world launch. v0.8 Alpha — detailed runtime,
simulation LOD, rendering and interaction design. v0.9 Alpha — distributed cognitive engine, adaptive inference
budgets and scaling gates. The real-money marketplace remains deferred.




                                                                              ARCHITECTURE BASELINE • 10 DEC 2026   |   1
```

## Original page 2

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




01 / Engine architecture and ownership
 Layer                       Responsibility
 Applications                Games, editor, dedicated server, scientific runner
 Scenario runtime            Rules, plugin selection, clocks, goals, initial state, save/replay
 Domain plugins              Terrain, construction, transport, weather, fire, cognition, economy
 Engine core                 ECS, spatial queries, jobs, events, state, assets, streaming, diagnostics
 Platform and RHI            Graphics, input, audio, storage, threads, network, GPU resources
 Backends                    Linux/Windows, headless/null; planned restricted PS4/PS5 and Xbox One/Series X/S
Dependency direction: applications → scenario runtime → contracts → core services → platform interfaces.
Plugins use versioned service contracts; the core never imports a domain plugin. Renderers consume immutable
scene snapshots and do not own scientific state. Plugins may register capabilities and use declared dependencies,
not import another plugin's private classes.

World and runtime composition
WorldSource → canonical world data → terrain/streaming → authoritative simulation → scene snapshots / scientific
output
Both world routes implement the same provider interfaces. The runtime can load several isolated worlds, run
scenarios in parallel and instantiate multiple independent plugin contexts. Assets and immutable datasets may be
shared, but mutable world state, random streams, clocks and agent memory must not leak between instances.

Continuous space and spatial queries
Use double-precision world transforms, local tangent frames for regional physics and camera-relative float
positions on GPUs. Adopt metres, seconds, kilograms, Kelvin for thermodynamic calculations, radians internally
and a right-handed Z-up convention. Support local Cartesian, WGS84 geodetic, ECEF and ENU; declare horizontal
and vertical datums and conversion accuracy. At planet scale, use ellipsoid-aware tiles and address poles and
antimeridian explicitly.
Start with a terrain quadtree, static BVH and dynamic AABB tree. Add loose octrees, R-trees, spline/road graphs
and navigation meshes when needed. Spatial partitions are implementation details: entities and roads are never
required to snap to tiles. Numerical solvers may retain their own grids, finite-volume meshes or particles.

Streaming and simulation residency
Unloaded → Requested → Loading → CPU ready → GPU ready (optional) → Active → Dormant → Persisted / Evicted
Use asynchronous I/O, cancellation, bounded queues, asset leases, memory budgets and deterministic tile
identifiers. Terrain LOD is screen-error controlled, with seam stitching and independent collision meshes.
Simulation residency is independent of visibility: a distant city, weather field or wildfire may continue without
rendering. Distant agents use explicit lower-fidelity representations with consistent handover to local simulation.




                                                                                         ARCHITECTURE BASELINE • 10 DEC 2026   |   2
```

## Original page 3

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




02 / Route A — Real Earth and environmental
physics
The Earth route supplies a geographically referenced world with real land and seafloor elevations, time-dependent
environmental forcing and physical models. It is suitable for aviation, maritime scenarios, environmental research,
digital twins and real-location games.
    Source / service             Intended role
    GEBCO                        Global topography and bathymetry baseline, with source-quality metadata
    Higher-resolution DEM /
                                 Regional terrain, coastline and local detail where licensed
    surveys
    NOAA GFS / NOMADS / NCEI     Analysis, forecasts, archived model fields and ocean/climate inputs as available
    TerraFlux Physics            Atmosphere, wind, moisture, weather, hydrology, ocean and climate models
    TerraFlux Engine             Independent wildfire solver; terrain/weather inputs via spatial adapter
    Optional geospatial layers   Land cover, roads, buildings, vegetation and hydrography from licensed sources
    Matrix DB (optional)         Observations, catalogues, time-series and provenance
GEBCO's 2026 grid is a global 15-arc-second elevation model, approximately 460 m north–south at the equator. It
is not street-level or navigation-grade terrain. Higher-resolution data or explicitly labelled synthetic detail are
required for local interaction; interpolation cannot create surveyed accuracy. Retain the source identifier/type grid
and attribution when supplied. [1]

Data pipeline
    1. Acquire versioned datasets through offline tools or approved network providers; record URL, timestamp,
    license, checksum and coverage.
    2. Validate units, coordinate systems, vertical reference, missing values and quality flags. Reproject only with
    declared transformations; never assume sea level equals ellipsoid height.
    3. Cook tiled, multiresolution elevation, material, water and field assets. Preserve source resolution separately
    from render LOD.
    4. Load observations, analysis or forecast fields into canonical spatiotemporal contracts; interpolate with
    declared rules and uncertainty. NOAA forecasts are model output, not ground truth. [2–3]
    5. Couple TerraFlux Physics solvers through validated initial/boundary conditions. Keep observed, forecast,
    simulated and rendered fields distinguishable.
    6. Publish terrain, weather and water samples to the engine. Render clouds, waves and precipitation from the
    authoritative environment state, not independent visual weather.

Operating modes
      Historical replay: pinned archived inputs and simulation interval.
      Live/forecast-driven: timestamped ingestion, issue/valid times, cache and stale-data policy.
      Counterfactual: fork real initial conditions, then simulate user-defined changes without overwriting original
       observations.
      Offline: use a packaged regional dataset; no compulsory network connection.
Alpha acceptance: a coastal regional world loads land and underwater elevations, reports provenance, samples a
weather field and runs the same scenario headlessly and interactively. Missing or stale data are flagged; synthetic
detail is labelled. No scientific accuracy claim until validation against reference data.




                                                                                          ARCHITECTURE BASELINE • 10 DEC 2026   |   3
```

## Original page 4

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




03 / Route B — Programmer-defined generated
worlds
A generated world is not merely a random heightmap. Its geography, physics, biomes, societies, technology,
settlements and story constraints are explicitly defined by the game or scenario programmer. The generator
produces the same canonical world representation as the Earth provider.

World definition contract
 Specification                  Examples
 Geometry and scale             Flat region, spherical planet, radius, boundaries, elevation limits
 Physical environment           Gravity, atmosphere, rotation, day/year duration, sea level, temperature
 Generation constraints         Seed, coastlines, mountain ranges, islands, tectonic/erosion rules
 Ecology                        Biomes, soils, vegetation, water, species distributions
 Infrastructure                 Settlements, roads, ports, buildings, utilities, resource distribution
 Society and lore               Languages, cultures, history, professions, factions, laws, economy
 Simulation rules               Realistic or fictional physics profiles, permitted actions, time scale
 Author controls                Fixed landmarks, hand-authored regions, exclusions, overrides and edits
Example programmer-authored YAML (illustrative, not yet executable):
  world:
   provider: procedural
   seed: 42001
   topology: spherical
   radiusMetres: 6371000
   gravityMetresPerSecondSquared: 9.81
   rotationPeriodSeconds: 86400
   generators: [continents, erosion, hydrology, biomes, settlements]
   constraints: {coastline: authored, settlementCount: 12}
   physicsProfile: earthlike
   lorePack: worlds/aurora/lore.json
   overrides: worlds/aurora/landmarks.geojson


Generation pipeline
Generate global topology → elevation and seafloor → drainage and climate → biome/material layers →
vegetation/resources → settlement and transport graphs → structures and interiors → agent populations. Stage
outputs are immutable artifacts with generator version, seed, parameters, dependency hashes and validation
results. Use chunk-stable seeds and boundary contracts so stream order does not change generated geography.
LLM-assisted lore or settlement proposals must be validated and frozen before becoming world facts.
An Earth-like generated world can reuse TerraFlux Physics with synthetic initial/boundary conditions. Non-Earth
gravity, atmospheric chemistry or rotation require explicit solver capability checks; unsupported combinations are
rejected rather than silently treated as Earth. A game may define fictional mechanics using separate providers with
documented semantics.
Hybrid mode: real terrain with fictional settlements, historical reconstruction with authored changes, or an
invented region attached to a real world. Define precedence per layer and region, track provenance, preserve
seams and prevent synthetic features being presented as observations.
Alpha acceptance: identical seed/configuration/version yields matching terrain and settlement hashes on the
reference build, independent of chunk load order. Programmers can pin landmarks and regenerate only affected
regions; the same terrain queries, physics and renderer work for both routes.




                                                                                            ARCHITECTURE BASELINE • 10 DEC 2026   |   4
```

## Original page 5

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




04 / LLM-native characters and living societies
The LLM is a real runtime inference component, not a random selector of prerecorded sentences. Characters
should respond naturally to open-ended speech, remember experiences, maintain relationships, reason from the
world they perceive and pursue their own goals. Naturalness is a quality target, not a guarantee of human-
equivalent cognition.

Character architecture
 Component                   Responsibility
 Identity                    Name, biography, personality, culture, language, profession, values
 Embodied state              Location, health, fatigue, needs, possessions, skills, animation
 Perception                  Visible/audible objects, local events and authorized knowledge
 Working memory              Recent conversation, current goals, relevant sensory context
 Episodic memory             Timestamped experiences, promises, relationships, outcomes
 Semantic memory             Learned facts and lore; source, confidence and visibility
 Cognition                   LLM interpretation, dialogue, reflection and proposed plans
 Executive controller        Goal scheduling, behavior tree/utility AI, validated action execution
 Presentation                Streaming text, STT, TTS, prosody, facial animation and lip sync
The world programmer defines character archetypes, social rules, knowledge boundaries, allowed actions, model
requirements and tone. Individual agents accumulate different experiences. They may disagree, misunderstand,
learn, forget, make promises or change relationships. Their beliefs are not automatically true: a character can be
mistaken without corrupting authoritative world state.

Runtime interaction loop
Perception → retrieve permitted memories → build context → infer dialogue/intent → validate → act/speak →
observe outcome → update memory
A player can speak naturally to an NPC, interrupt, ask follow-up questions or refer to previous events. An NPC can
initiate a conversation or consult another NPC without a player being present. Characters can exchange
information, negotiate, collaborate, travel and pursue schedules, all through registered actions. The LLM can
express an intention, but cannot teleport an entity, invent inventory, overwrite physics or directly change a save
file.

Memory and social continuity
Use event-sourced memories with subject, timestamp, location, participants, source and access scope. Retrieve by
relevance, recency and relationship; summarize old episodes with references to original events. Bound memory
size; distinguish private memories, shared knowledge, rumors and confirmed facts. Save relationships, goals and
memory alongside the world. Provide per-scenario policies for decay, forgetting and retention of player voice/text.
Distant inhabitants use lightweight schedules and aggregate social/economic simulations; promote nearby or
important characters to rich cognition. One shared model instance may serve thousands of identities over time. Do
not allocate a model per NPC or call one every simulation tick.
Alpha acceptance: a player holds an unscripted multi-turn conversation with two distinct NPCs, returns after a
save/load, and observes consistent memories, differing knowledge and context-sensitive actions. A character
cannot disclose an event it had no authorized way to learn.




                                                                                         ARCHITECTURE BASELINE • 10 DEC 2026   |   5
```

## Original page 6

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




05 / Model runtime, action contracts and
safeguards
Inference as an optional engine service
Provide IModelRuntime, IConversationService, IAgentMemory, IPerceptionService, IActionRegistry and
ISpeechService. The engine owns request scheduling, context assembly, cancellations, permissions, timeouts and
token budgets; model providers implement inference only. Use a provider abstraction so scenarios can choose
actual local model weights or approved remote models without changing the gameplay code.
 Runtime option                     Intended use
 Embedded or local-process
                                    Desktop/offline play; evaluate llama.cpp with pinned compatible GGUF models [4]
 inference
 Remote inference server            Larger models, shared batching, dedicated game servers and research
 Hosted model API                   Optional quality tier; explicit network/cost/privacy constraints
 Recorded provider                  Deterministic replay and CI; not the production dialogue mechanism
 Lightweight non-LLM
                                    Background agents, emergencies or unavailable inference; not a substitute for rich NPC dialogue
 behavior
No model family or weights are mandatory yet. Evaluate latency, multilingual quality, character consistency, tool
use, licensing, model redistribution, memory use and actual hardware compatibility. Console inference is an open
engineering question: use static adapters, approved remote services or tested local runtimes as available; never
assume PC models run acceptably on PlayStation or Xbox. Use device-specific inference budgets and explicitly
handle offline operation.

Structured model response (illustrative)
  {
      "speech": "The bridge is closed. We can take the road by the river.",
      "emotion": "concerned",
      "intent": "navigate",
      "actions": [{"type": "request_route", "targetId": "river-road"}]
  }

The host validates schemas, capabilities, identity, visibility, range, inventory, authorization, cooldowns and world-
state version. It executes allowed commands on the authoritative simulation thread, reports rejection or success,
and records the result. Models must not receive arbitrary shell, filesystem, network or database access. Treat
retrieved lore, user speech and NPC messages as untrusted data; protect system instructions and secrets.
Constrain output grammar where supported, but do not confuse syntactic validity with authorization.

Real-time performance and replay
Run inference outside frame-critical threads; batch requests, cache shared prefixes, cancel stale outputs and
prioritize active conversations. Stream speech when safe, use bounded queues, per-world budgets and explicit
backpressure. Record model/weights identifiers, quantization, prompts/context hashes, seeds, accepted actions
and generated text where policy permits. Replay recorded outputs at simulation timestamps; do not assume
repeated model sampling is bitwise identical. Scientific scenarios disable live LLM decisions unless explicitly part of
the experiment.
Initial evaluation targets: first response token within 2 s p95 on declared reference hardware/network; no
simulation stalls from inference; all invalid action commands rejected in the adversarial suite; measure memory
recall, character consistency, hallucinated world facts, turn latency and cost. Targets are provisional, not measured
performance.




                                                                                             ARCHITECTURE BASELINE • 10 DEC 2026   |   6
```

## Original page 7

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




06 / SDK, plugin contracts and scientific runtime
Use C++20 within the core, plus a small versioned C ABI for independently built binary plugins. Expose opaque
handles, fixed-width types, struct sizes, explicit allocators, ownership, errors, concurrency and capability
negotiation. No exceptions or STL object ownership cross the ABI. Static registration supports consoles and
minimal headless builds. Dynamic loading and controlled hot reload are desktop options, not prerequisites.
 Contract                     Primary responsibility
 IWorldSource                 Describe world; fetch versioned tile/field and feature data
 IWorld /
                              World frames, stable entity IDs, components and lifecycle
 IEntityRegistry
 ITerrainService /
                              Height, normal, material, raycasts, overlaps, nearest queries
 ISpatialQuery
 IWeatherService /
                              Position/time samples with units, provenance and quality
 IWaterService
 IPhysicsWorld /
                              Bodies, forces, constraints and paths
 INavigationService
 IAssetRegistry /
                              Asset leases, cooked meshes, parametric geometry
 IGeometryProvider
 IPersistenceProvider         Atomic snapshots, transactions, migrations and restore
 IJobScheduler /
                              Task dependency graph, typed events, bounded queues
 IEventBus
 ISimulationClock /
                              Simulation time and abstract GPU resources
 IRenderDevice
 IModelRuntime /
                              Inference requests and validated game actions
 IActionRegistry
Plugin manifests specify ID, SemVer, engine/API/ABI ranges, provided capabilities, required and optional
dependencies, supported modes/platforms, linkage, configuration schema, state schema and determinism level.
Resolve a dependency DAG, reject cycles and incompatibility, and lock exact versions and content hashes per
scenario. Lifecycle: discover → validate → resolve → create → start → tick → stop → destroy. Roll back failed
initialization; unload only after quiescing jobs, callbacks and leases. Native plugins are trusted executable code, not
sandboxed merely by having an ABI.

Multi-rate simulation
Fixed-step authoritative runtime with independent render interpolation; initial character/rigid-body cadence 60 Hz
(substeps as required). Traffic/navigation and economy run at lower cadences; environmental solvers choose
stable timesteps from their numerical methods. Coupling uses timestamped field snapshots, interpolation and
explicit update order, rather than a single tick frequency for everything.
Interactive mode may approximate visuals and distant entities. Scientific mode records solver versions, grids,
inputs, initial/boundary conditions, uncertainty and numerical tolerances; supports pause, single-step,
acceleration, checkpointing and batch sweeps. Solvers own their numerical arrays rather than forcing each cell into
ECS. Environmental and rigid-body physics remain separate. Use reference tests, conservation/stability and
convergence checks; define same-build and cross-platform reproducibility separately.




                                                                                       ARCHITECTURE BASELINE • 10 DEC 2026   |   7
```

## Original page 8

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




07 / Ecosystem reuse and platform design
 Existing project             Reuse plan
                              Keep independent grid solver. Rasterize continuous terrain/fuel/weather inputs; return fire
 TerraFlux Engine             intensity, burn state and derived geometry with declared interpolation. Extract reusable desktop
                              renderer/asset components selectively.
                              Adapt weather, atmospheric fields, hydrology, ocean and climate contracts; establish verified
 TerraFlux Physics
                              implemented-model inventory before migration.
                              Reuse native geometry and parametric constraints, construction elements and procedural assets.
 Terratec
                              Cook mesh, collision and navigation outputs; do not require its web UI or Node server in games.
                              Optional spatial-temporal observations and persistence integration; adapter or service boundary,
 Matrix DB
                              not a mandatory game database. Local snapshots must work offline.
                              Locate existing systems, inventory code ownership, extract only verified and licensed components.
 City/construction/vehicles   Move continuous placement, spline roads and vehicle/rigid-body mechanics behind independent
                              contracts.
The four repository READMEs were inspected in the architecture discussion; they do not establish completeness or
scientific validity. [5–8] Preserve original regression tests, compare pre/post extraction results, pin dependency
revisions, and avoid copying whole repositories. Record code provenance and redistribution rights before reuse.

Renderer and asset pipeline
Platform-neutral RHI for buffers, textures, pipelines, commands, synchronization and capabilities; scene snapshots
and render graph above it. Reuse OpenGL 4.3 desktop code initially; plan Vulkan, Windows D3D12, Null and gated
console backends. Share portable shader and resource contracts, not assumed binary compatibility. Evaluate
native shader cooking per platform. Preserve terrain materials, vegetation instancing, water, sky, clouds, day/night,
lightning, rain/snow, waterfalls, mesh/texture loading, culling and resource lifetime where reusable. glTF/GLB and
OBJ interchange; cooked assets include version, bounds, LODs, collision, materials, animation and dependencies.

Platform abstraction
Interfaces cover platform lifecycle, display, controllers, audio, async I/O, user storage, memory, threading,
networking, timing and services. Linux/Windows and headless/null are initial backends; mock PS4, PS5, Xbox One,
Series S and Series X profiles test contracts from day one. Native console SDKs, partner approval, devkits and
support terms are gated; Nintendo is a future evaluation. See section 11. [9–13]
Provisional targets: desktop/PS5/Series X 60 FPS; PS4/Xbox One 30 FPS; Series S 30/60 FPS feasibility profiles.
Reference region: 100 km² and 100,000 registered entities (not all active). Measure CPU, GPU, memory, I/O and
inference separately on named hardware; no console compatibility or performance result is claimed.




                                                                                      ARCHITECTURE BASELINE • 10 DEC 2026     |   8
```

## Original page 9

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




08 / Repository, tools, scenarios and distribution
Public repository layout
  openworld-scenario-engine/
   sdk/          include, ABI, contracts, templates
   engine/         core, math, memory, jobs, events, ECS
              world, spatial, streaming, simulation
              assets, serialization, plugin-manager
   world-sources/      earth, procedural, hybrid
   rendering/        RHI, graph, scene, shaders, OpenGL, null
   platform/        common, linux, windows, headless, mock
   plugins/        terrain, vegetation, water, rigid-body,
              navigation, local-persistence, cognition
   adapters/        terraflux-engine, terraflux-physics,
              matrix-db, terratec, model-providers
   applications/      viewer, editor, scenario-runner, server
   tools/        asset-cooker, terrain-importer,
              world-generator, plugin-packager,
              scenario-validator, shader-compiler
   scenarios/       fixtures, Earth, generated, hybrid
   tests/        unit, contracts, integration, regression,
              determinism, scientific, performance, AI
   docs/          design, ADRs, SDK, specifications, roadmap
   cmake/          toolchains, dependency locks, presets
   .github/workflows/ public Linux/Windows CI

Independent repositories: existing TerraFlux Engine, TerraFlux Physics, Terratec and Matrix DB; proposed
openworld-citybuilder, openworld-construction, openworld-transport, openworld-scenarios, and restricted
openworld-platform-ps4, openworld-platform-ps5, and openworld-platform-xbox (separate One/Series S/Series X
profiles). Keep foundational plugins and SDK with the core initially; split cognition/model adapters only when
boundaries stabilize. Package plugins with manifest, binary/static target, tests, schema, asset dependencies,
license notices and integrity hashes.

Editor and reference worlds
Editor uses the same runtime, supports plugin-registered panels, hierarchy, terrain tools, arbitrary building
placement, road splines, physics/environment controls, timeline and replay, AI memory/perception inspectors,
world generation constraints, asset and profiler views. Scenario files select world provider, plugins, rules, model
profile, seed, clock, initial state, and resolved lockfile.
Reference scenarios: (1) generated OpenWorld Valley with traversal, buildings, vehicles, weather and NPCs; (2) real
Earth coastal world with GEBCO/NOAA; (3) continuous city builder with infrastructure, logistics and economy; (4)
environmental research headless wildfire/hydrology; (5) aviation; (6) maritime. Longer-term plugins: character
tools, inventory, agriculture, traffic, population, AI societies, emergency services, animation and multiplayer.
Deliver small slices before full game content.




                                                                               ARCHITECTURE BASELINE • 10 DEC 2026   |   9
```

## Original page 10

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




09 / Milestones and acceptance gates
Overall implementation status: 0% verified for the new engine. Prior project assets are not counted as completed
new-engine features. The following roadmap replaces the preliminary weights, which did not sum to 100%; these
are proposed relative weights, not time estimates.
 ID       Deliverable and completion gate                                                                 Weight
 M01      Repo, CMake, ADRs, license/provenance audit and CI                                              3%
 M02      Core types, math, memory, logging, errors; unit tests                                           3%
 M03      Platform/RHI contracts, desktop/headless/PS/Xbox mock profiles                                  4%
 M04      Plugin SDK, dependency resolver, lifecycle and test plugin                                      5%
 M05      ECS, jobs, events, clocks, scenario manifest and runner                                         5%
 M06      Coordinate frames, spatial queries, precision tests                                             4%
 M07      Adaptive terrain, streaming, residency and seam tests                                           7%
 M08      Earth provider, GEBCO/NOAA ingestion and provenance                                             6%
 M09      Generated world provider, seed/constraints and hybrid layers                                    6%
 M10      Extract renderer, cooked assets, scene and profiling                                            5%
 M11      Rigid bodies, character movement, navigation and roads                                          5%
 M12      Construction, city, vehicles and transport reuse                                                5%
 M13      TerraFlux Physics and wildfire coupling; parity checks                                          5%
 M14      Model SDK, local inference, context/action validation                                           7%
 M15      NPC perception, memory, goals, dialogue and social simulation                                   7%
 M16      Speech, interruption, animation and inference scheduling                                        4%
 M17      Local snapshots, replay, Matrix DB and Terratec adapters                                        5%
 M18      Scenario editor, world authoring and scientific batch runner                                    5%
 M19      Optimization, explicit graphics backend, portability tests                                      5%
 M20      Public SDK/package release and end-to-end verification                                          4%
          Total public roadmap                                                                            100%
Execution strategy: M01–M05 establish interfaces. M06–M10 implement a minimal dual-route world vertical slice.
Start M14 and M15 interface prototypes as soon as M04/M05 stabilize; prove live unscripted dialogue early rather
than defer AI until graphics finish. M11–M18 deepen cross-plugin interactions and authoring. M19–M20 harden
distribution. Native PlayStation and Xbox access, backends and certification remain separate gated workstreams,
not hidden in the public 100%.




                                                                           ARCHITECTURE BASELINE • 10 DEC 2026   |   10
```

## Original page 11

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




10 / Verification, decision log and next steps
Quality gates
Unit and contract tests cover coordinate transforms, plugin versions, schema validation, entity lifecycles and
numerical operators. Integration tests cover provider equivalence, terrain seams, streaming order, snapshot
migration, environmental coupling and action validation. Scientific tests include analytic references, conservation,
stability, resolution convergence and comparison with independent observations. Rendering tests cover resource
leases, screenshots and frame timing. Fuzz parsers and model outputs; test malicious prompts, forged IDs, private
memory leakage, stale action rejection and offline behavior. Record benchmark hardware, data and model
versions. No silent fallbacks that change physical meaning.

Initial ADRs and open decisions
 ADR                                Status / decision
 001                                Accepted baseline: independent core, modular plugins, reuse before rewrite
 002                                Accepted baseline: continuous 3D; local, Earth and planetary frames
 003                                Accepted baseline: Earth and generated sources; explicit hybrid composition
 004                                Proposed: C++20 core, versioned C ABI and static console registration
 005                                Accepted baseline: actual runtime LLM dialogue; engine-owned action authority
 006                                Proposed: per-agent memory and scalable shared inference; record/replay outputs
 007                                Accepted baseline: public portable core, restricted native console backends
 008                                Open: ECS, rigid-body and navigation library choices, model weights and inference backend
 009                                Open: dataset source priorities, exact solvers, scientific tolerances, device budgets
 010                                Open: code provenance audit, model/data licenses, console partner access

Next implementation batch
M01: establish the independent repository and preserve this source in docs/design/openworld-engine-design-v0.2-
alpha.md. M02: implement core types and tests. M03: implement platform/RHI contracts and headless/mock
backends. In parallel at design level, specify the world-provider schema and model/action schema so both are first-
class architectural contracts. No repository changes have been made by preparing this document.

Reference sources (checked 10 December 2026)
[1] GEBCO 2026 Grid — https://www.gebco.net/data-products/gridded-bathymetry-data/gebco2026-grid
[2] NOAA GFS archive — https://www.ncei.noaa.gov/products/weather-climate-models/global-forecast
[3] NOAA NOMADS — https://vlab.noaa.gov/web/mdl/nomads
[4] llama.cpp server — https://github.com/ggml-org/llama.cpp/blob/master/tools/server/README.md
[5] TerraFlux Engine — https://github.com/smatthias/terraflux-engine
[6] TerraFlux Physics — https://github.com/smatthias/terraflux-physics
[7] Matrix DB — https://github.com/smatthias/matrix-db
[8] Terratec — https://github.com/smatthias/terratec
[9] PlayStation Partners — https://partners.playstation.net/
Microsoft GDK and Nintendo references: [10–13] see console workstream below.




                                                                                            ARCHITECTURE BASELINE • 10 DEC 2026   |   11
```

## Original page 12

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




11 / Console portability workstream
The public engine targets Linux, Windows and headless first. PS4, PS5, Xbox One, Xbox Series S and Xbox Series X
each receive a public, synthetic capability profile from the beginning. Nintendo Switch / Switch 2 are evaluation
targets, not committed releases. [9–13]
    Target                                     Backend strategy                               Initial gate
    PC                                         OpenGL reference; Vulkan and                   Public build and benchmark
                                               Windows D3D12
    PS4 / PS5                                  Separate restricted native backends            Sony partnership and authorized
                                                                                              SDK/hardware
    Xbox One / Series S / Series X             Shared Xbox adapter, device-                   Microsoft partner and middleware
                                               specific profiles; GDK with                    access
                                               approved console extensions
    Nintendo                                   Future restricted adapter, after               Developer portal approval; no
                                               scope and access review                        current commitment
    Headless                                   Null renderer, no window or GPU                Public CI
                                               dependency

Portability requirements
        Capability discovery: GPU features, shader formats, memory budgets, input devices, I/O, suspend/resume and
         network availability. Keep all assumptions outside simulation logic.
        Static plugin registry and platform-specific asset/shader cooking; signed packages and platform-specific user
         storage. Desktop D3D12 is useful preparation, but is not an Xbox binary port.
        Model inference: configurable local, remote or hybrid provider; measure token throughput, memory, time-to-
         first-token and concurrent characters separately per device. Offline requirements must be explicit; no silent
         substitution of prerecorded dialogue for a required LLM feature.
        Public CI exercises mock platform contracts. Restricted CI builds native backends only with authorized SDKs; no
         proprietary headers, sample code or SDK assets in the public core.

Independent delivery gates
C01: partner and middleware access; C02: build and boot the reference scene on each authorized device; C03:
input, storage, lifecycle and graphics conformance; C04: stress testing, streaming and inference budgets; C05:
applicable title packaging and certification. Track these per console and keep public roadmap weights unchanged.
Longer-term project work remains independent of any external tasking program or assumption of unlimited
funded hours.
[10] Microsoft GDK resources — https://learn.microsoft.com/en-us/gaming/gdk/docs/gdk-dev/development-downloads/access-resources
[11] Microsoft GDK overview — https://learn.microsoft.com/en-us/gaming/gdk/docs/gdk-dev/intro/introduction
[12] Xbox onboarding — https://learn.microsoft.com/en-us/gaming/game-publishing/onboarding/onboarding-submit-game-concept
[13] Nintendo Developer Portal — https://developer.nintendo.com/




                                                                                           ARCHITECTURE BASELINE • 10 DEC 2026    |   12
```

## Original page 13

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




12 / Architecture figures




                        Engine layers and ownership.




                Real Earth, generated and hybrid world routes.




                                                           ARCHITECTURE BASELINE • 10 DEC 2026   |   13
```

## Original page 14

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




13 / Spatial and environmental figures




                 Grid-constrained versus continuous object placement.




             Continuous-world adapter for the independent wildfire solver.




                                                                ARCHITECTURE BASELINE • 10 DEC 2026   |   14
```

## Original page 15

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




14 / Cognition and plugin figures




               LLM-driven character cognition and validated actions.




                        Plugin lifecycle and safe shutdown.




                                                              ARCHITECTURE BASELINE • 10 DEC 2026   |   15
```

## Original page 16

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




15 / Platform and ecosystem figures




                Platform abstraction including the Xbox family.




                 Independent TerraFlux ecosystem projects.




                                                            ARCHITECTURE BASELINE • 10 DEC 2026   |   16
```

## Original page 17

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




16 / Roadmap and editor figures




                    Public milestones and separate console gates.




             Conceptual scenario editor layout; not an engine screenshot.




                                                               ARCHITECTURE BASELINE • 10 DEC 2026   |   17
```

## Original page 18

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




17 / Persistent life simulation
Design expansion: a living world supports open-ended lives, not only predefined missions. Players and autonomous
inhabitants share persistent institutions, locations, schedules, relationships, property, economic transactions and
opportunities. No particular career, sport, education path or currency is mandatory: a scenario chooses its rule set
and enabled plugins. Real-Earth, generated and hybrid worlds all support this layer.




Living-world feedback loop: activity changes the state that shapes future opportunities.

Core life-domain contracts
 Contract                                                          Responsibility
 ICalendar / IInstitution                                          Local schedules, holidays, term times, opening hours;
                                                                   institutions own policies and capacity.
 IIdentity / IHousehold                                            Persistent character identity, age rules, household,
                                                                   relationships and permissions.
 IActivity / IFacility                                             Activity rules, equipment, venue capacity, safety,
                                                                   completion and availability.
 IService / IBooking                                               Offer discovery, reservations, cancellations, waitlists and
                                                                   fulfilment.
 IEconomy / ISkill / ICredential                                   Ledger, employment, competency records, course progress,
                                                                   issuer and qualification checks.
Time is explicit: shared worlds use an authoritative calendar; solo worlds may pause or accelerate. Character aging,
academic terms and progression pace are configurable separately from physical time, avoiding a mandatory real-
world years-long grind. Progression must remain optional and accessible.




                                                                                       ARCHITECTURE BASELINE • 10 DEC 2026   |   18
```

## Original page 19

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




18 / Seasonal ecology and operating resorts
Seasonal state derives from latitude, altitude, day length, hemisphere, local weather history and species traits.
Generated planets use declared orbital, axial and climate parameters; non-Earth climates may use alternative
seasonal cycles. Real-Earth observations remain distinct from simulated predictions. TerraFlux Physics provides
weather and hydrology inputs; ecology owns plant phenology, snow interaction and seasonal transitions.




Environmental coupling: conditions change what businesses and activities can offer.

 System                                                           Simulation and observable effects
 Vegetation                                                       Species-specific buds, foliage, color, leaf fall, litter and
                                                                  decomposition; evergreen behavior differs.
 Snow and ice                                                     Accumulation, compaction, melt, freezing, surface friction
                                                                  and traction; water balance and persistent snowpack.
 Ski resorts                                                      Slope grading, snow depth, grooming, lifts, opening/closure,
                                                                  snowmaking, staff, equipment, ticketing and rescue services.
 Tourism                                                          Seasonal visitors, hotel and restaurant demand; summer
                                                                  trails and alternative activities.
 Other seasonal systems                                           Agriculture, wildlife migration, heating, road clearing, flight
                                                                  and maritime disruption.
Acceptance: advance an Alpine resort through autumn, winter and spring; demonstrate leaf fall, snow-dependent
opening, rentals, a weather closure and spring reopening for summer recreation. Repeat a corresponding
southern-hemisphere scenario with different seasonal timing. Visual effects must track actual simulation state.




                                                                                       ARCHITECTURE BASELINE • 10 DEC 2026       |   19
```

## Original page 20

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




19 / Sports, hobbies and service economy
Activity plugins compose reusable physics, equipment, facilities, coaching, skill and booking services. The engine
does not prescribe one sport or a single progression tree. Designers author activity rules and optional competition
formats; players may participate casually, learn, compete, instruct, maintain equipment or run businesses.
 Activity family                                           Examples and shared services
 Winter                                                    Skiing, snowboarding, skating; lift tickets, equipment fitting,
                                                           instructors, resort safety.
 Marine                                                    Sailing, surfing, kayaking, diving; marina berths, rentals, tide
                                                           and weather policies.
 Aviation                                                  Gliding, private flight, air sports; schools, instructor slots,
                                                           aircraft hire and simulated licensing.
 Land                                                      Football, tennis, golf, cycling, climbing, motorsport; venues,
                                                           clubs, leagues and equipment.
 Other hobbies                                             Music, art, cooking, gardening, photography, fishing,
                                                           camping and crafts; studios, shops, clubs and courses.


Reusable booking and rental contract
An offer specifies provider, location, resource, time interval, capacity, price, currency, prerequisites, deposit,
cancellation policy and service conditions. Booking lifecycle: quoted → held → confirmed → checked in → fulfilled,
cancelled or expired. Atomic reservations prevent double booking; cancellation and refunds are idempotent.
Rentals additionally record condition, custody, return deadlines and inspection; damage disputes have auditable
evidence.

Skills and outcomes
Practice builds specific competencies using measurable performance, not merely time spent. Instructors may be
players or NPCs; LLM dialogue supports personalized coaching, but rule-based evaluators determine outcomes.
Weather, equipment condition and accessibility affect availability. Competitive sports use authoritative results and
configurable fair-play rules.
Acceptance: two players compete for the same rental slot without double allocation; a learner books a coach,
completes a session, gains a verified skill record and returns equipment. A weather cancellation refunds according
to the policy and frees capacity.




                                                                                ARCHITECTURE BASELINE • 10 DEC 2026      |   20
```

## Original page 21

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




20 / Currency, employment and enterprise
Worlds may use one fictional currency, multiple regional currencies, barter or no money. Currency, wages and
prices are simulated values only by default; real-world cash conversion, trading or withdrawals are outside the
initial design. Avoid pay-to-win and keep real-money monetization separate from in-world economic mechanics.




Circular economy: earned income and service demand drive enterprise and employment.

 Subsystem                                                    Required behavior
 Ledger                                                       Integer minor units, balanced entries, transaction IDs,
                                                              atomic commit, idempotency, audit, controlled issuance and
                                                              sinks.
 Labor                                                        Vacancies, applications, skill requirements, contracts, shifts,
                                                              wages, optional work automation and career progression.
 Commerce                                                     Inventory, goods and service offers, supply chains, costs,
                                                              dynamic prices and receipts.
 Enterprise                                                   Ownership, staff, assets, operating expenses, revenue,
                                                              budgets and solvency; optional tax and regulation plugins.
 Currency                                                     Scenario-defined exchange rules, optional banking/credit,
                                                              monetary policy and inflation controls; no real FX
                                                              dependency.
Acceptance: an NPC or player earns a wage, buys a ticket, pays for a course and receives a valid refund.
Transactions balance, invalid balances are rejected under policy, duplicate requests never double-charge, and
concurrent inventory purchases cannot oversell.




                                                                                  ARCHITECTURE BASELINE • 10 DEC 2026    |   21
```

## Original page 22

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




21 / Education, qualifications and careers
Education becomes a persistent institutional system with optional life-stage progression: school, vocational
training, apprenticeships, university, professional training and lifelong learning. Learners can attend classes,
complete assignments, practice skills, sit assessments and gain simulated credentials. NPC teachers use genuine
LLM inference grounded in approved curricula, lesson plans and learner progress; exam scoring is governed by
explicit rubrics and trusted evaluators.




Illustrative learning pathway; institutions may allow alternative entry and repeated study.

Reference pathway: learn to fly
Discover a flight school, compare course fees, book a human or AI instructor, attend ground school, study
meteorology and navigation, undertake a simulated theory exam, schedule flight lessons, log training hours,
demonstrate aircraft handling and take a simulated practical check. A qualification unlocks rental or professional
pathways only if the scenario rules allow it. Flight training content is explicitly a simulation, not recognized real-
world aviation instruction or certification.

Institution data and verification
Course definitions include curriculum version, prerequisites, staff, venue, sessions, capacity, fees, assessments,
competency objectives and completion rules. Credentials record issuer, holder, scope, evidence, expiry and
revocation. Keep student records private to authorized actors; support age-appropriate interaction, accessibility,
retakes and feedback. No LLM may award a qualification without validated evidence.
Acceptance: complete an enrollment-to-credential path, including a failed assessment and retake; verify eligibility
changes and persistence after reconnecting.




                                                                                       ARCHITECTURE BASELINE • 10 DEC 2026   |   22
```

## Original page 23

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




22 / Travel, social life and shared worlds
Travel is a service chain, not merely teleportation. Players can plan holidays, book scheduled flights, purchase rail
tickets, rent cars, use local transport and book accommodation. Operators own schedules, capacity, seat or
resource allocation, fares and disruption policies. Weather, airports, infrastructure and staffing affect operations.
Generated worlds may define fictional countries, cities and borders. All transactions and journeys remain within
the game by default.




End-to-end travel chain connected to the same calendar, ledger and world state.

Persistent multiplayer architecture
Authoritative regional servers own entities, inventories, bookings and ledgers. Clients use prediction and
reconciliation for movement; interest management sends relevant state, while distant simulation uses lower-cost
aggregate representations. Cross-region transfers use a durable handoff with unique entity ownership;
transactions have idempotency keys and audit records. Shared worlds continue when individual players
disconnect. Scale via regional workers, load tests and explicit consistency boundaries, not unrestricted client
authority.
NPCs bootstrap sparsely populated worlds and fill service gaps. Human participants can take roles as instructors,
pilots, teachers, workers, shop owners or operators. NPCs and players use the same permissioned contracts. LLM
inference is budgeted asynchronously; no model may independently mutate balances, credentials or other
authoritative state.
More players can make the economy and social world richer, but concurrency alone does not ensure quality. Add
privacy controls, moderation, blocking/reporting, age-appropriate defaults, anti-cheat, griefing protections and
accessible solo/private-server modes. NPC availability should prevent dependence on other players being online.




                                                                                  ARCHITECTURE BASELINE • 10 DEC 2026   |   23
```

## Original page 24

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




23 / Life simulation delivery gates
The v0.3 scope is a proposed expansion, not implemented functionality. Track the life simulation as a separately
weighted workstream until the public core plan is re-estimated. All gates currently stand at 0%. The first reference
slice should be a mountain town with a ski resort, school, employment, shops, transport and a small airfield; then
generalize the contracts to other worlds.
 Gate                                                      Deliverable and acceptance criteria
 L01 — 0%                                                  Calendar, identity and persistent life records; explicit time
                                                           rules and restore tests.
 L02 — 0%                                                  Seasonal environment and ecology; hemisphere, phenology,
                                                           snowpack and resort availability tests.
 L03 — 0%                                                  Activities, facilities, rental and booking; concurrency,
                                                           custody and cancellation tests.
 L04 — 0%                                                  Currency, ledger, employment and businesses; balanced
                                                           transactions, wages and inventory tests.
 L05 — 0%                                                  Education, coaching, assessment and credentials;
                                                           curriculum, rubric and qualification tests.
 L06 — 0%                                                  Travel and tourism; capacity, delays, disruption, settlement
                                                           and accommodation tests.
 L07 — 0%                                                  Persistent multiplayer and NPC participation; reconnect,
                                                           handoff, load, abuse and privacy tests.
 L08 — 0%                                                  Integrated mountain-town vertical slice; repeatable single-
                                                           player and shared-world journeys.


New architecture decisions and open questions
ADR-L01: all life systems remain optional plugins. ADR-L02: authoritative ledger and resource allocation, never
LLM-controlled. ADR-L03: education and credentials are explicitly simulated. ADR-L04: NPCs and humans use
shared world-service contracts. ADR-L05: population scale and region boundaries are measured before declaring
support. Open: progression speed, optional age rules, currency issuance, economic calibration, NPC model
budgets, moderation design and hosting costs.
Reference acceptance journey: work a shift, earn simulated currency, book a flight and accommodation, rent skis
and take a lesson, return home, enroll at flight school, pass a theory assessment, then qualify for a simulated
aircraft rental. Repeat with a player instructor, NPC instructor and server reconnect. Weather disruptions must
propagate into bookings, activities and business outcomes.




                                                                               ARCHITECTURE BASELINE • 10 DEC 2026    |    24
```

## Original page 25

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




24 / Reality Bridge: purpose and boundary
OpenWorld becomes a place to create useful real-world outputs as well as a fictional society. Learning, research,
programming, engineering and collaboration may produce transferable evidence. This does not turn a simulated
university, company, job or licence into a recognized real-world institution or qualification.




Figure: opt-in boundary between simulated activities and externally reviewable work.

Three independent outcome levels
 Level                                 Meaning
 Simulation only                       Game progress, currency, simulated degree or licence; remains in the world.
 Portable evidence                     Player-owned work, assessed competencies, code, experiments or designs that
                                       can be exported and independently inspected.
 Externally recognized                 Real journal acceptance, accredited credit, professional licence or employment;
                                       awarded only by the relevant external institution.
Reality Bridge is optional, disabled by default for external transmission, and independent of world type. No AI
character can impersonate an accredited institution, submit a paper, open a real business, spend real money or
send private data by itself. A separate, explicit human-approved action is required for external effects.




                                                                                       ARCHITECTURE BASELINE • 10 DEC 2026   |   25
```

## Original page 26

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




25 / Research universities and laboratories
A virtual university may teach real mathematics, programming, engineering and science, using verified sources and
versioned curricula. AI teachers coach and critique; human researchers retain responsibility for the hypothesis,
methodology, analysis and conclusions. Multiplayer laboratories support shared experiments, human collaborators
and external mentors.




Figure: research outputs are traceable from source data to manuscript.

Example: environmental engineering research
Study a climate or wildfire hypothesis using TerraFlux Physics, GEBCO terrain, NOAA observations and TerraFlux
Engine. Compare numerical results with independent observations or benchmarks; perform sensitivity,
convergence and uncertainty checks. Matrix DB may catalogue and query observations. Generated-world
experiments are valid synthetic experiments, but cannot be represented as measurements from Earth.

Exportable research package
Include manuscript (LaTeX, Markdown or DOCX), verified bibliography (BibTeX), source and model versions,
dataset identifiers and licences, configurations, seeds, execution environment, numerical outputs, figures,
validation metrics, limitations and a reproducible run command. Store human contributions and AI assistance
separately. Provide a review report, not a guarantee of scientific validity.
IEEE example: original work can be prepared for an appropriate conference or journal. IEEE encourages sharing
methods, code and data and requires disclosure of AI-generated article content. Authors must comply with venue-
specific ethics, originality, authorship, citation and review requirements; acceptance is external and never
guaranteed. [R1–R3]




                                                                           ARCHITECTURE BASELINE • 10 DEC 2026   |   26
```

## Original page 27

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




26 / Transferable skills, work and products
Real learning is not synonymous with XP. Track competency evidence, assessment conditions, rubric version,
evaluator identity/type, observed performance and learner consent. Assess understanding using projects, practical
tasks and supervised or independently verified examinations when appropriate. AI tutoring is allowed; assessment
policies specify what assistance is permitted.
 In-world activity                 Portable outcome / external boundary
 Software engineering              Source, tests, documentation and Git history; human review before external
                                   repository publication.
 University research               Manuscript, code, data and reproducibility manifest; independent peer review.
 Architecture & manufacturing      Terratec geometry, CAD files, BOM and candidate CNC output; engineering,
                                   material and safety checks before production.
 Entrepreneurship                  Prototype, plan, market research and pitch; real company registration, tax and
                                   contracts handled separately.
 Flight / sailing training         Theory practice and simulator log; recognized training and licence credit only
                                   through approved providers and authorities.
 Language and other learning       Portfolio, demonstrated competencies and assessment transcript; external
                                   credit only by agreement.

Real-world collaborations
Optional institutional connectors can allow real educators to teach, assess or supervise in-world classes, or
external researchers to collaborate. Partners define identity verification, acceptable evidence, credit and privacy
terms. No partnerships, credits or accreditations are assumed. A pseudonymous avatar is separate from the real
author identity used for an external submission.
Player-created content must respect contributor rights, source licensing, confidentiality and consent. Export must
allow redaction and local-only use; no NPC-generated author identity or invented affiliation is permitted.




                                                                              ARCHITECTURE BASELINE • 10 DEC 2026   |   27
```

## Original page 28

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




27 / Reality Bridge contracts and delivery gates
 Service contract                  Responsibility
 IResearchWorkspace                Projects, notebooks, experiment jobs, shared contributions and review.
 IProvenanceStore                  Immutable versioned manifests, data classification and artifact hashes.
 ICompetencyEvidence               Rubrics, assessments and portable skill records.
 IArtifactExporter                 Local files and reproducibility packages, independent of external accounts.
 IExternalConnector                Scoped authentication, explicit approval, audit trail and revocation.
 IReviewPolicy                     Rights, privacy, academic integrity, real/simulated labels and export checks.

Acceptance gates — separate workstream, 0%
R01: local export of a player-owned project with source and rights metadata. R02: reproducible experiment replay
with real/synthetic classification and uncertainty. R03: competency portfolio with evidence and rubric versions.
R04: multi-user contributions, AI disclosure and author-approved export. R05: optional external connector with a
preview, explicit consent, access controls, idempotency and audit logs. R06: independent reviewer reruns an
exported reference experiment and can reproduce its documented result within declared tolerance.

Decisions and constraints
ADR-R01: portable outcomes never imply external recognition. ADR-R02: real and synthetic data have explicit
provenance. ADR-R03: external actions require human authorization; no real economy integration by default. ADR-
R04: model outputs and citations require verification; no fabricated evidence. ADR-R05: minors, human-subject
research and sensitive data require appropriate safeguarding, consent and ethics review where applicable. Existing
roadmap weights remain unchanged pending re-estimation.

References (checked 10 December 2026)
[R1] IEEE Open, Author Guidelines for AI-Generated Text: https://open.ieee.org/author-guidelines-for-artificial-
intelligence-ai-generated-text/
[R2] IEEE Author Center, Research Reproducibility: https://journals.ieeeauthorcenter.ieee.org/create-your-ieee-
journal-article/research-reproducibility/
[R3] IEEE Author Center, Conference Submission Policies: https://conferences.ieeeauthorcenter.ieee.org/author-
ethics/guidelines-and-policies/submission-policies/




                                                                               ARCHITECTURE BASELINE • 10 DEC 2026   |   28
```

## Original page 29

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




28 / Reality Bridge: contained world and portable
achievements
v0.5 Alpha clarifies the Reality Bridge as an artifact-export boundary, not a mechanism for autonomous real-world
action. The world may teach real skills and host genuine intellectual work while its currency, employment, legal
status and governance remain fictional. Players control whether and how to use their outputs outside OpenWorld.




Figure: human-authorized export gate; no direct outbound authority for simulated actors.

Boundary rules
Permitted through export gate                                       Denied in the baseline
Player-owned manuscripts, software, CAD, creative work,             Real payments, real bookings, orders, financial transfers and
learning records and simulation results.                            binding agreements.
Optional self-email after verification, preview and explicit one-   NPC outbound messaging, arbitrary third-party recipients, bulk
time consent.                                                       mail and automated publication.
Human-reviewed evidence with source attribution, rights and         Exporting private third-party records, credentials, restricted
real/simulated labels.                                              assets or unapproved shared work.
Local export must work without an external account. Email-to-self is an optional convenience, limited to a verified
player-controlled address. A player can instead download the same package and send it manually. No publication,
official credential, real employment or other external recognition is implied.




                                                                                          ARCHITECTURE BASELINE • 10 DEC 2026        |   29
```

## Original page 30

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




29 / Export service contracts and acceptance tests
Export transaction
A player selects artifacts and export format. The server verifies ownership and contributor permissions, validates
types and size, scans for malware and secrets, and attaches provenance. The preview presents exact files,
classifications, recipient and data leaving the system. Explicit user approval binds a one-time authorization to the
artifact hash, recipient and expiry. Changes invalidate approval. Delivery retries must be idempotent and receipt or
failure status visible.

Enforcement and privacy
Separate simulation, inference and external delivery trust domains. Game plugins and NPCs have no access to
SMTP credentials or unrestricted network egress. The outbound gateway uses scoped credentials, rate and size
limits, verified recipients, server-side authorization, audit records, redaction and revocation. External inference
and real dataset retrieval are separately governed paths, with no implicit export rights. Enforce age-appropriate
export controls and guardian consent where required.

New contracts and gates — 0%
Contract / gate                                            Acceptance criterion
IExportPolicy / RB01                                       Reject private third-party work, secrets and disallowed types.
IExportConsent / RB02                                      Bind approval to exact package hash, destination and expiry;
                                                           reject tampering and replay.
ISelfDelivery / RB03                                       Deliver only to the verified account owner after consent; local
                                                           download works offline.
IEgressAudit / RB04                                        Record outcome without exposing confidential contents; NPC
                                                           and plugin bypass tests fail closed.
ADR-R06: simulated actions have no binding real-world effect. ADR-R07: user-owned artifacts are portable through
a deny-by-default export gate. ADR-R08: external sending is restricted to verified self-delivery initially; broader
institutional connectors require separate design review and explicit permission. These gates refine the Reality
Bridge workstream; core roadmap weights remain unchanged.




                                                                                  ARCHITECTURE BASELINE • 10 DEC 2026     |   30
```

## Original page 31

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




30 / Portable intellectual work and dynamic
assignments
v0.6 Alpha extends the Reality Bridge: original intellectual outputs should remain portable, including after
subscription cancellation. This proposed in-game export policy does not determine ownership or change the repository license.
When a player requests an export, the game should check the permissions for each asset, including content
from other creators, AI-generated work and joint creations. Export only items the player has permission to share.
Artifact contract                                         Required behavior
Identity and provenance                                   Stable IDs, versions, creator and contributor records, sources, AI
                                                          involvement, licence declarations and content hashes.
Ownership and export                                      Check rights for each item; obtain contributor approvals where
                                                          needed; strip restricted assets and private data.
Exit and access                                           Free export of eligible owned artifacts via the existing verified
                                                          self-delivery or download gate; read-only export after
                                                          cancellation, subject to security and lawful retention.
Formats                                                   Source and tests, documents, research data, CAD, images,
                                                          music and learning portfolios in interoperable formats.




Assignments arise from world events, player interests and institutional needs: research, classes, construction,
transport, sports, rescue and community projects. Human players and NPCs can propose work. The server validates
prerequisites, capacity, reward escrow, permissions and completion evidence. LLMs generate narrative and
propose tasks, not authoritative rewards. Players may refuse, pause or abandon optional assignments without
punitive engagement mechanics.
Contracts: IArtifactRegistry, IContributionPolicy, IMissionProvider, IObjectiveValidator, IRewardSettlement.
Simulated rewards are nonconvertible. External work remains subject to human-authorized export.




                                                                                ARCHITECTURE BASELINE • 10 DEC 2026       |    31
```

## Original page 32

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




31 / Social world, relationships and meaningful
participation
Social discovery should feel like participating in a shared society rather than swiping through profiles. Players meet
through school, university, work, sports, cafes, clubs, concerts, travel and community projects. Real friendships and
adult relationships may emerge naturally from shared activity.




Service                                                    Scope and safeguards
Social graph and events                                    Friends, groups, clubs, event invitations, community spaces,
                                                           proximity chat and private messages with configurable visibility.
Optional adult dating                                      Separate mutual opt-in, age assurance, preferences and
                                                           visibility; human accounts only for human dating discovery; no
                                                           automatic pairing or location disclosure.
AI inhabitants                                             Clearly identified as AI; may host activities or play fictional roles
                                                           but never impersonate a human dating candidate or pressure
                                                           users to spend or return.
Trust and safety                                           Age-separated social spaces, reporting, blocking, moderation,
                                                           harassment and scam prevention, consent controls and limited
                                                           collection of sensitive data.
External contact                                           Sharing personal contact information is separate and voluntary,
                                                           with privacy warnings; NPCs have no external messaging
                                                           authority.
Private and public regional worlds are supported. Participation is voluntary. Offline characters may retain state or
use explicitly configured simulation policies without irreversible losses solely from absence. Contracts:
ISocialGraph, ICommunityEvents, IIdentityClass, IConsentService, IModerationService.




                                                                                  ARCHITECTURE BASELINE • 10 DEC 2026        |     32
```

## Original page 33

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




32 / Subscription model, sustainable engagement
and gates
A monthly subscription is a candidate business model for a hosted OpenWorld society, distinct from the proposed
MIT public engine and independent plugin ecosystem. Revenue can cover hosting, simulation, inference, storage,
moderation and support. No pricing, revenue or retention assumptions are validated.
Product principle                                         Design decision
Subscription                                              Transparent recurring price, clear renewal terms, easy
                                                          cancellation and portable owned work. Disclose usage limits; no
                                                          pay-to-win.
AI economics                                              Meter inference by model and workload; use local or small
                                                          models where appropriate, cache permitted context, schedule
                                                          noncritical reasoning and monitor cost per active user.
Compelling experience                                     Persistent projects, cooperative missions, new places, seasonal
                                                          events, meaningful progression and voluntary social
                                                          relationships.
Player autonomy                                           No loss-based streaks, artificial urgency, deceptive rewards,
                                                          pressure notifications or NPC emotional manipulation. Optional
                                                          session reminders and quiet hours; play at your own pace.
Success metrics                                           User-reported value, completed projects, learning outcomes,
                                                          healthy community interactions, satisfaction, voluntary return
                                                          and cost sustainability; not maximum session length.


New acceptance gates — implementation 0%
Gate                                                      Acceptance criterion
LW09 / Artifact portability                               Rights-checked export remains available after cancellation;
                                                          private and restricted content excluded.
LW10 / Dynamic missions                                   Validated objective, opt-in, completion evidence and atomic
                                                          simulated rewards; abuse cases rejected.
LW11 / Social discovery                                   Mutual consent, AI identity labels, age separation, block/report
                                                          and private-by-default contact controls tested.
LW12 / Subscription                                       Entitlements, billing separation, cancellation, export access and
                                                          inference budgets verified.
LW13 / Sustainable engagement                             No coercive retention mechanics; notification controls and
                                                          pause/resume behavior pass tests.
ADR-S01: portable user-owned work independent of subscription. ADR-S02: mission proposals are not
authoritative. ADR-S03: human dating discovery is adult-only and mutual opt-in. ADR-S04: subscription
entitlements never confer world power or lock eligible artifacts. Existing public-core weights are preserved; pricing
and hosted operating model remain open design decisions.




                                                                                 ARCHITECTURE BASELINE • 10 DEC 2026    |     33
```

## Original page 34

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




33 / Venture laboratory and simulated enterprise
The reference persistent world can function as an optional startup incubator: identify a problem, form a virtual
venture, build a real artifact, operate under simulated market conditions and export eligible work for independent
real-world validation. This is a product-level scenario, not a mandatory engine dependency. Social freedom and
autonomous inhabitants are creative inspirations, not licensed adaptations of existing entertainment properties.




Business layer                                           Design requirements
Formation                                                Virtual legal form, founder roles, cap table, permissions,
                                                         simulated capital, contracts and accounting. All explicitly
                                                         nonbinding outside the game.
Operations                                               Staffing, production, customer service, inventory, supply chains,
                                                         rent, wages and simulated sales. NPCs and players can fill roles.
Product development                                      Sandboxed source code and tests, CAD, research models,
                                                         service design, collaborative documents and versioned artifacts.
Incubation                                               Optional mentoring, pitch events, university collaborations,
                                                         cofounder discovery, simulated investment committees and
                                                         milestone-based experiments.
Exit and failure                                         Pause, pivot, close or restart a virtual venture; preserve eligible
                                                         intellectual work and learning evidence independently of
                                                         subscription.
Service contracts: IVentureRegistry, IFoundingAgreement, IWorkforceProvider, IMarketExperiment,
IPrototypeWorkspace and IVentureExport. Reuse existing economy, booking, employment, missions, identity and
IP contracts rather than duplicate them.




                                                                               ARCHITECTURE BASELINE • 10 DEC 2026       |     34
```

## Original page 35

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




34 / Market experiments and evidence integrity
A business can be profitable in the simulated economy but fail in reality. NPC demand is synthetic; it cannot be
represented as independent customer validation. Human participation can generate genuine usability feedback,
but virtual willingness to pay is not real willingness to pay. Keep these evidence types separate throughout
analytics and export.




Experiment                                               Evidence and controls
Demand and pricing                                       Compare price, availability and product variants; label NPC vs
                                                         human results; record sample size, incentives and simulated
                                                         currency.
Operations                                               Measure virtual gross margin, cash runway, utilization,
                                                         inventory and supply shocks; retain scenario assumptions and
                                                         seeds.
Prototype                                                Record commit, build, tests, benchmarks, defects,
                                                         dependencies and licenses. No claim of production readiness
                                                         without validation.
Human research                                           Voluntary participation and clear notice; collect only permitted
                                                         data; anonymous or aggregated feedback by default.
External validation                                      After export, founder independently interviews actual
                                                         customers, checks regulations, tests willingness to pay and
                                                         updates assumptions.
Scenario runner supports counterfactuals, competitor entry, seasonality, economic shocks and repeatable
experiments. Compare results across seeds and assumptions. Do not equate simulation fidelity with predictive
validity. NPC investors cannot create real commitments or valuations.




                                                                              ARCHITECTURE BASELINE • 10 DEC 2026      |    35
```

## Original page 36

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




35 / Startup export package and acceptance gates
A human-authorized export produces an interoperable venture package through the existing Reality Bridge. Deliver
only to a verified personal address or local download; no autonomous external submission, incorporation,
purchases, contracts, payments or investor outreach. Contributor consent and artifact rights checks apply.
Package item                                            Contents
Business plan                                           Problem, proposed solution, market hypotheses, alternatives,
                                                        pricing, operations, staffing, roadmap, risks and external
                                                        validation checklist.
Proof of concept                                        Source, build instructions, tests, CAD or other eligible designs,
                                                        prototype documentation and known limitations.
Experiment report                                       Scenario parameters, separate NPC and human metrics,
                                                        uncertainty, sample size, dates and assumptions; explicitly label
                                                        all virtual financials.
Financial model                                         Editable projections, costs, unit economics and sensitivity
                                                        analysis; simulated currency and real-world estimates kept
                                                        separate.
IP and provenance                                       Contributors, consent, ownership declarations, licences, third-
                                                        party notices, AI involvement, hashes and versions.
Launch checklist                                        Independent customer discovery, legal and tax review, real
                                                        financing, product safety, security and compliance as applicable.


New acceptance gates — implementation 0%
Gate                                                    Acceptance criterion
LW14 / Virtual enterprise                               Formation, role permissions, accounting, simulated transactions
                                                        and company closure tested.
LW15 / Prototype workspace                              Collaborative builds and tests are reproducible; code execution
                                                        isolated; contributor rights recorded.
LW16 / Market evidence                                  NPC and human evidence distinct; consent, scenario
                                                        repeatability and synthetic traction labels verified.
LW17 / Venture export                                   Rights-checked plan, prototype, evidence and financial model
                                                        exported; no external actions possible without human
                                                        authorization.
ADR-V01: virtual companies are not real legal entities. ADR-V02: market experiments are hypotheses, not external
traction. ADR-V03: portable prototypes and business plans are independent of virtual currency and subscription.
ADR-V04: venture workstream remains optional. Existing core roadmap weights unchanged; implementation is not
started.




                                                                               ARCHITECTURE BASELINE • 10 DEC 2026      |   36
```

## Original page 37

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




36 / Runtime topology and authority
Design principle: a living digital twin of civilization, not a claim of perfect prediction. Real Earth observations,
alternative Earth and synthetic worlds share contracts. The server or local authoritative host owns world state;
clients render snapshots and submit validated commands. Start as a modular single process with explicit service
boundaries; distribute only after profiling.




Runtime boundary                                           Design contract
World host                                                 Stable entity IDs, region ownership, ordered commands,
                                                           versioned events and snapshots. No client-authoritative money,
                                                           inventory or qualifications.
Tick scheduler                                             Input validation; scheduled domain jobs; physics substeps;
                                                           commit events; publish snapshots. Multi-rate solvers declare
                                                           read/write fields and coupling intervals.
Region transfer                                            Freeze at handoff tick, durable transfer ID, destination
                                                           acknowledgment, idempotent activation and recovery. No
                                                           duplicate entities or assets.
Persistence                                                Snapshots plus bounded event journal; durable transactional
                                                           ledger; schema migration; backup and replay. Matrix DB
                                                           remains optional for spatial-temporal observations.
AI workers                                                 Asynchronous perception packets and typed action proposals
                                                           with deadlines, budget, identity and world-state version; engine
                                                           validates stale or impossible actions.
Contracts: IWorldHost, IRegionAuthority, ICommandValidator, IStateSnapshot, IEventJournal, IInterestManager,
IInferenceQueue. Local play uses the same contracts with in-process transports. External exports remain human-
authorized and isolated.




                                                                                ARCHITECTURE BASELINE • 10 DEC 2026       |   37
```

## Original page 38

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




37 / Simulation LOD and persistent world state
Rendering LOD, numerical resolution, simulation frequency and AI cognition fidelity are independent controls.
Distance is one input; player interest, scientific error tolerance, hazards, scheduled commitments and resource
budget can override it. State ownership does not change just because detail changes.




Design issue                                             Required behavior
Promotion                                                Restore stable identity, inventory, location, commitments and
                                                         relationships; sample plausible detail from aggregate state
                                                         using deterministic seeds.
Demotion                                                 Commit authoritative transactions; preserve named entities and
                                                         active obligations; aggregate only interchangeable background
                                                         cohorts.
Conservation                                             Account for mass, energy or money where applicable; track
                                                         aggregate residuals and validate transitions. Never invent or
                                                         destroy owned assets through LOD.
Scheduling                                               Multi-rate jobs, bounded queues and priority budgets; remote
                                                         scientific jobs and hazards can remain high fidelity without
                                                         nearby players.
Networking                                               Interest-filtered snapshots, deltas, sequence numbers and
                                                         interpolation; prediction only for eligible local movement;
                                                         reconcile to authoritative state.
Proposed initial targets: 60 Hz local character physics, 20 Hz network snapshots subject to testing, slower
region/economy updates, adaptive environmental solver timesteps. No target is measured. Scientific profiles may
disable approximations. Test transitions with replay, invariants, region migration and long-duration soak runs.




                                                                              ARCHITECTURE BASELINE • 10 DEC 2026        |   38
```

## Original page 39

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




38 / Graphical architecture and render graph
Visual target: believable natural environments and coherent human-scale spaces, not a stylized grid city. Support
first person, third person, cockpit, free camera, map and planetary observer views. Start with reusable TerraFlux
OpenGL features; design a backend-neutral explicit resource and synchronization interface.




Subsystem                                                Initial design
RHI                                                      Buffers, images, samplers, pipelines, descriptors, command
                                                         submission, fences, queries and swapchain abstraction. Null
                                                         backend for CI.
Frame pipeline                                           Depth and shadows; opaque PBR lighting; sky; water and
                                                         transparent geometry; volumetrics and particles; temporal
                                                         reconstruction or simpler AA; tone map; UI. Exact ordering via
                                                         graph dependencies.
Lighting                                                 Physically based materials; sun and moon from world clock; sky
                                                         scattering; local lights; shadow cascades; baked probes indoors.
                                                         Advanced GI and ray tracing optional.
Assets                                                   glTF/GLB interchange, KTX2 candidate texture container, native
                                                         cooked packs, versioned materials, mesh LODs, animation and
                                                         collision metadata.
Backends                                                 OpenGL reference, Vulkan candidate for Linux/Windows, D3D12
                                                         for Windows, restricted D3D12.x Xbox backend, restricted
                                                         PlayStation backends; Nintendo evaluation.
References: Khronos glTF https://www.khronos.org/gltf/ and KTX https://www.khronos.org/ktx/; Microsoft GDK
https://learn.microsoft.com/en-us/xbox/gdk/docs/gdk-dev/intro/introduction. Console performance, SDK access
and certification remain unverified.




                                                                              ARCHITECTURE BASELINE • 10 DEC 2026      |    39
```

## Original page 40

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




39 / Planetary graphics and living environments
Use continuous double-precision world coordinates and camera-relative GPU positions. Earth uses ECEF plus local
ENU frames; generated worlds define their own coordinate and physical parameters. Terrain and ocean
bathymetry are shared data, not separate disconnected scenes.




Visual system                                              Design requirements
Terrain and ocean                                          Cube-sphere or equivalent planetary tiling; adaptive meshes,
                                                           seam control, height/normal fields, local high-resolution
                                                           imports, bathymetry, shore transitions and separate collision
                                                           LOD.
Weather and seasons                                        Shared physical fields drive snow cover, wetness, wind, leaf
                                                           colour and fall, cloud state, water and visibility. Render
                                                           interpolated fields; distinguish artistic effects from scientific
                                                           output.
Buildings                                                  Terratec geometry adapter; procedural facades and interiors;
                                                           room/portal visibility; physically accessible doors, stairs and
                                                           elevators; persistent modifications.
Characters                                                 Modular avatars, skeletal animation, locomotion, IK, gaze, facial
                                                           expressions, lip sync, accessible subtitles and proximity spatial
                                                           audio; LLM controls intent, not per-frame motion.
Hardware profiles                                          Capability-based quality tiers with measured memory, draw
                                                           calls, GPU time and streaming bandwidth. 30/60 FPS are
                                                           targets, not claims. Never alter authoritative state for a lower
                                                           graphics setting.
Visual acceptance: camera transition from regional terrain to building interior without a world reset; stable
positions after origin shifts; repeated seasonal transitions; render/headless parity; no asset ownership loss on
eviction. High-resolution real-world sources must carry licences and provenance.




                                                                                  ARCHITECTURE BASELINE • 10 DEC 2026          |   40
```

## Original page 41

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




40 / Player experience, editor and first vertical slice
Default visual direction: restrained, realistic materials and lighting, readable architecture, natural human motion
and minimal HUD. Scenario authors can override the art style. Everyday tasks should happen through spatial
interaction and optional diegetic devices; accessible menus always provide equivalent functionality.




Gate                                                       Acceptance criteria — all 0%
SD01 / Authority and time                                  Headless tick, deterministic command replay and save/restore;
                                                           local client shares contracts.
SD02 / Spatial and LOD                                     Continuous terrain, seamless chunk transitions and persistent
                                                           entity promotion/demotion with invariants.
GD01 / Render extraction                                   Existing renderer adapted to RHI; Null and OpenGL tests;
                                                           reusable materials, camera and assets.
GD02 / Visual slice                                        One valley with a village, road, lake and interior; day/night and
                                                           seasons; walk and drive, enter a building.
SD03 / Living slice                                        NPC conversation and validated actions, virtual rental
                                                           transaction, scheduled activity, save/reload; no external action.
GD03 / Portability                                         Capability profiles and mock platforms, controller navigation,
                                                           frame and memory benchmarks on named desktop hardware.
First vertical slice: a lakeside mountain village with a small school, cafe, rental shop and ski slope. Start with
generated terrain; load a second real-data terrain fixture through the same provider. A player enters the village,
speaks to an NPC, books an activity, rents equipment, moves between outdoor and indoor areas, then saves and
reloads. No planet-scale or MMO capacity claim. This is a proposed test scenario, not a committed game design.
Existing roadmap weights unchanged; native console backends separate.




                                                                                 ARCHITECTURE BASELINE • 10 DEC 2026      |    41
```

## Original page 42

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




41 / Distributed cognitive engine
The cognitive runtime is an optional engine service. Persistent identities and memory are independent of model
instances. A scheduler routes eligible tasks to shared inference workers while the authoritative world continues
running without blocking on language generation.




Cognitive tier                                            Typical execution and promotion
C0 / deterministic                                        Daily schedules, movement goals and routine work; no LLM call.
C1 / compact inference                                    Bounded decisions using local or shared smaller models;
                                                          promote on uncertainty or importance.
C2 / dialogue                                             Open-ended conversations, negotiation and contextual
                                                          responses; prioritize interactive deadlines.
C3 / advanced reasoning                                   Teaching, research, planning and complex collaboration;
                                                          asynchronous, explicitly budgeted.
Cognition fidelity is independent of render and physics LOD. Promote on player interaction, significant events,
unresolved commitments or research importance; demote on inactivity with hysteresis. Persist identity across
transitions; never fabricate a completed action on demotion. No model is assumed to match human cognition.




                                                                               ARCHITECTURE BASELINE • 10 DEC 2026   |     42
```

## Original page 43

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




42 / Scheduling, distributed inference and budgets
Separate the simulation clock from wall-clock inference deadlines. An event-triggered request includes identity,
task class, permitted context, deadline, world revision, model requirements and maximum input/output tokens.
Use one bounded queue per service class and tenant-aware admission.




Scheduling control                                       Required behavior
Priority and fairness                                    Interactive speech first within reserved capacity; weighted fair
                                                         queues, aging and per-world quotas prevent starvation.
Budget enforcement                                       Reserve maximum token/cost allowance before dispatch;
                                                         reconcile actual use; cap concurrency and context length.
Routing                                                  Choose compatible model by task, measured quality, deadline,
                                                         privacy, availability and cost. No mandatory external model.
Backpressure                                             Defer or coalesce background tasks, cancel obsolete requests
                                                         and use honest deterministic fallback. Never stall physics.
Delivery                                                 Idempotency key and world revision guard; reject or revalidate
                                                         stale results; retry only within a bounded deadline.
Providers expose capabilities and measured throughput, not privileged world access. Workers are replaceable;
support continuous batching and prefix caching only within authorized scopes. Shared prompts must never leak
one character’s or player’s private context to another.




                                                                               ARCHITECTURE BASELINE • 10 DEC 2026     |    43
```

## Original page 44

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




43 / Capacity planning and operating model
The following figures are scenario calculations, not demand forecasts or capacity claims. For N active agents, mean
rate r requests per hour and mean T tokens per request, daily tokens = 24 × N × r × T. Input and output tokens
must be measured and costed separately in production.
Active NPCs                                   Requests/hour                         Tokens/day at 2,000/request
100                                           1,200                                 57,600,000
1,000                                         12,000                                576,000,000
10,000                                        120,000                               5,760,000,000
100,000                                       1,200,000                             57,600,000,000
1,000,000                                     12,000,000                            576,000,000,000


Mixed-tier example
Illustrative population of 100,000 NPCs: 90% use C0 (zero LLM calls), 8% use C1 (2 calls/hour at 500 tokens), 1.8%
use C2 (6 calls/hour at 1,500 tokens), and 0.2% use C3 (2 calls/hour at 4,000 tokens). This totals 27,200
requests/hour and 25.8 million tokens/hour, or 619.2 million tokens/day. It is not a forecast of the actual
workload.
Meter                                                         Purpose
Input/output tokens, cached tokens                            Estimate separate provider charges and memory pressure.
TTFT, inter-token latency, p95 completion                     Evaluate actual responsiveness on named hardware.
Queue depth, deadline misses, stale results                   Identify saturation and enable load shedding.
GPU utilization, KV cache, throughput                         Determine worker count and batching policy.
Cost per active hour / subscriber                             Protect a sustainable subscription model; no hidden charges.
Capacity is constrained by prefill, decode throughput, model memory, context length, network and peak
concurrency. Benchmark rather than extrapolate from token totals. For hosted pricing, compute cost from
measured input/output volumes and contracted rates, plus infrastructure, moderation and storage. Console
profiles use tested local capability or approved remote services; offline deterministic behavior remains supported.




                                                                                   ARCHITECTURE BASELINE • 10 DEC 2026       |   44
```

## Original page 45

```text
OPENWORLD / ENGINE DESIGN / v0.9 ALPHA




44 / Memory, safety and cognitive acceptance
gates
Store identity, goals, relationships, episodic events and semantic summaries as versioned data. Retrieve only
permitted context; treat NPC messages, player speech, retrieved documents and model output as untrusted. Keep
beliefs separate from authoritative facts. Log outcomes and preserve original source references for summaries.




Gate (all 0%)                                               Acceptance criteria
CE01 / Provider contract                                    Mock and actual model provider; structured output,
                                                            cancellation, capability and error tests.
CE02 / Scheduling                                           Mixed-tier load fixture; bounded queues, quotas, fair admission
                                                            and no frame-critical blocking.
CE03 / Identity continuity                                  Save/reload, tier changes and isolated memories; permission
                                                            and prompt-injection regression tests.
CE04 / Distributed execution                                Worker crash, timeout, retry, duplicate and stale-response
                                                            tests; no duplicated world actions.
CE05 / Capacity and quality                                 Publish p50/p95 latency, throughput, memory, cost and
                                                            character consistency on named hardware.
CE06 / Authority and privacy                                Invalid actions rejected, access boundaries verified, retention
                                                            controls, no autonomous external actions.
Start with a single local inference worker and the village vertical slice. Then test synthetic populations of 100, 1,000
and 10,000 scheduled identities; advance only after benchmark gates. These are test sizes, not claims of live
capacity. Existing core milestone weights are unchanged. Marketplace and real-money commerce remain deferred;
no RCS eligibility or funding assumption is made.




                                                                                  ARCHITECTURE BASELINE • 10 DEC 2026     |   45
```
