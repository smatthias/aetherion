# Batch 22 — Regional streaming, road driving, speech interchange

## Regional terrain

`TerrainWindow` stages new immutable CPU tile leases, retains the overlap with its previous 3x3 neighbourhood, and commits only after every requested sample succeeds. Evicted external leases can outlive the window; nine entries is a resident-window limit, not a global memory budget. The viewer already retains overlapping GPU buffers. Walk-mode terrain uploads tile-local XY and supplies the double-precision camera-relative tile origin as a shader uniform, instead of subtracting large float world XY coordinates. Non-terrain objects and vertex Z remain on the existing float upload path. The `relative_tile` reference helper also demonstrates tile-relative heights.

`--walk-regional SIZE_METRES` and `--regional-capture OUTPUT.ppm SIZE_METRES` accept a procedural square of 100 to 1,000,000 metres on each side. The level is selected to keep tile widths at or below 20 metres. The new graphical test walks 20 metres across a tile boundary in a 10,240 m domain and retains six of nine tiles (three new CPU loads and GPU uploads). A separate CPU test traverses 10,220 m at large projected coordinate offsets, checks a 1 mm camera offset, and verifies rollback on failed sample acquisition. No new geographic dataset, adaptive multi-resolution streaming, asynchronous I/O, distant horizon, or full regional simulation claim.

## Road-constrained driving

`RoadDriver` uses the existing validated multi-segment road network. A nearby player may enter a stopped vehicle; finite throttle and brake inputs are bounded and velocity is limited by the active road speed and configured vehicle limit. Exiting requires a stopped vehicle, a nearby terrain-valid destination and conservative obstacle clearance. The regression crosses a segment with a lower limit, brakes, rejects a blocked exit and leaves safely. This API assumes a validated road network and caller-managed occupancy; it is not connected to viewer seat controls or world checkpoint serialization. No tire dynamics, steering, vehicle contacts, traffic or multi-vehicle ownership claims.

## Speech

`read_wav` / `write_wav` implement bounded RIFF PCM16 mono interchange for 8–48 kHz, at most 30 seconds; ancillary chunks are bounded and malformed inputs rejected. `TurnAudio` is an owner-thread publication gate that clears queued audio on interruption and rejects results from stale turns. It is not a hardware playback queue and does not cancel external work.

The optional `tools/synthesize_speech.py` adapter invokes installed eSpeak or eSpeak NG with explicit arguments, stdin text, a timeout, a private temporary directory and non-overwriting WAV output. It does not vendor or download the speech engine. Enable `AETHERION_ESPEAK=ON` for the optional test; the real eSpeak fixture produced 64,306 samples at 22,050 Hz and the native PCM decoder validated it. The adapter is file-based and not yet connected to `ISynthesizer`, microphone input, speech recognition, viewer playback or character animation.

## Verification

Batch 21 remote CI run 48838763954 passed all six jobs. Batch 22 GCC Debug local OpenGL, NetCDF, HTTP and eSpeak regression configuration: 143 registered tests. Pinned upstream checkout and alternate compiler/sanitizer configurations are not included in this local run. Existing checkpoint formats unchanged. Native console SDK access remains an external gate.
