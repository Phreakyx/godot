# Vibe Coded with Claude and OpenCode
# Godot Engine with DDGI, NVIDIA DLSS, path tracing and PhysX 5

<p align="center">
  <a href="https://godotengine.org">
    <img src="misc/logo/logo_outlined.svg" width="300" alt="Godot Engine logo">
  </a>
</p>

This is a fork of [Godot Engine](https://github.com/godotengine/godot) that
tracks Godot's releases (currently Godot 4.8-stable) instead of
`master`, and combines three things in one source tree. It lives at
[Phreakyx/godot](https://github.com/Phreakyx/godot).

| Part | Source | What it adds |
| --- | --- | --- |
| Godot Engine | [godotengine/godot](https://github.com/godotengine/godot) 4.8-stable (`6b1d9928da`) | The engine itself, synced at each Godot release. |
| NVIDIA RTX branch | [NVIDIA-RTX/godot](https://github.com/NVIDIA-RTX/godot) `nvidia-pt-dlss` | DLSS through NVIDIA Streamline, a real-time path tracer with DLSS Ray Reconstruction, Reflex, and Nsight Aftermath crash dumps. |
| PhysX 5 module | [uno1982/godot](https://github.com/uno1982/godot/tree/feature/physx5-module) `feature/physx5-module` | `modules/godot_physx`: an NVIDIA PhysX 5 physics server with CUDA GPU dynamics, plus GPU fluid, cloth, soft bodies, destruction, vehicles and water. |

All credit for those features goes to their authors: the Godot contributors,
NVIDIA's RTX team, and the PhysX module's author. This fork merges them,
fixes the conflicts between them, and keeps them building against each new
Godot release.

## PhysX module by Wild Ox Studios

<p>
  <a href="https://www.youtube.com/@WildOxStudios">
    <img src="https://yt3.googleusercontent.com/ytc/AIdro_mRiIqNDV8Cx8l-2ze-wKUb9tczLXpsajPuE37jikCundo=s160-c-k-c0x00ffffff-no-rj" width="80" height="80" align="left" alt="Wild Ox Studios logo">
  </a>
</p>

The PhysX 5 module (`modules/godot_physx`) is made by **Wild Ox Studios**
([uno1982](https://github.com/uno1982) on GitHub). This fork only vendors and
adapts it; all the PhysX work is theirs.

- **YouTube:** [Wild Ox Studios](https://www.youtube.com/@WildOxStudios), for
  videos of the module in action.
- **Module source:** [uno1982/godot](https://github.com/uno1982/godot/tree/feature/physx5-module) (`feature/physx5-module`)
- **Example project:** [uno1982/godot-physx-example](https://github.com/uno1982/godot-physx-example),
  demo scenes and benchmarks for the module.

<br clear="left">

## Downloads

Prebuilt Windows editors and export templates (standard and .NET) are on the
[**Releases page**](https://github.com/Phreakyx/godot/releases).
Each release names the Godot version it's based on and this build's own
version: `godot4.8-stable-physx-pt-v0.12.0` is build 0.12.0, on Godot
4.8-stable. Older releases (up to 0.10.3, by the former maintainer) keep their
old names: `...-diginaat-physx-v...`, and before 0.9.0
`...-nvidia-rt-dlss-physx-v...`.

> [!IMPORTANT]
> **The downloads work out of the box. You only need the NVIDIA Streamline SDK
> if you want DLSS.**
>
> NVIDIA DLSS is not included in this repository or in the release downloads,
> because NVIDIA's license doesn't allow redistributing the DLSS, Ray
> Reconstruction, Frame Generation and Reflex runtime files this way.
> The editor, the path tracer, PhysX GPU, Blast and Flow all work without them.
>
> **Only if you want DLSS** (or Ray Reconstruction, Frame Generation or Reflex),
> either:
>
> - click **Get NVIDIA DLSS...** in the editor's menu bar (after Help). It
>   explains each step, asks you to accept NVIDIA's license terms and to confirm
>   the download from GitHub, checks the file's SHA-256, installs the DLLs next
>   to the editor and offers to restart; or
> - download the [NVIDIA Streamline SDK 2.14.16](https://github.com/NVIDIA-RTX/Streamline/releases/tag/v2.14.16)
>   yourself and copy the release DLLs of its `bin\x64` folder next to the editor.

**Platform:** Windows 10/11 x64 with an NVIDIA RTX GPU. DLSS, Ray
Reconstruction and the path tracer need an RTX card. PhysX GPU dynamics need an
NVIDIA GPU with CUDA. Everything else falls back gracefully (PhysX runs on the
CPU, rendering without DLSS).

## What this fork adds

Everything below is what this repository adds to Godot 4.8-stable, by area.
Each item ends with its source:

| Source | Meaning |
| --- | --- |
| this fork | Made in this repository. |
| NVIDIA | Ported from [NVIDIA-RTX/godot](https://github.com/NVIDIA-RTX/godot), NVIDIA's path tracer and DLSS branches. |
| PhysX module | The PhysX 5 module by Wild Ox Studios ([uno1982/godot](https://github.com/uno1982/godot/tree/feature/physx5-module)), vendored; see [above](#physx-module-by-wild-ox-studios). |
| diginaat | Ported from the former maintainer's own fork, [Diginaat/godot](https://github.com/Diginaat/godot). |
| Godot | Upstream Godot. |

### Path tracer and DLSS

To turn the path tracer on, use the Forward+ renderer with the Vulkan
driver and enable `pathtracing_enabled` on the scene's `Environment`.

- A real-time path tracer in the Forward+ renderer, set per `Environment`:
  `pathtracing_enabled`, `pathtracing_samples_per_pixel`,
  `pathtracing_max_bounces` and debug views. It uses hardware ray tracing,
  so it needs the Vulkan driver. (Source: NVIDIA)
- DLSS Super Resolution as a 3D scaling mode (Project Settings > Rendering >
  Scaling 3D > Mode), with presets (`rendering/streamline/dlss_preset`).
  (Source: NVIDIA)
- DLSS Ray Reconstruction as the path tracer's denoiser
  (`Environment.pathtracing_denoiser`). (Source: NVIDIA)
- NVIDIA Reflex low-latency modes (`rendering/streamline/reflex_mode`).
  (Source: NVIDIA)
- NIS, and DLSS Frame Generation in games, through Streamline when their
  files are installed. (Source: NVIDIA)
- Nsight Aftermath GPU crash dumps (`use_aftermath=yes` at build time), and
  the `--gpu-markers`, `--debug-shaders` and `--raytracing-validation`
  command-line flags. (Source: NVIDIA)
- Transparency layers and order-independent transparency (`BLEND_MODE_OIT`,
  `rendering/pathtracing/max_transparency_layers`). (Source: NVIDIA)
- Path-traced volumetric fog, with shadows
  (`rendering/pathtracing/volumetric_fog_shadows`). (Source: NVIDIA)
- Vertex displacement of custom shaders is captured for ray tracing
  (`rendering/pathtracing/vertex_capture_mode`). (Source: NVIDIA)
- Decals (`rendering/pathtracing/decals`), ray cones for texture filtering
  (`rendering/pathtracing/ray_cones`), and per-frame budgets for animated
  and deformed geometry
  (`rendering/pathtracing/dynamic_blas_build_triangle_budget`).
  (Source: NVIDIA)
- More debug views (`Environment.pathtracing_debug_mode`) and a VRAM
  overlay in the 3D viewport. (Source: NVIDIA)
- `SHADOW_CASTING_SETTING_SELF_SHADOWING`, for first-person arms and weapons
  that shadow only each other in the path tracer. (Source: NVIDIA)
- A Windows crash handler with native backtraces, and a faster editor file
  system scan. (Source: NVIDIA)
- `Label3D` glyph hulls, and physics-interpolated getters on `Camera3D`.
  (Source: NVIDIA)
- The path tracer uses the material's alpha scissor threshold.
  (Source: this fork)
- Lights are picked by resampled importance sampling, which removed the
  black pixels in directly lit areas. (Source: this fork)
- Emissive meshes are sampled as lights, so they light the scene.
  (Source: this fork)
- `StandardMaterial3D` refraction bends path-traced rays: a glass lobe
  (Fresnel, total internal reflection, roughness, tint) on NVIDIA's
  transparency layers. (Source: this fork)
- Shadows use ray queries automatically when no shadow caster needs its
  material evaluated: path tracer GPU time 13.4% to 16.8% lower in three
  test views. `rendering/pathtracing/use_simple_shadows` still forces them.
  (Source: this fork)
- DLSS gets a Streamline frame token for each extra draw in a frame (DDGI
  bake, editor previews), and Reflex options are passed safely between
  threads. (Source: this fork)
- NVIDIA Streamline SDK 2.14.16 (was 2.10.0). (Source: this fork)

### Global illumination and reflections

DDGI and the reflection features need the Forward+ renderer; DDGI updates
need Vulkan and a GPU with ray tracing.

- `DDGIVolume`: ray traced dynamic diffuse global illumination from grids
  of probes. Place it like any 3D node and size it in the viewport.
  (Source: this fork)
- DDGI baking (`DDGIVolume.bake_mode`, with least-squares baking), realtime
  updates (`DDGIVolume.realtime_updates`), bounce energy
  (`DDGIVolume.bounce_energy`), cascades and an infinite world mode
  (`DDGIVolume.infinite_world`). (Source: this fork)
- Emissive surfaces as DDGI lights
  (`rendering/global_illumination/ddgi/emissive_lights`), smooth light
  changes (`rendering/global_illumination/ddgi/light_transition_time`) and
  an adaptive update budget
  (`rendering/global_illumination/ddgi/adaptive_budget`).
  (Source: this fork)
- DDGI has its own ray tracing pipeline, without the path tracer's camera
  paths. (Source: this fork)
- DDGI fixes: a reflection probe leak, scrolling, the Low preset, and a
  brightness clamp (`rendering/global_illumination/ddgi/brightness_clamp`).
  (Source: diginaat)
- `PlanarReflector3D`: mirror and floor reflections by pixel projection,
  plus a mirror pass that renders the reflected view for the mirror that
  covers most of the screen
  (`rendering/global_illumination/reflections/planar_mirror_render`).
  (Source: this fork)
- Automatic reflections with `DDGIVolume` (`DDGIVolume.auto_reflections`):
  planar reflectors on glossy floors, water and mirrors, and a reflection
  probe for the volume, with no scene setup. (Source: this fork)
- Reflection probes are captured within a per-frame face budget
  (`rendering/global_illumination/reflections/probe_update_faces_per_frame`)
  and scaled by DDGI's lighting
  (`rendering/global_illumination/reflections/probe_ddgi_normalization`).
  (Source: this fork)
- Distance limits for reflectors and the mirror pass
  (`rendering/global_illumination/reflections/planar_max_distance`,
  `rendering/global_illumination/reflections/planar_mirror_max_distance`).
  (Source: this fork)

### GPU-driven geometry, lights and shadows

For open worlds with many meshes and instances, in Forward+. The GPU
instance path, MultiMesh GPU culling and cluster LOD are on by default
(`rendering/geometry/*` project settings). Measured on an RTX 3060 with
Vulkan.

- Ordinary `MeshInstance3D` nodes are drawn from a persistent GPU instance
  table, culled on the GPU into indirect draws, shadow casters included,
  with HZB occlusion (`rendering/geometry/gpu_instances/enabled`,
  `rendering/geometry/gpu_instance_table/enabled`). (Source: this fork)
- Material parameters live in per-material storage-buffer tables: with
  10,000 materials of one shader, draws went from 8,776 to 11.
  (Source: this fork)
- GPU culling for MultiMeshes
  (`rendering/geometry/multimesh_gpu_culling/enabled`), with optional HZB
  occlusion and shadows. (Source: this fork)
- Cluster LOD (`MeshClusterData`): a cluster hierarchy cooked at import and
  picked on the GPU by projected error. Import writes `.clodpages` page
  files that stream within a memory budget
  (`rendering/geometry/cluster_lod/streaming/budget_mb`).
  (Source: this fork)
- Far field: `VoxelProxyBuilder` splat proxies and `VoxelField3D` GPU voxel
  levels. (Source: this fork)
- `GrassField3D`: dense grass generated on the GPU around the camera.
  (Source: this fork)
- Far directional shadow cascades render every few frames, staggered
  (`rendering/lights_and_shadows/directional_shadow/far_cascade_update_interval`,
  default 4): shadows 3.53 to 2.03 ms in a large valley scene.
  (Source: this fork)
- Shadow casters use coarser mesh LODs
  (`rendering/mesh_lod/lod_change/shadow_threshold_scale`, default 4):
  shadows 2.02 to 1.62 ms in the same scene. (Source: this fork)
- `VoxelField3D` and `GrassField3D` no longer capture a GPU timestamp per
  field, which made their GPU work run one field after another: valley
  frame 10.4 to 7.5 ms. (Source: this fork)
- Geometry and occlusion: HZB occlusion for meshes on the CPU draw list,
  `MeshInstance3D.cluster_lod`, two-pass depth occlusion
  (`rendering/geometry/mesh_occlusion/two_pass`) and cluster LOD in shadow
  passes (`rendering/geometry/cluster_lod/shadows`). (Source: diginaat)
- Adaptive variable rate shading (`Viewport.VRS_ADAPTIVE`, off by default),
  and a fix for the D3D12 shading rate attachment. (Source: diginaat)
- Lights: the nearest lights are kept when there are more than the cap,
  directional shadow casters are culled against the visible receivers
  (`rendering/lights_and_shadows/directional_shadow/receiver_culling`),
  and the per-frame light fill is faster. (Source: diginaat)
- The ray tracing TLAS build is skipped in static frames, and skinned mesh
  bounds come from bones in skeleton space. (Source: diginaat)
- The HZB is built four levels per dispatch, and the instance buffers
  shrink after a large scene is unloaded. (Source: diginaat)
- Forward+ render lists are filled on worker threads
  (`rendering/limits/forward_renderer/threaded_render_lists`, on).
  (Source: diginaat)

### Shader and pipeline compilation

- Forward+ scene shader variants compile per feature group (motion
  vectors, lightmaps, VoxelGI, SDFGI, separate specular, dual-paraboloid
  shadows, multiview) when a feature is first used, not all at once.
  (Source: this fork)
- Each material skips the variants it can never draw with.
  (Source: this fork)
- Pipeline maps are keyed by the whole pipeline key. (Source: this fork)
- Together, with 120 new materials in one frame: compiled variants 3,556 to
  472, first-load stall 146 to 95 s (Vulkan) and 239 to 96 s (D3D12),
  cached stall 2.4 to 0.65 s, memory 353 to 84 MB. (Source: this fork)
- Deferred pipeline waits: a draw whose pipeline isn't ready requests it
  urgently, and the list is replayed after one wait. Ubershaders can
  compile at low priority
  (`rendering/shader_compiler/low_priority_ubershaders`).
  (Source: diginaat)
- Smaller ubershader pipelines: the drawn instance's data is loaded once
  per shader stage. (Source: diginaat)

### Weather and wind

Native C++ weather and wind, in `modules/weather`.

- One world wind (`WindServer`), with gusts that travel with the wind,
  direction swing and turbulence. (Source: this fork)
- `WindZone3D`: local wind in a sphere or a box (directional, radial or
  vortex), on top of the world wind or replacing it. (Source: this fork)
- The `Weather` node blends between weather types. Types are
  `WeatherProfile` resources in a `WeatherLibrary` (11 built in), so a new
  type needs no code. (Source: this fork)
- Weather effects are `WeatherEffect` resources, and scripts can add their
  own: sun, sky light and fog, and sky and clouds (`WeatherSkyMaterial`).
  (Source: this fork)
- GPU rain with an occlusion map, and wet surfaces through the built-in
  `res://.builtin/wet_surface.gdshader`: puddles with rain ripples, water
  running down walls, and dry ground under cover. (Source: this fork)
- Ground mist and rain shafts, droplets floating around the camera,
  lightning, and rain, wind and thunder sound synthesized in the engine.
  (Source: this fork)
- `WindReceiver3D` lets the wind push a `RigidBody3D`. (Source: this fork)
- Grass (`GrassField3D`'s default material) and tree shaders follow the
  wind through the built-in `res://.builtin/wind.gdshaderinc`.
  (Source: this fork)
- PhysX cloth follows the world wind (`PhysXCloth3D.use_global_wind`), a
  local adaptation of the module. (Source: this fork)

### Level streaming

The built-in level streamer is in
[`modules/level_streaming`](modules/level_streaming/).

- `LevelStreamer3D` loads the `LevelStreamCell3D` scenes below it in the
  background as its target comes near, and unloads them when the target
  moves away. (Source: diginaat)
- Its work on the main thread is bounded: a limit on the scenes loading at a
  time and on the cells added and removed per frame. (Source: diginaat)
- Nodes in a cell can keep their state when the cell unloads and loads
  again, and a game can read and write that state for its save games.
  (Source: diginaat)
- Exporting selected scenes includes the scenes of their cells.
  (Source: diginaat)

### Editor

- The Modern Compact theme is the default, with a gray variant (Modern
  Compact Gray) in Editor Settings > Interface > Theme. The UI font is
  Atkinson Hyperlegible Next, with Inter as the fallback for other scripts.
  (Source: this fork)
- Split workspace: a second main screen panel next to the main screen. Drag
  a main screen tab (for example Game) into it to see the game and the 3D
  editor at the same time. (Source: this fork)
- Live Runtime view: the Live toggle in the 2D and 3D toolbars makes the
  editor viewport show the running game while the editor camera stays free.
  The split workspace and this view are also proposed upstream in
  [godotengine/godot#125218](https://github.com/godotengine/godot/pull/125218).
  (Source: this fork)
- **Get NVIDIA DLSS...** in the menu bar installs the DLSS runtime: it
  explains each step, checks the download's SHA-256, installs the files
  next to the editor and offers to restart. (Source: this fork)
- The project manager warns, the first time this build opens a project,
  that the project may no longer work in official Godot afterwards.
  (Source: this fork)
- New projects default to the Vulkan driver on Windows, because the path
  tracer needs it. (Source: this fork)

### Engine core performance

These are on by default. Each measured change was judged against a build of
the same source without it (MSVC `template_release` benchmark builds,
i9-14900K), by rules written down before each series.

- mimalloc 2.5.5 is the engine allocator on Windows and Linux: the GDScript
  script test ran 25.3% faster than with the C runtime allocator (11 of 11
  rounds), with peak memory at most 5.5% higher. (Source: this fork)
- Faster String `%` formatting (`String::sprintf` and the `%` operator):
  the script test 12.6% faster, 11 of 11 rounds. (Source: this fork)
- Cheaper script calls on nodes: a GDScript notification early-out,
  validated calls for native property getters and setters, and a prefetch
  in the process loop. The scene script test is 9.4% faster, 11 of 11
  rounds. (Source: this fork)
- The BVH box tests (used by the Godot Physics 3D broad phase) read the sign
  bit directly: the 3D level's main thread is 17.9% faster, 5 of 5 rounds.
  (Source: this fork)
- 2D canvas culling on worker threads (Windows and Linux): an item with
  1,024 or more children has them culled in parallel chunks, merged in the
  original order. The bullets test is 8.5% faster, and its GDExtension
  version 9.7% faster, 5 of 5 rounds each. (Source: this fork)
- The GPU transfer staging buffers are freed only after a large scene is
  really unloaded, so there is no 128 MiB buffer churn in play: the 3D
  level's worst frame went from 20.7 to 7.9 ms. (Source: this fork)
- The engine checks the CPU's features once at startup; `--cpu-baseline`
  makes it use only the build's baseline code paths. (Source: this fork)
- Scene tree and nodes: groups, the children cache, Node3D transform
  propagation and the process loop were reworked inside the existing node
  structures, with the same API. At 100k nodes, scene instancing is 10.7x
  faster and node churn 11.4x. (Source: this fork)
- Core containers: lock-free RID ownership checks, one allocation per
  `HashSet`, a byte hash for String keys and SSE `DynamicBVH` volumes.
  (Source: this fork)
- The engine is built as C++20. The minimum compilers are GCC 11, Clang 14,
  Apple Clang 16 and Visual Studio 2022. (Source: this fork)

### PhysX 5 module

Select it in Project Settings > Physics > 3D > Physics Engine = `PhysX`.
Every standard 3D physics node keeps working. The module's own
documentation is in
[`modules/godot_physx/README.md`](modules/godot_physx/README.md).

- GPU rigid-body dynamics on NVIDIA GPUs (CUDA), with a fallback to the CPU
  solver. (Source: PhysX module)
- `PhysXParticleFluid3D` (GPU fluid), `PhysXGranular3D` (sand, gravel and
  snow), `PhysXCloth3D`, `PhysXSkinnedCloth3D` (cloth on animated
  characters), GPU soft bodies for the stock `SoftBody3D`, and
  `PhysXChunkEmitter3D` debris. (Source: PhysX module)
- `PhysXDestructible3D`: runtime mesh fracture with NVIDIA Blast, plus an
  editor fracture tool (right-click a MeshInstance3D or a mesh file, then
  **Fracture with Blast...**). (Source: PhysX module)
- `PhysXFlow3D` and `PhysXFlowEmitter3D`: NVIDIA Flow smoke, fire and dust.
  (Source: PhysX module)
- Active ragdolls: joint drives, through the `PhysX` singleton, that pull a
  ragdoll's joints toward an animated pose. (Source: PhysX module)
- Vehicles (`PhysXVehicle3D`, `PhysXMotorcycle3D`, `PhysXTank3D`), water
  (`PhysXWaterSurface3D`, an FFT ocean) and boats (`PhysXBuoyancy3D`,
  `PhysXBoat3D`). (Source: PhysX module)
- `PhysXFlowingWater3D` (experimental): water flowing over terrain, with
  `PhysXWaterSource3D` and `PhysXWaterBody3D`. Buoyant objects float
  whichever way up, and boats can follow a current
  (`PhysXBoat3D.follow_current`). (Source: PhysX module)
- `PXTGI3D` (experimental): global illumination traced against the physics
  shapes. Camera effects: `PhysXLensDirt3D`, `PhysXLensFlare3D` and
  `PhysXLightShafts3D`. (Source: PhysX module)
- `PhysXSkyAtmosphere3D`, a sky with a day and night cycle and fly-through
  clouds, and `PhysXMirror3D`. (Source: PhysX module)
- Hair (`PhysXGroom3D`), imported from Alembic files when the build has an
  Alembic SDK. (Source: PhysX module)
- Android arm64 builds (CPU) with Blast and Flow, and the Optimize Shaders
  editor tool. (Source: PhysX module)
- The SDK locations are SCons options of the module (`physx_sdk`,
  `physx_gpu`, `blast_sdk`, `flow_sdk`), so `custom.py` can set them.
  (Source: this fork)

### Build and export

- The Windows release editors and export templates are built with clang-cl
  (LLVM 23.1.7, ThinLTO). In this fork's compiler comparison, clang-cl
  ThinLTO was faster than MSVC on all 10 ranked workloads (0.66x to 0.90x
  of its time), with peak memory 9.6% to 13.0% higher; that comparison
  measured clang-cl 22.1.3 on an earlier tree. (Source: this fork)
- The Windows packages have GPU PhysX, built with CUDA 12.8.
  (Source: this fork)
- Windows export templates, standard and .NET. Exported games get the
  PhysX, Blast and Flow DLLs, and the DLSS files when the editor has them
  installed (export options `native_runtime/include_physx_libraries` and
  `native_runtime/include_nvidia_dlss`). (Source: this fork)
- Shader container format version 6, so shader caches from older builds are
  rejected instead of crashing D3D12 startup. (Source: this fork)
- The engine calls itself "Godot Community Edition". (Source: this fork)

### Fixes

- Linux (Wayland): the engine no longer hangs at exit when there is no
  display output
  ([godotengine/godot#123059](https://github.com/godotengine/godot/issues/123059),
  [#121413](https://github.com/godotengine/godot/issues/121413)).
  (Source: this fork)
- Text: a double free in the text server after more than 32 emoji runs.
  (Source: this fork)
- `--stall-watchdog <seconds>`: an opt-in watchdog that prints where the
  main loop or the shutdown stopped making progress. (Source: this fork)
- The RenderingDevice shuts down properly with the separate render thread.
  (Source: this fork)
- A ray tracing pipeline rebuild no longer frees its pipeline twice at exit.
  (Source: this fork)

## Compatibility

- **New export templates are required.** The engine's allocator changed;
  exported games get it only when they are exported with this build's
  templates.
- Projects opened in this build may no longer work in official Godot. The
  project manager warns the first time this build opens a project; back it
  up first if you want a working copy.
- The fork's core changes keep the public API, the GDExtension interface
  and script-visible behavior, and the GDExtension load check passed for
  0.12.0.
- NVIDIA's path tracer and DLSS work changed some script-visible API: a
  debug draw constant is now `DEBUG_DRAW_DLSS_RR_SPECULAR_MOTION_VECTORS`
  (same value, so saved scenes keep working),
  `RenderingServer.environment_set_pathtracing()` takes a seventh argument,
  `sky_shader_enabled`, `Viewport.RENDER_INFO_MAX` goes from 8 to 21, and
  `RenderingDevice` has new feature and enum values. Path-traced images are
  about 5% brighter.
- Path tracing is Vulkan only (on Windows and Linux). With D3D12, projects
  show a warning and render with rasterization.
- PhysX GPU dynamics are Windows only. Linux builds use CPU PhysX, Blast and
  Flow; the Linux builds (GCC and Clang) passed their builds, unit tests,
  smoke test and GDExtension load check for 0.12.0.
- DLSS users: run **Get NVIDIA DLSS...** again, for the Streamline SDK
  2.14.16 runtime.

## Building

Prebuilt editors and export templates are on the
[Releases page](https://github.com/Phreakyx/godot/releases). The Windows
release binaries are built with clang-cl (`use_llvm=yes lto=thin`);
development and test builds use MSVC. DLSS files are never included.

### Windows

- Visual Studio 2022 or newer (or Build Tools) with the "Desktop development
  with C++" workload, Python 3 with SCons (`python -m pip install scons`),
  Git and CMake. CUDA Toolkit 12.8 only for PhysX GPU dynamics.
- The D3D12 build dependencies, once:
  `python misc/scripts/install_d3d12_sdk_windows.py`.
- The PhysX SDK (with Blast and Flow; leave out `--gpu` for CPU only):
  ```
  python modules/godot_physx/misc/build_physx.py --gpu --blast --flow
  ```
  It prints the `physx_sdk=`, `blast_sdk=` and `flow_sdk=` options; put them
  into a `custom.py` at the repository root (SCons reads it on every run).
- The editor, from PowerShell or cmd (not Git Bash):
  ```
  python -m SCons platform=windows target=editor production=yes
  ```
  It lands in `bin\godot.windows.editor.x86_64.exe`, with the PhysX GPU,
  Blast and Flow DLLs copied next to it.

### Linux

Build the PhysX SDK with `build_physx.py` without `--gpu` (PhysX GPU dynamics
are Windows-only), put its options into `custom.py`, then run
`scons platform=linuxbsd target=editor production=yes`.

## Credits

- **[Diginaat](https://github.com/Diginaat)**, the original maintainer of this
  fork, who built it up to 0.10.3.
- **[Snesmocha](https://github.com/Snesmocha)** (mocha), for helping with
  this build's optimizations, and with the GPU and core engine improvements
  of 0.10.1.
- **[Wild Ox Studios](https://www.youtube.com/@WildOxStudios)**
  ([uno1982](https://github.com/uno1982)), for the PhysX 5 module (see
  [above](#physx-module-by-wild-ox-studios)).
- The Godot contributors and NVIDIA's RTX team, for the engine and the DLSS
  and path tracer branch this build is made from.

## Licenses

All components and their licenses are listed in
[**`THIRD_PARTY_LICENSES.md`**](THIRD_PARTY_LICENSES.md). In short:

- Godot Engine and this fork's changes: MIT, see [`LICENSE.txt`](LICENSE.txt)
  and [`COPYRIGHT.txt`](COPYRIGHT.txt).
- NVIDIA PhysX, Blast and Flow: BSD-3-Clause, see
  [`modules/godot_physx/PHYSX-LICENSE.md`](modules/godot_physx/PHYSX-LICENSE.md)
  and [`misc/dist/licenses/`](misc/dist/licenses/) (Blast also uses Boost and
  V-HACD, licenses there too).
- NVIDIA Streamline SDK headers: MIT, see
  [`thirdparty/streamline/LICENSE.txt`](thirdparty/streamline/LICENSE.txt).
- NVIDIA DLSS, Reflex and the Streamline runtime DLLs: **not included**.
  They're under NVIDIA's own license terms, which come with the
  [SDK download](https://github.com/NVIDIA-RTX/Streamline/releases/tag/v2.14.16).
- Microsoft DirectX Agility SDK (`D3D12Core.dll`, `d3d12SDKLayers.dll`, in the
  release zips only): Microsoft DirectX license, see
  [`misc/dist/licenses/`](misc/dist/licenses/).

This fork is not affiliated with or endorsed by the Godot Foundation or
NVIDIA. For general Godot documentation, see
[docs.godotengine.org](https://docs.godotengine.org), and for the upstream
project README, see
[godotengine/godot](https://github.com/godotengine/godot#readme).
