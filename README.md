# Godot Engine with Optimization Patches, DDGI, NVIDIA DLSS, path tracing and PhysX 5

<p align="center">
  <a href="https://godotengine.org">
    <img src="misc/logo/logo_outlined.svg" width="300" alt="Godot Engine logo">
  </a>
</p>

This is a fork of [Godot Engine](https://github.com/godotengine/godot) that
tracks Godot's releases (currently Godot 4.8-stable) instead of `master`. It
combines Godot with NVIDIA's path tracer and DLSS branch and the PhysX 5
module by Wild Ox Studios, fixes the conflicts between them, and adds its own
renderer, engine core and editor work. It lives at
[Phreakyx/godot](https://github.com/Phreakyx/godot). All credit for the
imported features goes to their authors; see [Thanks](#thanks).

## Overview

- **Path tracing and DLSS:** NVIDIA's real-time path tracer with DLSS Ray
  Reconstruction, and DLSS Super Resolution, Frame Generation and Reflex
  through Streamline (the DLSS files are installed separately).
  [More](#path-tracer-and-dlss)
- **Global illumination and reflections:** `DDGIVolume` for ray traced
  dynamic global illumination, planar reflections and automatic reflections.
  [More](#global-illumination-and-reflections)
- **Large worlds:** meshes drawn from a GPU instance table with GPU culling
  and HZB occlusion, cluster LOD with streaming, far-field voxels and GPU
  grass. [More](#gpu-driven-geometry-lights-and-shadows)
- **Shorter shader compile stalls:** scene shader variants compile when a
  feature is first used, and each material skips the variants it can't draw
  with. [More](#shader-and-pipeline-compilation)
- **A faster engine core:** reworked scene tree, containers, allocator,
  string formatting, script calls and 2D culling. Up to 65.9x faster than
  official Godot 4.8-stable (instancing 100,000 nodes); see the
  [comparison](#against-official-godot-48-stable).
  [More](#engine-core-performance)
- **PhysX 5 module:** GPU rigid bodies, fluid, cloth, destruction with Blast,
  smoke and fire with Flow, vehicles, water and boats.
  [More](#physx-5-module)
- **Weather and wind:** native wind, weather types, rain and wet surfaces.
  [More](#weather-and-wind)
- **Level streaming:** `LevelStreamer3D` loads and unloads scene cells in the
  background. [More](#level-streaming)
- **Editor:** a split workspace with a Live Runtime view, the Modern Compact
  theme, and an installer for the DLSS files. [More](#editor)
- **Compatibility:** the fork's core changes keep Godot's public API, the
  GDExtension interface and script-visible behavior; NVIDIA's path tracer
  work changes some script-visible API. [More](#compatibility)

## Against official Godot 4.8-stable

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="misc/readme/fork-vs-official-4.8-stable-dark.svg">
  <img src="misc/readme/fork-vs-official-4.8-stable-light.svg" width="960" alt="Chart: 15 results where Godot Community Edition 0.12.0 is faster than official Godot 4.8-stable in both the editor and the exported game, from 1.15x to 65.9x, on a log scale.">
</picture>

Both sides were run as shipped: the official 4.8-stable editor and release
export template against this fork's 0.12.0 editor and release export
template, with each side's game exported by its own editor. So the
comparison includes the compilers (official: MinGW GCC 16.1; fork: clang-cl,
LLVM 23.1.7, ThinLTO), not only the fork's changes. Each result is the median
of 5 rounds (11 for the short tests) after one discarded cold round, with the
two sides alternating, on an i9-14900K pinned to its P-cores, an RTX 4080
SUPER and Windows 11, on 2026-12-12.

From its median frame time, the 2D bullet hell test runs at 129 to 250 fps
(official to fork) in the editor and 185 to 305 fps in the exported game; its
GDExtension version at 146 to 267 fps and 214 to 329 fps. Every result is in
[Benchmark results](#benchmark-results).

In the PhysX example project, the GI courtyard night scene with PXTGI runs at
711 to 757 fps on D3D12 and 688 to 763 fps on Vulkan (Wild Ox Studios' own
PhysX build to this fork), with each editor running the scene at 1920x1080
with vsync off, the median of 3 rounds of 30 s, on 2026-12-14. Wild Ox's build
is their 0.4.0-beta release, on Godot 4.8-stable like this fork.

## Community

The maintainer and the community discuss new features on the
[Wild Ox Studios Discord](https://discord.com/invite/JTBBm5bzUP).

## What 0.12.1 is made of

| Part | Version |
| --- | --- |
| Godot | 4.8-stable ([`6b1d9928da`](https://github.com/godotengine/godot/commit/6b1d9928daae3867beddb1110a99468b4b09cf34)) |
| NVIDIA path tracer and DLSS | [NVIDIA-RTX/godot](https://github.com/NVIDIA-RTX/godot) `nvidia-pt-dlss-dev` up to [`1dd330f7a5`](https://github.com/NVIDIA-RTX/godot/commit/1dd330f7a5) (this includes everything on `nvidia-pt-dlss` up to `49a825dc52`) |
| NVIDIA Streamline SDK | 2.14.16 (DLSS, Ray Reconstruction, Frame Generation, Reflex; runtime installed separately) |
| PhysX 5 module (Wild Ox Studios) | 0.4.0-beta ([`4.8-physx-0.4.0-beta`](https://github.com/uno1982/godot/releases/tag/4.8-physx-0.4.0-beta), `990501ccc4`) plus the 2 module commits after it, up to [`3d695b24cb`](https://github.com/uno1982/godot/commit/3d695b24cb) (2026-12-12, the head of [uno1982/godot](https://github.com/uno1982/godot/tree/feature/physx5-module) `feature/physx5-module`) |
| NVIDIA PhysX SDK | 5.10.0 (tag `ovphysx-0.5.11`), built with clang-cl (LLVM 23.1.7) on Windows; GPU dynamics (Windows x64) built with CUDA 12.8 |
| NVIDIA Blast / Flow | Blast 5.0.6, Flow 2.2.0 |
| Engine allocator | mimalloc 2.5.5 (Windows and Linux) |
| Windows compiler | clang-cl, LLVM 23.1.7, ThinLTO (x64 and arm64) |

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

Prebuilt editors and export templates are on the
[**Releases page**](https://github.com/Phreakyx/godot/releases): Windows x64
(standard and .NET), Linux x64 (standard and .NET), Windows arm64 and
Linux arm64, plus export templates for Android (arm64), macOS (universal) and
iOS (arm64). DLSS and GPU PhysX need Windows x64 and an NVIDIA GPU. The other
platforms have CPU PhysX; Windows arm64 has no Blast or Flow, and macOS and
iOS have no Flow.
Each release names the Godot version it's based on and this build's own
version: `godot4.8-stable-physx-pt-v0.12.1` is build 0.12.1, on Godot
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

**Android:** the PhysX module supports Android arm64 (CPU PhysX, Blast and
Flow). This release ships Windows packages only, and this fork has not built
or tested Android yet. For Android, build the engine and the export templates
from source; see
[`modules/godot_physx/README.md`](modules/godot_physx/README.md#android-arm64-cpu-only),
section "Android (arm64, CPU only)".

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

## Benchmark results

Official Godot 4.8-stable (the official downloads, built with MinGW GCC 16.1)
against Godot Community Edition 0.12.0 (the release binaries, built with
clang-cl, LLVM 23.1.7, ThinLTO), both as shipped. The exported game is each
side's release export template running a game exported by that side's own
editor. Machine: i9-14900K, benchmarks pinned to its P-cores, RTX 4080 SUPER,
Windows 11, 2026-12-12. Each value is the median of 5 rounds (11 for the
short tests) after one discarded cold round, with the two sides alternating.

- The ratio is official / fork. Above 1, the fork is faster or uses less
  memory.
- "equal" means the difference is within that row's noise floor.
- Metric names: `_p50` is the median, `_p95` and `_p99` are percentiles,
  `_max` is the worst value, `_ms` is milliseconds, and `peak_ws_mb` is the
  peak working set in MB.

| Workload | Metric | Editor, official / fork | Editor result | Exported game, official / fork | Exported game result |
| --- | --- | --- | --- | --- | --- |
| `scene:instance:10000` | `frame_ms_p50` | 21.96 / 3.907 ms (5.62x) | fork faster | 18.31 / 3.307 ms (5.54x) | fork faster |
| `scene:instance:10000` | `peak_ws_mb` | 118 / 161 MB (0.73x) | official better | 97 / 109 MB (0.89x) | official better |
| `scene:instance:100000` | `frame_ms_p50` | 2682.9 / 42.51 ms (63.1x) | fork faster | 2458.3 / 37.29 ms (65.9x) | fork faster |
| `scene:instance:100000` | `peak_ws_mb` | 272 / 293 MB (0.93x) | official better | 233 / 237 MB (0.98x) | equal |
| `scene:churn:10000` | `frame_ms_p50` | 0.914 / 0.185 ms (4.94x) | fork faster | 0.720 / 0.145 ms (4.97x) | fork faster |
| `scene:churn:10000` | `peak_ws_mb` | 118 / 162 MB (0.73x) | official better | 98 / 110 MB (0.88x) | official better |
| `scene:churn:100000` | `frame_ms_p50` | 96.30 / 2.627 ms (36.7x) | fork faster | 78.86 / 1.943 ms (40.6x) | fork faster |
| `scene:churn:100000` | `peak_ws_mb` | 312 / 310 MB (1.00x) | equal | 270 / 254 MB (1.06x) | fork lower |
| `scene:reparent:10000` | `frame_ms_p50` | 0.076 / 0.047 ms (1.62x) | fork faster | 0.045 / 0.039 ms (1.15x) | fork faster |
| `scene:reparent:10000` | `peak_ws_mb` | 114 / 161 MB (0.71x) | official better | 94 / 109 MB (0.86x) | official better |
| `scene:script:10000` | `frame_ms_p50` | 1.938 / 0.733 ms (2.64x) | fork faster | 1.257 / 0.575 ms (2.19x) | fork faster |
| `scene:script:10000` | `peak_ws_mb` | 116 / 162 MB (0.72x) | official better | 96 / 110 MB (0.87x) | official better |
| `script:script` | `frame_ms_p50` | 2.398 / 1.465 ms (1.64x) | fork faster | 1.875 / 1.174 ms (1.60x) | fork faster |
| `script:script` | `peak_ws_mb` | 118 / 165 MB (0.72x) | official better | 97 / 110 MB (0.87x) | official better |
| `script:nodes` | `frame_ms_p50` | 2.572 / 1.287 ms (2.00x) | fork faster | 1.894 / 1.076 ms (1.76x) | fork faster |
| `script:nodes` | `peak_ws_mb` | 144 / 195 MB (0.74x) | official better | 122 / 138 MB (0.89x) | official better |
| `script:instance` | `frame_ms_p50` | 4.898 / 2.952 ms (1.66x) | fork faster | 4.500 / 2.526 ms (1.78x) | fork faster |
| `script:instance` | `peak_ws_mb` | 111 / 156 MB (0.71x) | official better | 90 / 103 MB (0.87x) | official better |
| `level` | `main_ms_p50` | 2.195 / 2.172 ms (1.01x) | equal | 2.060 / 2.069 ms (1.00x) | equal |
| `level` | `instance_ms` | 83.59 / 60.80 ms (1.37x) | fork faster | 69.93 / 49.73 ms (1.41x) | fork faster |
| `level` | `load_ms` | 525.0 / 435.9 ms (1.20x) | fork faster | 512.6 / 417.1 ms (1.23x) | fork faster |
| `level` | `peak_ws_mb` | 2624 / 1719 MB (1.53x) | fork lower | 2592 / 1647 MB (1.57x) | fork lower |
| `level` | `render_cpu_ms_p50` | 1.397 / 1.384 ms (1.01x) | equal | 1.316 / 1.317 ms (1.00x) | equal |
| `level` | `main_ms_p99` | 2.377 / 2.358 ms (1.01x) | equal | 2.261 / 2.241 ms (1.01x) | equal |
| `level` | `first_frame_ms` | 347.5 / 226.0 ms (1.54x) | fork faster | 349.5 / 218.7 ms (1.60x) | fork faster |
| `level` | `main_ms_p95` | 2.309 / 2.280 ms (1.01x) | equal | 2.175 / 2.168 ms (1.00x) | equal |
| `level` | `render_cpu_ms_p95` | 1.980 / 1.959 ms (1.01x) | equal | 1.894 / 1.865 ms (1.02x) | equal |
| `level` | `gpu_ms_p50` | 2.252 / 2.330 ms (0.97x) | equal | 2.247 / 2.329 ms (0.96x) | equal |
| `level` | `wall_ms` | 6120.4 / 5769.7 ms (1.06x) | equal | 5903.2 / 5548.0 ms (1.06x) | equal |
| `level` | `frame_ms_p50` | 4.698 / 4.578 ms (1.03x) | equal | 4.390 / 4.366 ms (1.01x) | equal |
| `level` | `frame_ms_p99` | 6.374 / 6.467 ms (0.99x) | equal | 5.976 / 6.057 ms (0.99x) | equal |
| `level` | `frame_ms_max` | 8.005 / 9.453 ms (0.85x) | official better | 7.631 / 9.166 ms (0.83x) | official better |
| `level` | `main_ms_max` | 3.247 / 3.449 ms (0.94x) | equal | 2.970 / 3.128 ms (0.95x) | equal |
| `bullets` | `frame_ms_p50` | 7.763 / 4.006 ms (1.94x) | fork faster | 5.401 / 3.280 ms (1.65x) | fork faster |
| `bullets` | `peak_ws_mb` | 557 / 624 MB (0.89x) | official better | 525 / 556 MB (0.94x) | official better |
| `bullets` | `frame_ms_p99` | 8.782 / 4.521 ms (1.94x) | fork faster | 6.250 / 3.606 ms (1.73x) | fork faster |
| `bullets` | `frame_ms_max` | 9.780 / 5.387 ms (1.82x) | fork faster | 7.000 / 3.793 ms (1.85x) | fork faster |
| `bullets` | `render_cpu_ms_p50` | 0.638 / 0.435 ms (1.47x) | fork faster | 0.598 / 0.393 ms (1.52x) | fork faster |
| `bullets` | `physics_ms_p50` | 0.322 / 0.161 ms (2.00x) | fork faster | 0.285 / 0.217 ms (1.31x) | fork faster |
| `bullets` | `alive_min` | 5100 / 5100 (1.00x) | equal | 5100 / 5100 (1.00x) | equal |
| `bullets:native` | `frame_ms_p50` | 6.833 / 3.747 ms (1.82x) | fork faster | 4.663 / 3.042 ms (1.53x) | fork faster |
| `bullets:native` | `peak_ws_mb` | 558 / 624 MB (0.89x) | official better | 527 / 557 MB (0.95x) | official better |
| `bullets:native` | `frame_ms_p99` | 7.790 / 4.169 ms (1.87x) | fork faster | 5.301 / 3.354 ms (1.58x) | fork faster |
| `bullets:native` | `frame_ms_max` | 8.192 / 4.477 ms (1.83x) | fork faster | 5.803 / 3.512 ms (1.65x) | fork faster |
| `bullets:native` | `render_cpu_ms_p50` | 0.626 / 0.463 ms (1.35x) | fork faster | 0.602 / 0.422 ms (1.43x) | fork faster |
| `bullets:native` | `physics_ms_p50` | 0.320 / 0.164 ms (1.95x) | fork faster | 0.267 / 0.220 ms (1.21x) | fork faster |
| `bullets:native` | `alive_min` | 5100 / 5100 (1.00x) | equal | 5100 / 5100 (1.00x) | equal |
| `editor_startup` | `wall_ms` | 1545.6 / 1372.6 ms (1.13x) | fork faster | n/a (editor only) | n/a (editor only) |
| `editor_startup` | `peak_ws_mb` | 662 / 751 MB (0.88x) | official better | n/a (editor only) | n/a (editor only) |
| `editor_startup` | `main_start_ms` | 319.6 / 306.1 ms (1.04x) | equal | n/a (editor only) | n/a (editor only) |
| `editor_startup` | `first_scan_ms` | 20.55 / 19.58 ms (1.05x) | equal | n/a (editor only) | n/a (editor only) |

`level` `frame_ms_max`: in this series both sides shared the level's Vulkan
pipeline cache file, which the driver could fully reuse only for the official
build. Measured again with each side's own caches, the two were equal (8.0 /
7.9 ms in the editor, 7.6 / 7.7 ms in the exported game).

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

## Thanks

- The Godot developers and contributors, for the engine this fork is built
  on.
- NVIDIA's RTX team, for the path tracer, DLSS and Streamline work.
- **[Wild Ox Studios](https://www.youtube.com/@WildOxStudios)**
  ([uno1982](https://github.com/uno1982)), for the PhysX 5 module (see
  [above](#physx-module-by-wild-ox-studios)).
- **[Diginaat](https://github.com/Diginaat)**, the original maintainer of this
  fork, who built it up to 0.10.3.
- **[Snesmocha](https://github.com/Snesmocha)** (mocha), for helping with
  this build's optimizations, and with the GPU and core engine improvements
  of 0.10.1.
- The third-party libraries this fork adds:
  - [mimalloc](https://github.com/microsoft/mimalloc) (MIT), the engine
    allocator.
  - [xxHash](https://github.com/Cyan4973/xxHash) (BSD-2-Clause) and
    [wyhash](https://github.com/wangyi-fudan/wyhash) (Unlicense), for hashing
    String keys.
  - [FastNoise](https://github.com/electronicarts/fastnoise) by Electronic
    Arts (BSD-3-Clause).
  - [Atkinson Hyperlegible Next](https://github.com/googlefonts/atkinson-hyperlegible-next)
    (OFL-1.1), the editor's UI font.
  - [NVIDIA Streamline SDK](https://github.com/NVIDIA-RTX/Streamline) headers
    (MIT).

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
