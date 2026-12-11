# M10–M12 reference interaction foundation

## Scope and boundaries

- M10: CPU terrain mesh generation with indexed triangles and normals, validated OBJ interchange (local metres, Z-up), immutable deep-copied scene snapshots, material parameters, conservative distance culling, camera-relative origin validation, Null RHI resource lifecycle and CPU statistics. No actual buffer upload, draw calls, GPU rendering, shader execution, frustum culling, seam-normal continuity or production cooked asset container. `aetherion_world_demo [terrain.obj]` exercises the reference path and optionally exports terrain for inspection in external software.
- M11: reference translational sphere bodies with gravity, impulses, terrain-floor contact, restitution, grounded jumping, horizontal movement, atomic rollback of failed steps. No angular dynamics, body-body/structure collision, continuous collision detection, friction, capsule sweep, slope handling or navigation mesh. Road graph supports deterministic minimum travel-time routing on cubic Bezier curves with chord-sampled arc length; no pedestrian pathfinding.
- M12: independently stored rectangular buildings with arbitrary position/yaw, conservative rotated AABB rejection, removal and external geometry-provider contract. Terrain placement in the demo samples one height only; no foundation suitability check, building mesh rendering, interiors or actual Terratec importer. Kinematic vehicles follow one spline segment with a speed cap and approximate arc-length progression; no traffic, dynamics or multi-segment travel. The new domain modules are native reference interfaces, not registered ABI plugins yet. The separate demo exercises them without changing the existing scenario runner.

## Reuse review

Candidate files located in upstream repositories (Git blob hashes recorded at inspection; not copied):

| Project | Candidate | Blob |
|---|---|---|
| TerraFlux Engine | native-compute/src/graphics/opengl_device.cpp | 6432b9dbc16c3e2010c2b4e5213c9cd07bff539b |
| TerraFlux Engine | native-compute/src/terrain_mesh.cpp | 1eeb52dc0eeb4f8dbb3977e41a8f37cdfd681797 |
| TerraFlux Engine | native-compute/src/graphics/mesh_upload.cpp | 67bd09a66c3959ea4e60d867e192180855ed0302 |
| TerraFlux Engine | native-compute/src/graphics/terrain_viewer.cpp | 34fe1c649177c5dd9aff7edf1188ec1673db697f |
| Terratec | shared/simulation-handoff.mjs | d8a715dec76073586277262832fb9f69b15e1bf5 |
| Terratec | shared/native-viewer-adapter.mjs | 66a3f69c704ccdb26b84a4d9a4dbe183eeadaa3c |

Top-level MIT notices were inspected in Batch 01; component rights and transitive dependencies still need review before extraction. No upstream files were imported or changed. Native integration will use the existing independent projects rather than replacing their functionality. The reference code in this batch is original and dependency-free.

## Verification

45/45 CTest checks in each of GCC Debug, Clang Release and Clang ASan/UBSan Debug. Previous remote Batch 03: Linux Debug/Release and Windows Debug passed; Windows Release C4756 constant arithmetic overflow reported in MSVC variant header. The precision test now obtains the out-of-float-range value via a volatile read to prevent constant folding; this is a targeted candidate fix, not confirmed until Windows CI runs. Compiler warning policy unchanged.
