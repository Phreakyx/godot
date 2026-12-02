---
type: Finding
title: Sync to Godot 4.8-rc1, PhysX module 68d83dbee5, NVIDIA N5/N6/N8 and the diginaat intake (2026-12)
description: The mid-milestone sync of Phase 3.2 (user decision 2026-12-02); 4.8-rc1 merged with three combined conflicts, PhysX module updated with three master adaptations, NVIDIA N5, N6 and N8 ported, 52 diginaat commits taken as nine grouped commits; final MSVC run 1612/1612 with 9 skipped, Fork 100/100, smoke passes. The scene and core perf group (D-02) was reverted after the code review (GDExtension property get and set broken); 1611/1611 after the revert.
tags: [sync, upstream, physx, nvidia, diginaat, testing, phase-3.2]
status: stable
generated: { by: claude_code/claude-opus-5-5, at: 2026-12-02T19:51:24Z }
---

# What was taken

| Source | Before | Taken | How |
| --- | --- | --- | --- |
| Godot upstream | `b070e63b16` (4.8-beta4) | `7c97c29779` (4.8-rc1, godot-builds tag `4.8-rc1`, "Built from commit" of that release; 154 commits, 76 of them upstream's own PR merges) | `--no-ff` merge `11d1001d21`, second parent `7c97c297793ce4711679491d34693a5719a79ebe` |
| PhysX module (uno1982/godot `feature/physx5-module`) | `1302f909ca` | `68d83dbee5` (41 module commits, 108 files) | 3-way patch, commit `fbc61b893e` |
| NVIDIA-RTX/godot `nvidia-pt-dlss` | `49a825dc52` (N1, N2 taken) | `49a825dc52` (no change), groups N8, N6, N5 | three `NVIDIA:` commits, `684b665f5b`, `90f9f88191`, `18d427c09b` (see [NVIDIA](#nvidia)) |
| diginaat (former maintainer's fork, active again) | `13e860dfbe` checked, nothing taken | `dev` `e385c9795d`: 52 of 82 own commits, 48 after the D-02 revert | nine `diginaat:` group commits, `6bb485f26c` to `b06ed5360c`; the last one reverted by `780313e185` (see [diginaat](#diginaat) and [after the review](#after-the-review)) |

The sync ran mid-milestone by user decision (2026-12-02), against the
"When" line of the sync policy, so Phase 3.3 judges the allocator on the
synced tree and can build official 4.8-rc1 as its reference. The noise
floors carry over: the [benchmark protocol](/tooling/benchmark-protocol.md)
re-measures them only after a compiler, BIOS, microcode or major OS
change, and every series has its own same-source control.

All six heads were fetched on 2026-12-02 and matched the research pins:
upstream `master` `8bcb7986fa` (not taken; `7c97c29779` is an ancestor),
`nvidia-pt-dlss` `49a825dc52`, physx `68d83dbee5`, diginaat `dev`
`e385c9795d`, `nvidia-dlss-physx` `04212e1898`, `module/osc-gi`
`e30b46da00`. The procedure is in [CUSTOM_BUILD.md](../../CUSTOM_BUILD.md);
the sync state log there has the row and the diginaat line.

Read the single-merge rule as first-parent: `git rev-list --merges`
over the sync counts 77 (upstream's PR merges come with the snapshot);
`--first-parent --merges` counts 1.

# Conflicts and how they were combined

The merge stopped on exactly the three predicted files
(`git merge-tree --write-tree --name-only HEAD^1 HEAD^2` lists the same):

* `modules/text_server_adv/script_iterator.cpp`: upstream `4b77d45566`
  landed the copy-on-grow `memcpy` of the emoji and bracket stacks, one of
  the fork's two allocator-audit fixes. Upstream's two lines taken; the
  fork's emoji-stack reset after `memfree` kept. The file differs from
  upstream by those 4 lines (see the [allocator audit](/project/allocator-audit.md)).
* `servers/rendering/renderer_rd/forward_clustered/render_forward_clustered.cpp`:
  the fork moved the upscaling block into `_render_3d_upscaling()`;
  upstream's only change in the hunk was the MetalFX jitter fix
  (`9e32f75356`), ported by hand into the fork's MetalFX Temporal block
  (`taa_jitter * Vector2(rb->get_internal_size()) * 0.5f`).
* `thirdparty/README.md`: both basis_universal patches listed. The fork's
  `0007-enum-to-int32.patch` (C++20) and upstream's
  `0007-unused-value.patch` keep their names on purpose; a renumber would
  conflict at every later sync.

`version.py` went from beta to rc. Before the build, the 348 objects of the
48 files that include `core/version.h` were deleted in every build flavor
(see [version name change](/mistakes/version-name-incremental-build.md));
all binaries print `4.8.rc.custom_build.*`.

Later conflicts, each combined hunk by hunk:

* PhysX: `modules/godot_physx/flow/physx_flow_3d.cpp`, resolved as
  `PS3DE::BODY_STATE_LINEAR_VELOCITY` with upstream's spelling.
* N5: `servers/rendering/renderer_rd/effects/dlss.cpp`. NVIDIA's null
  `render_token` return and duplicated-constants warning taken; the
  fork's earlier token code (re-fetch, `constants_frame`,
  `constants_set` and their comment) removed as dead and racy.
* diginaat DDGI fixes: `devtools/test/smoke.ps1`. This fork's PhysX run
  order kept (the editor run first writes the class cache), diginaat's
  first-run import step left out, `--disable-vsync` on both PhysX runs,
  the 1% flicker limit taken.
* diginaat geometry and adaptive VRS: `servers/rendering/rendering_server.cpp`,
  two adjacent setting lines; both kept.
* diginaat PowerShell fix: `devtools/build/build.ps1`. The `Continue`
  error preference placed right before this fork's Python/SCons call.
* diginaat level streaming: `8d1f37b2e8`'s
  `tests/core/templates/test_hash_set.cpp` hunk left out, a silent
  duplicate of the fork's own GCC fix.
* Hub docs (kb indexes, `docs/renderer/MEMORY.md`, `roadmap.md`,
  `docs/optimization/`) were written by hand from diginaat's final lines:
  the per-commit hunk chains conflicted on nearly every commit.

# Fork-owned core files that merged without conflict

Reviewed with `git diff HEAD^1 HEAD` on the merge: `core/input/input.cpp`
is the only file in "Diverged core files" that upstream also changed.
Upstream adds `drag_event->set_window_id(mm->get_window_id());`; the F13
Streamline PC-latency ping is untouched.

Other fork rules hold after every step: `CONTAINER_VERSION` 6,
`SCENE_DATA_FLAGS_USE_DEPTH_FOG` at bit 9, 10 `ray_query_features` lines
in the Vulkan driver, the GPU geometry defaults on, `rendering/vrs/mode` 0.

# PhysX module

New in `1302f909ca..68d83dbee5`: Android arm64 builds with Blast and Flow,
`PhysXSkyAtmosphere3D` and `PhysXCloudShadowEffect`, `PhysXMirror3D`,
`PhysXFlowPointEmitter3D`, an XR fluid surface, area polling and step
statistics.

Adaptations to master: `PS3DE::BODY_MODE_KINEMATIC` in
`godot_physx_body_3d.cpp`, `Color::operator[]` in
`physx_sky_atmosphere_3d.cpp`, and the `node_3d_editor_viewport.h` include
there (`Node3DEditorViewport` moved out of `node_3d_editor_plugin.h`). The
local changes (`get_opts()`, `generator="ninja"`, `use_global_wind`)
survived. The desktop presets, `PHYSX_REPO` and `PHYSX_REF`
(`ovphysx-0.5.11`) are unchanged, so the SDKs were not rebuilt.

Overlaps, noted only (the module is vendored whole): `PhysXSkyAtmosphere3D`
does what the weather module's sky does ([WEATHER.md](../../WEATHER.md)),
and `PhysXMirror3D` what `PlanarReflector3D` does
([REFLECTIONS.md](../../REFLECTIONS.md)). A project should use one of each
pair.

# Build and tests

Every step and group (merge, PhysX, N8, N6, N5, nine diginaat groups) got
an MSVC editor build and `devtools/test/smoke.ps1` before the next one
(D-09). No group failed.

| Run | Commit | Test cases | Failed | Skipped |
| --- | --- | --- | --- | --- |
| Phase 3.1 final | `0985a8eaeb` | 1597 | 0 | 9 |
| post-merge 4.8-rc1 | `11d1001d21` | 1599 | 0 | 9 |
| Phase 3.2 final | `b06ed5360c` | 1612 | 0 | 9 |
| Phase 3.2 after revert | `e4b3e325fd` | 1611 | 0 | 9 |

* +2 at the merge: upstream's `[Span] Floating-point equality` for float
  and double.
* +13 at the end: 7 `[GlyphHull]` (N8), 4 `[SceneTree][LevelStreaming]`
  (level streaming), 1 `[SceneTree][Node3D]` global transforms of long
  chains (scene and core perf), 1 `[GPUInstanceSlots]` capacity shrink
  (GPU instances group).
* -1 after the revert: the `[SceneTree][Node3D]` case went with its group
  (302 fewer assertions, 617762).
* `--test-case="*Fork*"`: 100/100 in the tests and the dev tests build,
  after the merge and at the end. The emoji-run case of the allocator
  audit still passes.
* Smoke at the end: PhysX editor and game, path tracer on Vulkan, DDGI
  interior. DDGI interior `flicker_px` was 8.25% to 18.89% in the smokes
  before the diginaat DDGI fixes (the same binary family swung between
  those values) and 0.00% to 0.02% after the render-graph fence
  (`81911bd763`).
* The scene and core perf group added two MSVC warnings in diginaat's code
  (`node_3d.cpp` C4834, `scene_tree.cpp` C4458), left as they were so
  Phase 3.3 would measure the code as diginaat wrote it. They fail the
  `dev_mode=yes` (werror) CI builds and went with the group's revert.

See the [unit-test baseline](/project/unit-test-baseline.md).

# NVIDIA

`nvidia-pt-dlss` did not move. The groups come from the same tree diff
`135dff3887..49a825dc52` as the 2026-11 intake
([fork-sync-2026-11](/project/fork-sync-2026-11.md)).

| Group | What | Outcome |
| --- | --- | --- |
| N1 | Windows crash handler, backtrace API | Ported 2026-11 (`c940f8c0ba`) |
| N2 | Faster editor filesystem scan | Ported 2026-11 (`bdb3398d56`) |
| N3 | Lock-free `RID_Alloc::owns()` on every CPU | Skipped (duplicates D012) |
| N4 | `.gitignore` of hidden root folders | Skipped |
| N5 | DLSS: Reflex with DLSS-G, render size clamped to a DLSS quality mode, per-draw frame tokens, DLSS-G status log | Ported, `18d427c09b`, with its hunks of the N17 files (`rendering_server_default.*`, `renderer_viewport.cpp`) and without the N17 specular rename. The DLSS path is untested here: smoke has no Streamline DLLs (D-06) |
| N6 | `Camera3D` interpolated getters (5 bound methods) | Ported, `90f9f88191` |
| N7 | Shader language billboard and RT render modes | Deferred to the 4.8-stable sync |
| N8 | Label3D glyph hulls | Ported, `684b665f5b`; accepted on its 7 test cases and smoke, no screenshot pair (D-07) |
| N9-N17 | Volumetric fog sampling (`thirdparty/fast_noise`), PT fog, PT decals, PT materials, PT dynamic geometry, RenderingDevice changes, shadow renderers, RT validation, the PT core rewrite | Deferred to the 4.8-stable sync |

The deferred groups are re-inventoried there against NVIDIA's head at
that time (D-08). None of N5, N6 or N8 touches `core/` or `main/`.

# diginaat

diginaat's fork is active again (2026-11). Of its 82 own non-merge commits
on `dev`, 52 were taken as nine group commits in this order, each authored
by the identity of its last code commit, with every source SHA in the
body and no copied co-author trailer. The last group (D-02) was reverted
after the code review, so 48 stay, as eight groups
([after the review](#after-the-review)).

| Group | Source commits | What | Outcome |
| --- | --- | --- | --- |
| DDGI fixes | 6 (`9c13aba514` .. `647923e4c8`) | Reflection-probe leak in headless runs, scroll modulo, Low preset, render-graph fence after DDGI, `ddgi/brightness_clamp` | `6bb485f26c` |
| Geometry and occlusion | 12 (`d2b8f81716` .. `ab0c8b779b`) | HZB for CPU-list meshes, `MeshInstance3D.cluster_lod`, two-pass depth occlusion, compact CLOD commands with `draw_list_draw_indirect_count()`, CLOD in shadow passes | `83ba8e1d70` |
| Adaptive VRS | `c3a59a9f6d` `759613f102` `b489d1ea23` | `VIEWPORT_VRS_ADAPTIVE` (off by default, D042), D3D12 attachment VRS fix | `a9b63106b2` |
| Lights and shadows | 4 (`d8774ee16b` .. `9ea56b2b87`) | Nearest lights over the cap, cluster buffer sized per frame, directional receiver culling, faster light fill | `c2b82e0529` |
| TLAS reuse and skinning | `22853c28c9` `a34190ece3` | TLAS skipped in static frames, skeleton-space bone AABBs | `29de7f10a5` |
| GPU instances, VRAM and HZB | 18 (`f2d842e5b2` .. `957eff26cf`) | Smaller ubershader pipelines, half-resolution HZB with four levels per dispatch, buffers with an eighth of headroom and shrunk after unload, instance data in the scene shader, previous-transform side table | `72950a08e3` |
| Level streaming | `b39ed6129f` `8d1f37b2e8` | `modules/level_streaming`, export hook `get_runtime_dependencies()` | `115254cbc6` |
| PowerShell 5.1 build | `25a943b080` | Native stderr no longer stops `build.ps1`; AccessKit in setup | `fe45fddfbd` |
| Scene and core perf (D-02) | 5 (`003c409f49` `073e8b1a08` `5a4506bd9f`, docs `ee2f09e71c` `2621240f39`) | Native properties through validated calls, GDScript notification early-out, process-loop prefetch, dirty global transforms in a loop | `b06ed5360c`, last; reverted by `780313e185` after review: GDExtension property get and set crash in release templates (CR-01), Variant-typed GDExtension setters get a raw value pointer (CR-02) |

Not taken: `osc_gi` (17 commits on `dev` plus `e30b46da00` on
`module/osc-gi`; deferred while it moves, its own phase if wanted); D041
`1b4a9bfdbf` (cluster LOD off by default; this fork keeps D035, recorded
in `knowledge/TECHNICAL_DECISIONS.md`), while D042 (adaptive VRS off) is
taken; diginaat's upstream merge `94fc09c62d` (inside 4.8-rc1); its PhysX
update `ca9be074b1` (superseded by `68d83dbee5`); the stock 4.7.2
comparison (`907a1d9ad9`, `3dccf626c2`, `856595674a`); the README and
upload commits; the `light_bench`, `skin_bench` and `shadow_clod_bench`
drivers (`bench.py` stays the only benchmark driver;
`misc/skin_bench_project` came in as a scene). Taken docs that named the
stock comparison keep their numbers and say it was not taken.

New settings came in as shipped (D-13): `mesh_occlusion/enabled`,
`mesh_occlusion/two_pass`, `multimesh_gpu_culling/occlusion_two_pass`,
`gpu_instances/occlusion_two_pass`, `cluster_lod/compact_commands`,
`cluster_lod/shadows` and `directional_shadow/receiver_culling` on;
`cluster_lod/shadow_error_texels` 1.0, `ddgi/brightness_clamp` 0.1,
`vrs/adaptive_threshold` 0.1. `cluster_lod/mesh_instance_default` stays
false: `git grep -n "generate_cluster_lods" -- scene/3d servers` printed
nothing before the geometry group, so no mesh was cooked at enter tree
and off keeps the old behavior. No existing default changed; cluster LOD
stays on.

The forest pixel tests had gone stale: at the pre-intake tree
`forest.ps1` and `forest_map.ps1` failed their GPU stage-count checks
(their pixel checks passed). Since 0.10.1 (D034) `gpu_instances/occlusion`
builds the same HZB under the "Mesh CLOD HZB" label and MultiMesh HZB
occlusion keeps fully visible instances in the cull, and the "disabled"
modes did not turn those off; nothing ran the scripts until this sync.
diginaat's `67bf618001` fixed `forest_map`'s disabled mode; `forest.gd`
was fixed in the geometry group commit (source view without mesh and GPU
path occlusion, `shadow_error_texels` pinned to 0, MultiMesh cull expected
in the fully visible view). Both pass after the intake. The last part left
the fully visible view's cull check dead (it only counted with MultiMesh
occlusion off, which is on by default); `e4b3e325fd` pins
`multimesh_gpu_culling/occlusion` off in that view instead, so a cull
dispatch there fails again (WR-05). The rule is in
[the stale pixel tests mistake](/mistakes/pixel-tests-stale-after-default-change.md).

# Images (D-11)

Before sets (A/A pair, editor at `18d427c09b`) and after set (editor at
`b06ed5360c`): DDGI interior, 8 `forest` and 8 `forest_map` day images,
compared with `devtools/test/image_diff.py` (over8 = share of pixels that
differ by more than 8).

* `forest`: all 8 bit-identical, A/A and before/after.
* DDGI interior: before/after 15.1% over8, below the A/A pair's 24.3% (the
  interior's probe noise before the fence): same.
* `forest_map` day 2, 3 and 6: before/after 1.1%, 1.5% and 2.0%, within
  their A/A 1.0%, 4.8% and 2.2%: same.
* `forest_map` day 0, 1, 4, 5 and 7: changed (before/after 0.14% to 0.72%
  over A/A 0.03% to 0.14%), confirmed by a second after set. Split into
  the HUD panel and the scene: the panel's live statistics text changes
  (day 7: draws 2431 to 3001, CLOD groups 547 to 942, HZB-rejected groups
  56 to 132, GPU 2.10 to 1.33 ms); the scene outside it changes in at most
  0.24% of pixels, sparse single pixels on distant foliage and shadow
  edges where the A/A pair has its own speckle. Explained by CLOD in
  shadow passes (geometry group), receiver culling (lights and shadows)
  and the fused HZB reduce (GPU instances group). No object, shape or
  lighting change in a side-by-side look; no group reverted (D-12).

Improvement: `forest_map`'s day views are not frame-deterministic (the A/A
pair alone reaches 4.8% over8 on day 3) and the HUD text changes every run
(CPU and GPU ms). The next image comparison should hide the HUD, or diff
only the scene outside the panel.

# Deferred

* NVIDIA N7 and N9-N17: to the 4.8-stable sync (D-08), not a failure.
* diginaat `osc_gi`: not settled yet.
* No intake group failed its build, tests, smoke or image check, so
  nothing was deferred under D-12.

# After the review

The phase's code review, after the push, found two critical bugs in the
scene and core perf group (D-02), both in diginaat `073e8b1a08`'s validated
calls in `Object::get_native()` and `set_native()`:

* CR-01: they call `MethodBind::get_argument_type()`.
  `GDExtensionMethodBind` builds its type array only with
  `DEBUG_ENABLED`, so in `template_release` any get or set of a GDExtension
  class property dereferences null.
* CR-02: a setter with a `Variant` parameter counted as validated, and
  `GDExtensionMethodBind::validated_call()` (its ptrcall fallback) then
  hands it an `int64_t*`, a `String*` or null instead of a `Variant*`, in
  every build.

`780313e185` reverts the whole group with its docs: the `core/object` rows
of "Diverged core files", its two preserve items, three kb concepts and
the `docs/optimization` and `docs/scene-runtime/MEMORY.md` parts. That also
takes out the two MSVC warnings that fail the `dev_mode=yes` CI builds
(WR-01) and the in-place global-transform write that broke the
atomic-copies contract of `get_global_transform()` (WR-02). It conflicted
only in `kb/log.md`. `e4b3e325fd` fixes three small findings: a double
blank line in `RenderingDevice::draw_command_end_label()` that clang-format
rewrites (IN-01), the D035 preserve rule's file name (IN-02), and the
forest MultiMesh check (WR-05, see [diginaat](#diginaat)).

Gate at `e4b3e325fd` (MSVC): editor, tests and dev tests builds;
`devtools/test/smoke.ps1` passes (DDGI interior `flicker_px` 0.00%);
`forest.ps1` passes, and fails on "fully visible MultiMesh still dispatched
GPU culling" alone when MultiMesh occlusion is left on in the overview;
full `--test` 1611/1611 with 9 skipped; `*Fork*` 100/100 in the tests and
dev tests builds. Every gate had passed with the bugs in: none loads a
GDExtension or runs a release template
([the mistake](/mistakes/gdextension-call-path-outside-the-gate.md)).

# Hand-off to Phase 3.3

* Reference: official Godot 4.8-rc1 builds from the merge's second parent
  `7c97c297793ce4711679491d34693a5719a79ebe` in its own worktree, with the
  same flags as the fork.
* D-02 was taken (`b06ed5360c`, diginaat `003c409f49`, `073e8b1a08`,
  `5a4506bd9f` and their docs) and then reverted (`780313e185`) after the
  review, before any measurement: `dev` no longer has it. Taking it again
  needs CR-01 and CR-02 fixed (no `get_argument_type()` on GDExtension
  binds, types read the way GDScript reads them; a `Variant` parameter not
  validated), the two warnings and the in-place transform write fixed,
  and a GDExtension check in its gate
  ([the mistake](/mistakes/gdextension-call-path-outside-the-gate.md)).
  It is then judged like any candidate: a time REGRESSION beyond the
  effective floor on the real engine workloads keeps it out; its numbers
  go to `kb/`.

# Covers

* SYNC-01: the merge `11d1001d21` (whole upstream delta), in particular
  `script_iterator.cpp`, `render_forward_clustered.cpp`,
  `thirdparty/README.md`, `core/input/input.cpp`, `version.py`
* SYNC-02: `modules/godot_physx/` (commit `fbc61b893e`)
* SYNC-03: `684b665f5b`, `90f9f88191`, `18d427c09b`
* SYNC-04: the nine diginaat commits, the sync log row and diginaat line,
  "Diverged core files" (rows for `core/object/object.cpp` and `.h`, gone
  again with the revert), the "When" line
