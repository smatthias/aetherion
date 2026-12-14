# Batch 46 — native offline Mesh Factory foundation

M21 candidate foundation: native C++20 procedural primitive generation, a reusable mesh catalogue, CLI OBJ export and an optional Linux SDL2 native preview. The studio uses the shared engine mesh representation and existing bitmap glyphs. It deliberately starts with a CPU depth-sorted orthographic preview using SDL software rendering (SDL 2.0.18+), not the final OpenGL/RHI renderer. No network, external AI or asset service is required. Flat normals are generated from triangle winding; UVs and interactive mesh editing are deferred.

Build: cmake -S . -B build -DBUILD_TESTING=ON -DAETHERION_NATIVE_GL=ON && cmake --build build --parallel 2
CLI: build/aetherion_mesh_factory list
CLI: build/aetherion_mesh_factory torus 2 24 torus.obj
Studio: build/aetherion_mesh_studio
Capture: SDL_VIDEODRIVER=offscreen build/aetherion_mesh_studio --capture torus mesh-factory.ppm

Tab cycles primitives; arrows orbit; WASD pans; Q/E zooms; F toggles wireframe. Esc exits. The initial catalogue uses six unit-size primitives. Parameter editing, mouse controls, GPU rendering, persistent asset library, LOD comparison, collision cooking and world placement remain later acceptance work. The native studio is optional and does not change headless dependencies.

CTest covers six primitive geometries, byte-repeatable generation, OBJ round trip, parameter limits, catalogue instantiation and projection math; the optional capture test checks real SDL framebuffer pixels. A failed or unavailable CI run is not a test pass.
