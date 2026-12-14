# Batch 49 — deterministic procedural vegetation

The native factory generates deciduous trees, conifers and shrubs from seed, nominal height and species. Bark uses oriented cylindrical branch sections; foliage uses ellipsoid or conical crown volumes. These are stylized reference meshes, not botanical simulations, leaf cards, or textured production assets. Three LOD tiers use 12, 8 and 6 segments and preserve the seeded branch/crown skeleton. No external assets or AI are required.

AEAS v1 gains a vegetation recipe kind; existing primitive and embedded OBJ packages remain supported. The CLI generates a reusable package, inspect and export work on it. The standalone studio does not yet reopen vegetation recipes. Forest layout generation emits stable IDs, seeded positions, yaw and recipes drawn from at most sixteen reusable variants. Positions are local XY with Z=0, not sampled terrain heights; the manifest is not yet a world checkpoint or live viewer input. Spacing bounds prevent coincident centers, not overlapping crowns.

Commands:
- aetherion_mesh_factory vegetation oak_42 deciduous 5 42 oak.aeasset
- aetherion_mesh_factory export oak.aeasset oak.obj
- aetherion_mesh_factory forest 42 128 12 forest.aeforest

Tests exercise deterministic geometry, decreasing triangles, package round trip, bounded forest layout and both CLI paths. Native build and rendering remain unverified.
