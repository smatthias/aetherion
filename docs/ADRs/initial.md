# Initial architecture decision records

The complete v0.9 design is authoritative; this index does not supersede it.

| ADR | Status / decision |
| --- | --- |
| 001 | Accepted: independent core, modular plugins, reuse before rewrite. |
| 002 | Accepted: continuous double-precision 3D, SI, right-handed Z-up, local/Earth/planetary frames. |
| 003 | Accepted: real and generated providers, explicit hybrid composition. |
| 004 | C++20 core selected for implementation; versioned C ABI and static console registration remain proposed pending M04. |
| 005 | Accepted: actual runtime LLM dialogue, engine-owned action authority. |
| 006 | Proposed: per-agent memory, shared inference, record/replay outputs. |
| 007 | Accepted: portable core, restricted native console backends. |
| 008 | Open: ECS, rigid-body, navigation libraries, model weights/inference backend. |
| 009 | Open: dataset priorities, exact solvers, tolerances, device budgets. |
| 010 | Open: component provenance, model/data licenses, console partner access. |

## Batch 01 implementation notes

- Standard library only, CMake and CTest, Linux/Windows CI. Do not introduce mandatory dependencies.
- Public profile budgets are synthetic test values, not hardware specifications. Profiles separate planned capabilities from executable services. Nintendo remains an evaluation target.
- Null RHI is synchronous validation, not graphics or a GPU emulator. Handles belong to the issuing device, callers serialize access, and budget counts declared resource payloads only. Platform contracts are initially unsupported where no backend exists. Native service adapters and richer shader/command/synchronization contracts remain future work.
- M04 will introduce the C ABI, dependency resolution and lifecycle. Do not pass C++ types or exceptions across the future plugin ABI.
- All expansion workstreams and their decisions remain in the baseline. Real-money marketplace stays deferred.
