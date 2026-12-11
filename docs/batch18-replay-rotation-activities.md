# Batch 18 acceptance notes

## CI correction
Batch 17 Linux jobs failed on GCC's dangling-pointer diagnostic for a chained temporary-result expression in `fire_invalid`; both Windows jobs passed. The fixture now uses named input vectors and named result objects, retaining all rejection cases and strict warning flags. Remote verification of the fix awaits the next CI run.

## Fire replay
`tools/normalize_fire.py` accepts a supplied native runner v2/v3 result with matching grid key, zero-based rectangular coordinates, contiguous steps, consistent frame counts and cumulative burned sets. It rejects duplicate coordinates and JSON keys, invalid bounds and excessive input. No solver code is imported or executed. The normalized `AE_FIRE_V1` format contains dimensions, ignition index, frame count and per-frame active/burned index lists. C++ independently validates the frames. The optional viewer renders the final burned state as terrain-following patches. The fixture is synthetic; it has no geographic registration, temporal scale, flame physics or forecast validity. Fuel bookkeeping consumes the full remaining fuel of a newly burned cell. There is no live wildfire evolution or world-save integration yet.

## Activities
`AEACv001` encodes a bounded map of active NPC destinations, route, cursor and expiry, with a non-cryptographic checksum. Decode is structural; `Activities::restore` additionally checks current grants, identity, destination catalogue, terrain and all remaining route segments before replacing existing activity state. The reference route is resumed and tested to arrival, including corrupt-checkpoint and unauthorized-restore rejection. This is a separate trusted-local state envelope, not yet integrated with live graphical world saves.

## Construction
The viewer rotates additional houses by 15 degrees via R in authoring mode, transforming both geometry and normals about the house center. Conservative rotated collision bounds and existing occupancy/reachability checks remain authoritative. `AECWv004` includes each added house's yaw; v002/v003 readers remain supported. The scripted continuation fixture rotates an added house and compares resumed and uninterrupted serialized world states. The original scenario house remains protected from rotation. Editor transaction history itself is session-local.

## Verification
The local GCC optional configuration exercises OpenGL software rendering, NetCDF, localhost HTTP and the default tests. The pinned upstream TerraFlux source checkout is not available locally for this batch; the existing remote upstream workflow remains unchanged. Model endpoints are controlled fixtures; no model weights run. No upstream repository was modified.
