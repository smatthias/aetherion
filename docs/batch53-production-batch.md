# Batch 53 — automated offline asset production

The shared asset_levels API dispatches all five recipe families and preserves imported meshes as a single authored tier. The batch API accepts newline-terminated AEAS recipe records (comments/empty lines ignored), rejects duplicate asset names, malformed recipes and over-budget geometry before returning a catalogue. It generates every LOD for validation, checks dimensions/bounds, normal orientation consistency, material names and UV attributes, and measures triangle/vertex counts and raw CPU payload including optional UVs. These are geometry checks, not watertightness, self-intersection, texture quality, collision cooking or GPU memory certification.

Defaults: up to 128 recipes, 10,000 triangles and 30,000 vertices per LOD, 250,000 total triangles and 64 MiB total raw geometry payload across all generated tiers. The budget limits validated results, not peak allocator usage. The built-in starter manifest covers 25 asset types/variants. Recipe catalogue is a single text file containing canonical AEAS records, not an archive of individual meshes. Generated meshes can be reconstructed from it offline. Imported assets are supported by the audit API but not the batch recipe manifest.

Commands:
- aetherion_mesh_factory starter-manifest > starter.aecatalogue
- aetherion_mesh_factory batch starter.aecatalogue generated.aecatalogue quality.csv
- aetherion_mesh_factory audit bench.aeasset

The CLI validates the entire batch before writing outputs. Output writes are not atomic as a pair, and callers should use distinct output paths; only exact string aliases are rejected. No external AI or network service is involved. Tests cover 25-asset catalogue generation and round trip, budgets, duplicates, malformed records, normal diagnostics and CLI. Build/CI execution and actual native images remain unverified.
