# Ecosystem reuse / provenance gate

Root LICENSE files inspected 2026-12-11. No external code is imported in batch 01. MIT repository-level notices do not establish provenance for every component or third-party dependency.

| Repository | Root license blob | Intended boundary |
| --- | --- | --- |
| smatthias/terraflux-engine | 0fd0970e0b850fc55d8736a2c642fc8743738f02 (MIT) | independent fire solver; rasterization/field adapter; selective renderer extraction |
| smatthias/terraflux-physics | 7077e7b825dcb5737313a38510b6eb67432ed810 (MIT) | environmental fields and numerical solvers |
| smatthias/matrix-db | 7f844f9e2163652c106848a3080c13f8245c52ce (MIT) | optional spatial-temporal persistence |
| smatthias/terratec | 7f844f9e2163652c106848a3080c13f8245c52ce (MIT) | geometry, constraints, cooked assets |

Before any extraction: pin source commit, inventory files and third-party rights, preserve notices, verify ownership and redistribution eligibility, run upstream tests and compare adapter output. No automatic imports or modifications to the upstream projects. Component-level provenance audit remains open.
