# Batch 52 — furniture and environmental objects

Eight local parametric object types: table, chair, bed, cabinet, bench, fence, streetlight and bin. Width, depth and height specify a centered footprint and Z-up geometry anchored at zero. Components use the existing cube/cylinder mesh generators and shared transformed mesh assembly. Material labels distinguish wood, metal, fabric, pillows, lamp and rubber; no texture, emissive lighting or PBR claim.

Three LOD tiers omit decorative braces, panels, handles, pillows, pickets and caps as appropriate; circular components use 16, 10 and 6 segments. Furniture dimensions, base silhouettes and primary supports remain across tiers. This is reference visual geometry, not structural design or furniture interaction/physics authority.

AEAS v1 gains an object recipe; all earlier recipe kinds and the embedded OBJ format remain supported.
- aetherion_mesh_factory object table_01 table 1.4 .8 .75 table.aeasset
- aetherion_mesh_factory object bench_01 bench 1.8 .6 .85 bench.aeasset
- aetherion_mesh_factory object light_01 streetlight .8 .5 4 light.aeasset
- aetherion_mesh_factory export bench.aeasset bench.obj

Tests cover all eight shapes, expected triangle counts, dimensional bounds, deterministic export, invalid inputs, recipe round trips and CLI generation. Native studio editing/preview and in-world integration remain outstanding. No successful compilation or rendering is claimed.
