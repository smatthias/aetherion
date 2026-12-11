# Batch 24: indexed mesh assets, free vehicle reference and local recognition

Distant terrain/mesh LOD is explicitly deferred until the real asset pipeline is established. The existing regional terrain window, rendering topology and v007 world checkpoint remain unchanged.

## Indexed mesh assets

`engine/assets/indexed.hpp` welds exactly matching position, unit normal and optional UV attributes **within** a material part. Hard-normal and UV seams remain distinct. The OBJ cache now stores indexed material parts used by the existing native viewer; the same triangle winding, material names and authored UVs are retained. The standalone `MeshCatalogue` supports bounded reusable geometry and CPU-transformed instances with a double-precision camera-relative origin, positive uniform scale and yaw. Limits: 64 assets, 256 parts per asset, 196,608 indices per part, 262,144 indexed vertices and 786,432 indices across the catalogue. It is not a GPU instancing system, cooked binary format, full scene rebasing or LOD system.

The regression welds six triangle corners to four indexed vertices while retaining six indices; changing one UV across the shared edge preserves five vertices. The same catalogue transforms an instance near a 6,000,000-metre origin while retaining a millimetre offset. All previous graphical OBJ/MTL/PPM tests continue to pass.

## Free vehicle reference

`engine/scenario/free_driving.hpp` defines an opt-in terrain-following kinematic bicycle controller (SI units), signed throttle/reverse, steering, braking, bounded time step (0.05 s), bounded forward/reverse speed (12 / -4 m/s), conservative square footprint and sampled ground/boundary checks. Static obstacles or invalid destination terrain stop motion; invalid starting state is rejected. Fleet stepping stages up to 64 distinct vehicles, rejecting overlapping swept AABBs without publishing any staged state. This is intentionally conservative and is not suspension, tire forces, rigid-body contact response, AI traffic or a graphical free-driving mode.

`AEFVv001` stores a standalone fleet's identities, positions, yaw and signed speed with a non-cryptographic checksum. Decode validates structure and scalar bounds; step revalidates the terrain and blockers. The two-vehicle same-build fixture saves after 120 steering ticks, restores and advances another 120 ticks with byte-identical final fleet bytes, includes reverse motion, static and inter-vehicle collision rejection and terrain-edge rejection. It does not extend the graphical v007 checkpoint.

## Bidirectional audio foundations

`adapters/speech/recognition.hpp` provides an explicitly started, bounded PCM capture buffer and one asynchronous recognizer worker. Turn IDs, cancellation, deadlines and bounded transcript text are validated before publication. Provider-specific timeout is required; cancellation discards results but cannot stop arbitrary provider code.

Linux-only `adapters/speech/linux_capture.hpp` uses the SDL2 queued capture interface, explicitly opens the device, collects 16 kHz mono PCM16, bounds the queue and closes/releases the device/subsystem on finish or cancellation. The optional CLI built with `AETHERION_NATIVE_GL` provides a one-second capture command and an optional file-to-text recognition command:

```sh
./build/aetherion_local_capture capture sample.wav
./build/aetherion_local_capture recognize sample.wav /usr/bin/ffmpeg /usr/share/pocketsphinx/model/en-us
```

The recognizer uses trusted local FFmpeg/PocketSphinx configuration, no shell, a private temporary directory, bounded WAV input/transcript output, child timeout and cleanup. The CLI's recognition worker does not send text to a model or execute world actions. No microphone is opened by the recognition command. For testing, `-DAETHERION_POCKETSPHINX=ON` additionally enables a recognition integration check when `AETHERION_NATIVE_GL`, `AETHERION_ESPEAK` and testing are enabled. The actual recognition test synthesized "hello world" with eSpeak and returned "ah well" on this installation: a working recognition path, **not an accuracy pass**. SDL dummy capture returned 16,000 samples; physical microphone hardware was not tested. No genuine LLM weights or live microphone-to-NPC dialogue were exercised. FFmpeg and model files are optional external dependencies and are not vendored.

## Verification

- Batch 23 remote run 48888679782: all six jobs passed.
- Batch 24 final local GCC Debug with native OpenGL, NetCDF, HTTP, eSpeak and PocketSphinx: 152/152 CTest checks; no failures. Pinned upstream solver matrix was not rerun locally.
- Clang 17 ASan/UBSan targeted native mesh, vehicle and recognition tests: all three passed; not a full sanitizer regression matrix.
- No new mandatory dependencies or modifications to upstream repositories. Existing design baseline and terrain LOD behavior unchanged.
