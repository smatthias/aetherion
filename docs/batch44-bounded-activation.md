# Batch 44 candidate — bounded activation queries

The activation grid retains only the nearest requested records using a bounded heap, ordered by XY distance and entity ID. The default query retains full-result semantics for the existing 100,000-record grid limit. A zero limit produces an empty result after normal input and query-extent validation.

Population projection passes its visual budget to the activation grid; authoritative aggregate population and work remain unchanged. The projection tick is now limited to the same 1,000,000,000-tick range as background simulation.

Existing integration39_grid and integration39_population tests exercise bounded-prefix equivalence, tie ordering, zero budgets, population conservation, and invalid bounds. These are candidate changes until CI passes. No native rendering changes or screenshot claims are made.
