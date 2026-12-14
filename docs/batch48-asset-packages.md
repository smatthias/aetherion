# Batch 48 — offline reusable asset packages and terrain placement

AEAS version 1 stores a stable token name and either a parametric recipe (shape, size, segments, material index) or a bounded embedded OBJ. Recipe packages regenerate their geometry and LODs from the shared factory; inconsistent in-memory geometry is rejected on save. Imported packages preserve supported material groups, normals and per-vertex UVs. No external files are referenced. Imported origin is descriptive, not proof of license. The existing strict OBJ subset and resource limits apply; this is not a general glTF or MTL texture package.

CLI:
- aetherion_mesh_factory pack torus_01 torus 1 32 2 torus.aeasset
- aetherion_mesh_factory inspect torus.aeasset
- aetherion_mesh_factory export torus.aeasset torus.obj
- aetherion_mesh_factory import imported_01 input.obj imported.aeasset
- aetherion_mesh_studio --open torus.aeasset

The studio reopens editable recipe packages within its size range. Imported mesh viewing, graphical save/browser and arbitrary geometry editing are deferred. CLI writes caller-selected paths and can replace existing files; writes are not atomic.

PlacementRegistry provides bounded stable entity IDs, transformed visual bounds and terrain-height anchoring using the shared catalogue. Duplicate IDs, invalid transforms and out-of-world geometry are rejected without publishing a placement. Terrain anchor is at the asset origin, not full footprint contact. No live world viewer integration, collision authority or placement checkpoint persistence is claimed. Tests cover recipe/OBJ package round trips, malformed data, UV/material preservation, placement and CLI package inspection. Source is a candidate until build/CI verification passes.
