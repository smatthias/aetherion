# Batch 51 — offline transport asset factory

Six parametric asset kinds: sedan, SUV, truck, straight road, four-way junction and bridge. Vehicles have separate body, cabin glazing, wheel, hub and light geometry; wheel mounting coordinates are reusable in later articulation. Local X is longitudinal, Y lateral, Z up. Road and junction deck modules have lane markings; bridges have visual decks, piers and guardrails. Road ribbon sampling reuses the existing cubic Bezier transport Road type, separate from the existing terrain-following renderer and route network.

Three LODs reduce wheel tessellation, remove hubs/lights, simplify markings and omit rail posts. Reference geometry only: no suspension, new vehicle dynamics, road topology changes, terrain grading, structural engineering, or collision authority is added. Bridge height parameter determines deck elevation; road/junction height is validated but reserved and does not change flat-module geometry. No external AI or asset service.

AEAS v1 gains a transport recipe. Existing primitive, vegetation, building and OBJ packages are retained. Example commands:
- aetherion_mesh_factory transport sedan_01 sedan 4.5 1.8 1.5 sedan.aeasset
- aetherion_mesh_factory transport bridge_01 bridge 30 7 5 bridge.aeasset
- aetherion_mesh_factory export sedan.aeasset sedan.obj

CTest covers all six asset kinds, exact expected triangle counts, deterministic exports, wheel mounts, road ribbon width/winding, invalid input and package round trip. Live studio previews of these asset types and world integration remain pending. Compilation and native rendering have not been verified.
