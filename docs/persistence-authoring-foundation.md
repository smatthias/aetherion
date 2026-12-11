# M16–M18 — Speech, checkpoints and authoring reference

## M16: speech and interaction

`plugins/speech/conversation.hpp` defines a bounded PCM mono audio contract, recognition/synthesis interfaces, ordered text cues, an engine-owned identity/turn boundary and interruption linked to the existing inference queue. A new turn must use a monotonically increasing request ID. Late or out-of-order cues are rejected, and an interruption discards queued cues and cancels the corresponding inference request; already played audio cannot be retracted. The jaw cue is a normalized presentation value, not lip sync. No STT/TTS backend, microphone, audio playback, streaming live HTTP inference, concurrent scheduling or animation engine is implemented.

## M17: checkpoint and adapters

`engine/serialization/checkpoint.hpp` implements a bounded v1 little-endian binary reference checkpoint (world ID, tick, seed, explicit entity positions, NPC identities, goals, cognition tier, memories, relationships, grants and already-authorized request IDs). It validates before encoding and after decoding. Society restore builds a replacement first and does not change the live society on validation failure. The checkpoint is a dedicated reference data model, not an arbitrary ECS/plugin/physics snapshot; RNG internal state, pending inference, event queues and resource leases are not serialized. Stop/quiesce before capture. Do not mix pending requests across restoration. The FNV-1a checksum is for accidental corruption only; the plaintext checkpoint is not authenticated, encrypted, or protected against an attacker. Store private NPC memory only in access-controlled local storage.

`save_new` writes a staged new file and publishes by same-filesystem rename, using a cooperative staging directory; no existing checkpoint is intentionally overwritten. It is not crash-durable (no fsync), not a security boundary and assumes cooperating writers in a trusted directory. Existing files are retained. The position-command journal validates order, references and finite coordinates before committing the whole replay. Sequence numbers are local to a single journal; no full engine deterministic replay or general migration is claimed.

`adapters/matrix-db/observations.hpp` and `adapters/terratec/exchange.hpp` are transport-neutral validated interfaces for observations and triangle geometry. These are not implementations of the upstream wire/file protocols. A real Matrix DB connection and Terratec native import remain pending; no upstream code copied or modified.

## M18: scenario authoring and scientific batch

`aetherion_editor` validates and emits canonical fixture manifests; optionally edits seed, fixed-step rate and tick count, writing to stdout without changing the source. It does not expose a graphical editor or arbitrary entity/plugin authoring. `aetherion_scientific` produces six deterministic synthetic closed-cell water-balance cases (three grid sizes and two rainfall rates), including units, input parameters, mean elevation and conservation residual. `authoring::csv` also accepts bounded parameter sets directly. This checks conservation in the existing reference model, not TerraFlux hydrodynamics or physical convergence. The synthetic source and model version are explicit. Real-data scientific runs, uncertainty, calibration, parallel sweeps, full authoring UI and engine-state inspection remain pending.

## Verification

71 default CTest checks under GCC Debug, Clang Release and Clang ASan/UBSan Debug; 75 with optional local HTTP transport enabled. Batch 05 remote CI passed all four Linux/Windows configurations. New remote CI pending. No new mandatory dependencies. Estimates M16 35%, M17 45%, M18 40%; weighted core estimate 51.30%, excluding separate expansion and restricted native console gates.
