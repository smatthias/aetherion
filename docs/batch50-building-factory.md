# Batch 50 — offline parametric architecture

The building factory generates rectangular shells with 1–4 storeys, 5–24 m width, 5–20 m depth, fixed 2.8 m storey height, slabs and flat or gable roofs. Façade walls are assembled around door/window openings. Entrance is open; windows have thin glazing geometry. Seed controls window widths and gable rise. Material groups separate plaster, foundation, roof, glass and trim. This is reference visual geometry, not structural engineering, a watertight Boolean solid, or a full interior/floor-plan solver.

Three LOD tiers retain the wall shell, apertures, slabs, glazing and roof. LOD0 includes frames and mullions, LOD1 drops mullions, LOD2 drops frames. The recipe and material labels are deterministic; geometry is validated against shared mesh limits. AEAS v1 gains a building recipe kind; earlier primitive, vegetation and embedded OBJ packages remain supported.

CLI:
- aetherion_mesh_factory building house_42 8 6 2 gable 42 house.aeasset
- aetherion_mesh_factory inspect house.aeasset
- aetherion_mesh_factory export house.aeasset house.obj

The building factory API and CLI are offline. Live native studio preview/editing for buildings and vegetation, authoritative collision, navigable stairs, world placement, Terratec round trip and native screenshots remain outstanding. New CTest checks exercise LOD reduction, reproducible geometry, open doorway, roof geometry, recipe round trip and CLI generation. No successful compilation is claimed until execution verification is available.
