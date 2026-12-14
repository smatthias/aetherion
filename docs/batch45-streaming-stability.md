# Batch 45 candidate — live LOD stability, activation cache and streaming budgets

Tree LOD uses a 10% live presentation deadband around the full and proxy pixel thresholds. The near/protected rules still override it; capture mode intentionally retains stateless thresholds for checkpoint/frame comparison. No simulation state or checkpoint format changes. Tree IDs are bounded by the existing scenario rules.

The world review viewer caches the cohort anchor grid by canonical identity and position. Changed work or observer position does not require a grid rebuild; changed anchors do. Each projection still validates cohorts, recalculates membership and derives work from current authoritative data.

Streamer::pump_many processes a deterministic ordered prefix of requested tiles, scans residency once and reports both loaded count and a stop reason. Existing pump_one semantics remain intact.

Regression coverage extends existing scheduling, population and residency cases. This is a candidate until build and native capture verification pass; no measured performance improvement is claimed.
