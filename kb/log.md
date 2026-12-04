# Update log

## 2026-12-04 (Phase 3.3 extension: trial results and the MSVC gate)

* **Updated**: [mimalloc under Memory::](/project/mimalloc-allocator.md):
  new sections "Results (Phase 3.3 extension, MSVC)" and "Results (Phase
  3.3 extension, GCC)", before the decision. MSVC (`p33-trial`): both
  candidates pass, `script:script` `alloc1` -24.72% and `mi2` -25.30%,
  11/11; tie-break A keeps 3.7.0 (`mi2`'s largest judged peak `bullets`
  +5.50% against `scene:churn:10000` +4.57%; `mi2` lower on 6 of 9 judged
  peak rows). GCC (`p33t-gcc-2`, the repeat): neither passes, `alloc1`
  slower on `scene:churn:10000` (+11.97%) and `scene:script:10000`,
  `mi2` over the +15% cap on six small rows (+17.50% to +19.45%); map
  check FAIL, A/A-only floors.
* **Updated**: [unit-test baseline](/project/unit-test-baseline.md): row
  "Phase 3.3 extension final (MSVC)", `d0d192bf93`: 1612/1612, 9
  skipped, 617763 assertions, `*Fork*` 101/101 printing
  `FORK_BACKEND_ALLOCATOR=2` in the tests and dev tests builds; smoke and
  `test_bench.py` (134) passed.
* **Updated**: [benchmark protocol](/tooling/benchmark-protocol.md): the
  bench control is allocator value 2 (2.5.5) on MSVC and Linux; the GCC
  A/A floors of the trial were measured at value 1; the GCC full-LTO
  layout finding (the pad shifts everything by +64 bytes, control and
  A/A twin byte-identical, `--param=lto-partitions=127` a candidate
  twin).
* **Updated**: `devtools/bench/floors.json`: the trial's 157 GCC A/A
  keys (template_release, 2026-12-04; 10 new, 147 replaced); no layout
  key, no 100k key, every other key unchanged.
* **Updated**: [build times](/project/build-times.md): the six CachyOS
  GCC trial builds (2:40-3:51 each, 21 min) and the twelve MSVC trial
  bench builds (5-6 min editor, 4-4.5 min template_release for a new
  variant).

## 2026-12-04 (Phase 3.3 extension: mimalloc 2.5.5 the default on Windows and Linux)

* **Updated**: [mimalloc under Memory::](/project/mimalloc-allocator.md):
  new section "Decision (Phase 3.3 extension)". The frozen rule gave
  Windows 1 (tie-break A: `mi2`'s largest judged peak `bullets` +5.50%
  against `alloc1`'s +4.57%) and Linux 0 (`mi2` over the 15% memory cap
  on six small rows, +17.5% to +19.4%); the user overrode both after
  seeing the results (D-21, D-22) for one library on both platforms.
  `FORK_BACKEND_ALLOCATOR` defaults to 2, mimalloc 2.5.5 (moved into
  `thirdparty/mimalloc`), on Windows (MSVC ABI) and Linux, 0 elsewhere;
  arena eager commit off on Linux; 3.7.0 (value 1) deleted, code last at
  `a7f1062b6c`. D016 in the core decisions.
* **Updated**: [container contracts](/project/container-contracts.md):
  the allocator macro's final state (0 or 2), the `mi2` candidate row and
  the remaining macros.

## 2026-12-03 (Phase 3.3 extension: the mimalloc 2.5.5 trial rule)

* **Updated**: [mimalloc under Memory::](/project/mimalloc-allocator.md):
  new section "Phase 3.3 extension: rules stated before measuring
  (mimalloc 2.5.5)", approved by the user on 2026-12-03 (approve-A) and
  committed before any trial number exists: `alloc1` (3.7.0, value 1)
  and `mi2` (2.5.5, value 2) against one C runtime or glibc control,
  each under the frozen allocator rule; Bonferroni on the target
  (`script:script` 10 of 11 wins); the repeat rule; the platform value
  (one passes: its value, neither: 0, both: option A, 2.5.5 must
  dominate); deletion and numbering; arena eager commit pinned off on
  Linux for a Linux winner; the Linux floors (D-17) with the A/A-only
  fallback on. Also "Linux before the trial (information only)": the
  CachyOS GCC reference run, the spot runs, the computed peaks against
  glibc (2.5.5 e0 +17.3% and +16.5% on two 10k rows) and the GCC layout
  twin finding. None of these is a verdict.
* **Updated**: [benchmark protocol](/tooling/benchmark-protocol.md):
  "Phase 3.3 extension (two candidates)": the WR-03 choice, the D-17
  Linux exception and the base-floor limit (met on MSVC, waived on Linux
  for this trial).

## 2026-12-03 (Phase 3.3 extension: mimalloc 2.5.5 trial, runner)

* **Updated**: [benchmark protocol](/tooling/benchmark-protocol.md):
  `--base-defines` merges by macro name (`merge_defines`): a macro the
  candidate also sets takes the candidate's value, so the C runtime
  control (`FORK_BACKEND_ALLOCATOR=0`) and the candidates `alloc1`
  (mimalloc 3.7.0, value 1) and `mi2` (mimalloc 2.5.5, vendored in
  `thirdparty/mimalloc2/` as the new candidate value 2) each build with
  one define; and the D-20 stall capture: a measured process that times
  out leaves `<series>/stalls/` (output tail, on Linux every thread's
  comm, state, wchan and syscall and a gdb backtrace when gdb is
  installed and may attach, on Windows the output only), and `raw.csv`
  reads `timeout (after BENCH): <dump>` or `timeout (before BENCH):
  <dump>`.

## 2026-12-03 (Phase 3.3: the i5-4590 low-end run)

* **Updated**: [fork against official](/project/fork-vs-official.md):
  new section "i5-4590 (GCC, template_release, information only)": per
  row the control, `alloc1` and official medians, `alloc1`'s paired
  difference, official / control and the A/A noise (instancing 3.62x and
  29.03x, churn 4.25x and 28.91x; `alloc1` -15.9% on `script:script`,
  +9.3% and +10.9% on churn, peaks +17.5-37.6%); the level timed out in
  some rounds (official in its cold round, so no official level rows;
  `alloc1` 2 of 5, n=3; A/A control 3 of 5); the same binaries on the
  i9 under CachyOS (unplanned, information only); "Bigger gains on an
  older CPU?" (i5 GCC against i9 GCC: about the same or smaller, with a
  few rows bigger); "Spikes and threads (i5)" (keep-14 workers). No
  verdict, no floors; the Linux default is under the mimalloc 2.5.5
  trial (plans 11 onward).
* **Updated**: [benchmark protocol](/tooling/benchmark-protocol.md): the
  i5-4590 profile has the first run's conditions.
* **Fixed**: [build times](/project/build-times.md): the hand-off's
  1.5-3 h guess was for its whole build step, the `.pck` is 569 MB, and
  which rows have their logs on Windows.

## 2026-12-03 (Phase 3.3: Linux build times)

* **Added**: [build times](/project/build-times.md): measured wall times
  of the three GCC full-LTO `template_release` bench builds of the i5
  run (control, alloc1, official 4.8-rc1) on the i9-14900K's CachyOS,
  `-j32`: 4 min 06 s, 3 min 04 s and 3 min 59 s, 11 min 17 s in all
  (the hand-off had guessed 1.5-3 h); about 1 GB per binary with debug
  symbols. Plans estimate from its rows; unmeasured builds are named.
  Also: one more variant with its own objects 3 min 46 s, a fresh
  worktree 3 min 09 s (and its layout twin 3 min 09 s), an up-to-date
  build 8 s.

## 2026-12-03 (Phase 3.3: MSVC gate of the mimalloc default)

* **Updated**: [unit-test baseline](/project/unit-test-baseline.md): row
  "Phase 3.3 final (MSVC)" at `25362affa7` (allocator default 1): full
  `--test` 1612/1612, 9 skipped (617763 assertions); `*Fork*` 101/101 in
  the tests and dev tests builds; the one case more than the Phase 3.2
  after-revert row is `[Fork][Backends] Allocator scope`. Smoke and the
  runner tests passed on the same tree.

## 2026-12-03 (Phase 3.3: mimalloc as the default allocator, D015)

* **Updated**: [mimalloc allocator](/project/mimalloc-allocator.md): new
  section "Decision (Phase 3.3)": value 1 passed the revised rule and
  D-09 did not block it, so `FORK_BACKEND_ALLOCATOR` defaults to 1 on
  Windows (MSVC ABI) and Linux and to 0 elsewhere; values 2 and 3 and
  their tooling deleted (code last at `259e8050e2`); the Linux GCC and
  Clang build of value 1 is first compiled at Phase 6's Linux check;
  exported games need new export templates. Description and index line
  updated.
* **Updated**: [container contracts](/project/container-contracts.md):
  the allocator row, the Phase 3.1 paragraph, the `alloc2` row and the
  remaining-macros sentence state the Phase 3.3 outcome; the release-notes
  hint sits next to the CowData one.
* **Updated**: [benchmark protocol](/tooling/benchmark-protocol.md): the
  control is now value 1; upstream's allocator is
  `--candidate upstream=FORK_BACKEND_ALLOCATOR=0`; every floor was
  measured with the allocator at 0 (Phase 5 decides on re-measuring); the
  micro wrapper bullet follows the new default.
* D015 added to `docs/core-modernization/decisions.md`; mimalloc's
  stanza added to `COPYRIGHT.txt` (Expat) and its `thirdparty/README.md`
  entry says it ships in the Windows and Linux binaries.

## 2026-12-03 (Phase 3.3: allocator results, bullets floors, the fork against official)

* **Updated**: [mimalloc allocator](/project/mimalloc-allocator.md): new
  section "Results (Phase 3.3, MSVC)": `bench.py verdict --rule allocator`
  on `p33-series` printed PASS (exit 0, no repeat); `script:script`
  template_release 2.326 to 1.761 ms (-24.88%, 11/11, floor 6.94%),
  no in-scope time REGRESSION, every in-scope peak within +15% (largest
  `scene:churn:10000` +4.51%), gdbench peak +71.52%/+55.43% as
  information; counts identical; conditions. "Third-party `ctl_*` insert
  rows (Phase 3.3 labels)": eight layout, one not reproduced, D-09 not
  triggered, with the observation that the rows slow only when
  `Memory::` goes to mimalloc (ctl1, linked and started, does not).
  Outcome PASS: 03.3-07 makes value 1 the default. The frozen rules
  section is unchanged.
* **Updated**: [noise floors](/project/benchmark-noise-floors.md): bullets
  floors (template_release, MSVC, n = 5): `frame_ms_p50` A/A 0.92%,
  layout 1.99%; `peak_ws_mb` A/A 0.43%, layout 0.45%; committed in
  `devtools/bench/floors.json` with this entry. The 100k rows have no
  floors by rule.
* **Added**: [the fork against official Godot 4.8-rc1](/project/fork-vs-official.md):
  every suite row on the i9 for official 4.8-rc1, the fork control and
  alloc1, the scene-runtime claim checked (template_release instancing
  2.77x and 16.68x, churn 4.27x and 22.18x at 10k and 100k against the
  Ryzen 5 3600's 2.2x, 10.7x, 2.8x, 11.4x), and the BENCH-18 spike and
  per-thread figures of level and bullets (information only).
  [Scene runtime](/project/scene-runtime.md) links it under its totals.

## 2026-12-03 (Phase 3.3: spike metrics, per-thread CPU, the i5-4590 profile)

* **Updated**: [benchmark protocol](/tooling/benchmark-protocol.md): new
  section "Spike metrics and per-thread CPU (BENCH-18, information only)":
  `level` gains `frame_ms_p50/p99/max` and `main_ms_p99/max` as `INFO`
  fields (judged fields and their timing unchanged); `level` and `bullets`
  get a per-thread CPU breakdown (`main`, `render`, `physics`,
  `WorkerThreadPool`, `other`) over the driver's window from an outside
  poller (Toolhelp32 and `GetThreadTimes` on Windows, `/proc` tasks on
  Linux), so official binaries get it too, in `threads.csv` and `INFO
  THREADS` lines. A bullets smoke (`--max-load 50`, decides nothing) shows
  the main thread at 99 to 100% of the process CPU and the 14 workers idle;
  a level smoke shows the workers at 22 to 35% (the physics step's jobs).
  "Machine" gains the low-end i5-4590 profile (BENCH-17): bench CPUs 1-3
  by the online-CPU fallback of `p_core_mask()`, the same checks, no
  floors, a byte-copy A/A pair.

## 2026-12-03 (Phase 3.3: the official Godot reference side)

* **Updated**: [benchmark protocol](/tooling/benchmark-protocol.md): new
  section "Official reference side (BENCH-15, Phase 3.3)": `compare
  --reference <sha>` builds official Godot 4.8-rc1 (`7c97c29779`) in its
  own worktree with the fork's flags and runs it as the side `official`,
  never judged (rule `info`, verdict `INFO`, `ratio` = its median over the
  control's), outside the round plan; D-10 n/a rows (no tests build, no
  allocation counts, a failed cold process skips the workload on official
  for the series); D-11 and `--pck LABEL=PATH`; no godot-builds binary
  side (D-12). Dry runs: the official editor starts the large-world
  project cleanly and official runs the fork-exported level `.pck`, so
  one `.pck` serves every side. `layoutK=FORK_LAYOUT_PAD=K` is a valid
  candidate again (it is the twin itself).

## 2026-12-03 (Phase 3.3: the allocator rule, before measuring)

* **Updated**: [mimalloc allocator](/project/mimalloc-allocator.md): new
  section "Phase 3.3: rules stated before measuring (value 1, MSVC)": the
  user's words of 2026-12-02, the revised rule (template_release real
  workloads, `script:script` ACCEPT, peak at most +15% inclusive, gdbench,
  micro_engine, editor and the two 100k rows information only), the
  `verdict --rule allocator` reading and its repeat, the `ctl_*` label rule
  (ctl1, ctl2; not reproduced, layout, startup, link-or-startup), the D-09
  PhysX check and the idle window's commands. Committed before any Phase
  3.3 number exists.
* **Updated**: [benchmark protocol](/tooling/benchmark-protocol.md): the
  allocator rule, the `bullets` workload (BENCH-14: an Area2D bullet hell,
  85 instanced per frame, about 4,850 alive, windowed on Vulkan; judged on
  `frame_ms_p50` and the peak, p99 and spike fields information only), the
  100k rows, the verdict order after 03.1-REVIEW WR-01, and the Phase 3.3
  budget.

## 2026-12-02 (Phase 3.2: D-02 reverted after the sync review)

* **Updated**: [the 2026-12 sync](/project/fork-sync-2026-12.md): the
  scene and core perf group (`b06ed5360c`) reverted by `780313e185`; its
  validated property calls crash GDExtension property get and set in
  release templates and hand Variant-typed GDExtension setters a raw
  value pointer. Its three kb concepts are gone. `e4b3e325fd` fixes a
  clang-format blank line, the D035 preserve rule's file and the forest
  MultiMesh cull check. Gate after the revert: smoke, `forest.ps1`, full
  `--test` 1611/1611 (9 skipped), `*Fork*` 100/100 twice.
* **Updated**: [unit-test baseline](/project/unit-test-baseline.md)
  (Phase 3.2 after revert), [stale forest pixel tests](/mistakes/pixel-tests-stale-after-default-change.md)
  (a check is fixed by pinning the setting, never by skipping it).
* **Mistake**: [a core change on the GDExtension call path passed every gate](/mistakes/gdextension-call-path-outside-the-gate.md).

## 2026-12-02 (Phase 3.2: 4.8-rc1 sync)

* **Added**: [the 2026-12 sync](/project/fork-sync-2026-12.md): Godot
  4.8-rc1 (`7c97c29779`) merged mid-milestone, PhysX module `68d83dbee5`,
  NVIDIA N5, N6 and N8 ported (N7, N9-N17 deferred to 4.8-stable), 52
  diginaat commits as nine groups; the stale forest pixel tests, the image
  diff and the Phase 3.3 hand-off.
* **Added**: [mistake: stale forest pixel tests](/mistakes/pixel-tests-stale-after-default-change.md).
* **Updated**: [unit-test baseline](/project/unit-test-baseline.md)
  (post-merge 1599/1599, Phase 3.2 final 1612/1612, 9 skipped),
  [allocator audit](/project/allocator-audit.md) (upstream took the
  copy-on-grow fix), [benchmark protocol](/tooling/benchmark-protocol.md)
  (an upstream sync keeps the floors).

## 2026-12-02 (diginaat intake: level streaming module)

Taken from diginaat's fork (Diginaat/godot `dev`, commits `b39ed6129f`
`8d1f37b2e8`), without `8d1f37b2e8`'s `test_hash_set.cpp` change: this
fork already had the same GCC fix.

* **Added**: [built-in level streamer](/project/level-streaming.md)
  (`modules/level_streaming`: `LevelStreamer3D`, `LevelStreamCell3D`,
  gizmo, export plugin; engine hook
  `EditorExportPlugin::get_runtime_dependencies()`), setup in
  `docs/level-streaming.md`, acceptance fixture
  `misc/level_streaming_test_project` with `devtools/test/level_streaming.sh`.
  diginaat's exported release runs: 6 of 6 pass; streamed p99 1.35 ms vs
  1.30 ms preloaded (within noise); boundary frames p99 7.6 ms, all in
  the teleport thrash; cold teleport ready in 25-34 ms.
* **Added**: level streaming doctests (4 cases, 51 assertions).
* **Mistake**: [template older than the module](/mistakes/template-older-than-the-module.md).

## 2026-12-02 (diginaat intake: GPU instances, VRAM and HZB)

Taken from diginaat's fork (Diginaat/godot `dev`, nine code commits
`f2d842e5b2` `a13022fd84` `4068d256d9` `18066d4ca1` `a343a7202c`
`2cc1bf4cef` `6b98223a37` `3144de0138` `219f18d51e` and their docs). The
engine performance brief `docs/optimization/` came with it, without its
scene and core parts (OD3, OD4, OD8, OD11), which come with that group.
diginaat's stock comparison project was not taken; the level bench
numbers below are diginaat's.

* **Added**: [fork code in the ubershader](/project/ubershader-cold-compile.md):
  the ubershader loads the drawn instance once per stage, and the DDGI
  probe capture bit is a pipeline constant of capture ubershaders. Cold
  shader bench: ubershader driver CPU 545 to 496 s, stall 48.4 to 44.3 s.
* **Added**: [VRAM of the GPU-driven systems cut](/project/gpu-buffer-vram.md):
  growing GPU buffers get an eighth of headroom above 65,536 elements,
  and the HZB starts at half resolution. city_extreme 475 to 415 MB, a
  1k-node scene 80.2 to 72.2 MB.
* **Added**: [HZB build bound by barriers](/project/hzb-fused-reduce.md):
  the reduction writes four levels per dispatch. HZB 0.018 to 0.010 ms
  (small_1k), 0.033 to 0.021 ms (forest_map).
* **Added**: [VRAM after an unload](/project/vram-shrink-after-unload.md):
  slots, GPU instance buffers, CPU list instance buffers, the upload
  staging ring and the transfer worker staging buffers shrink. small_1k
  after massive_100k 300 to 83 MB; city_extreme 415 to 287 MB. Shrinking
  render list buffers to 4,096 elements was dropped.
* **Added**: [instance data built in the shader](/project/gpu-instance-data-in-shader.md):
  no per-member `InstanceData` copy (OD10). city_extreme 287 to 232 MB,
  massive_100k GPU 0.948 to 0.903 ms.
* **Added**: [previous transform table](/project/prev-transform-table.md):
  previous transforms only for instances that moved, and no lightmap UV
  scale (OD12, OD13); record 160 to 96 bytes, city_extreme 232 to 219 MB.
* **Added**: [moving instance quantize](/project/moving-instance-quantize.md):
  BVH bounds of moving instances quantized with floor instead of fmodf
  (OD14), city_extreme frame 8.55 to 8.42 ms; finer cull chunks and the
  main thread culling a chunk were dropped.
* **Added**: [GPU-path occlusion cost](/project/gpu-occlusion-cost.md):
  open instance cases pay 0.02-0.03 ms GPU for occlusion with nothing to
  hide; levels save 0.9-3.4 ms; defaults kept.
* **Added**: [case alone hid the leak](/mistakes/case-alone-hid-the-leak.md):
  the OD12 span leak showed only when dynamic_20k ran after another case.

## 2026-12-02 (diginaat intake: TLAS reuse and skinning)

Taken from diginaat's fork (Diginaat/godot `dev`, commits `22853c28c9`
`a34190ece3`). Its skinned-crowd driver (`devtools/test/skin_bench.ps1`)
was not taken; the scene `misc/skin_bench_project` was. bench.py is the
only benchmark driver, so the numbers below are diginaat's.

* **Added**: [TLAS static skip](/project/tlas-static-skip.md): the TLAS is
  built only when the instances changed or a BLAS was rebuilt or refit
  (generation counter shared by all viewports). DDGI static interior AS
  stage 0.094 to 0.007 ms. TLAS refit (roadmap G8) is not done: NVIDIA
  recommends rebuilds.
* **Added**: [skinned crowd costs](/project/skinned-crowd-costs.md): GPU
  skinning already runs only for culled-in instances; setup CPU is about
  0.5 ms per 1000 characters, whatever is in view. Bone AABBs are
  precomputed in skeleton space (identical results; within noise end to
  end).

## 2026-12-02 (diginaat intake: lights and shadows)

Taken from diginaat's fork (Diginaat/godot `dev`, commits `d8774ee16b`
`474179e932` `dd08ee408d` `9ea56b2b87`). Its light bench
(`devtools/test/light_bench.ps1`, `misc/light_bench_project`) was not
taken; bench.py is the only benchmark driver, so the numbers below that
come from it are diginaat's.

* **Fixed**: [light cap](/project/light-cap-nearest.md): more visible omni,
  spot or area lights than `max_clustered_elements` dropped the last ones
  the cull listed (a near light could vanish); now the ones whose range is
  nearest to the camera are kept, with a one-time warning. Test
  `light_cap`.
* **Added**: [cluster render buffer used size](/project/cluster-render-buffer-used-size.md):
  the intermediate cluster buffer is laid out and cleared for the frame's
  elements, not the limit; at `max_clustered_elements` 4096 and 128 lights
  the GPU frame went from 0.583 to 0.309 ms (Vulkan).
* **Added**: [receiver culling of directional shadow casters](/project/shadow-receiver-culling.md)
  (`lights_and_shadows/directional_shadow/receiver_culling`, on):
  per-cascade light-space receiver masks from the final depth pre-pass and
  visible transparent bounds; the GPU-path shadow cull skips casters with
  no receiver behind them. Adaptive. Same image in the new
  `shadow_receivers` test. City bench with every cascade rendered per
  frame: GPU frame 0.764 to 0.609 ms (street), 0.830 to 0.647 (rooftop);
  neutral with the default far-cascade cache, whose kept cascades get no
  receiver range.
* **Added**: [render-thread cost of many lights halved](/project/light-fill-cpu.md):
  `Light::linear_color`, a radix sort of the light depth order, and
  instanced draws in `bake_cluster()`; `cluster_render.glsl` merges helper
  lanes by cluster and element. 4096 lights: render CPU 0.888 to
  0.470 ms, images bit-identical.

## 2026-12-02 (diginaat intake: adaptive VRS)

Taken from diginaat's fork (Diginaat/godot `dev`, commits `c3a59a9f6d`
`759613f102` `b489d1ea23`). The pair is taken together: adaptive VRS came
in on by default and its D042 turned it off again, so `rendering/vrs/mode`
stays Disabled, as before.

* **Added**: [adaptive variable rate shading](/project/adaptive-vrs.md)
  (GPU-first plan G2): `Viewport.VRS_ADAPTIVE`,
  `rendering/vrs/adaptive_threshold` (0.1), fixture `vrs_adaptive.tscn`.
  Pixel-compare fixtures pin VRS off.
* **Added**: mistake [doctool with --gdscript-docs](/mistakes/doctool-gdscript-docs-flag.md).
* **Decided**: `rendering/vrs/mode` defaults to Disabled (D042 in
  [decisions](../knowledge/TECHNICAL_DECISIONS.md)): Adaptive cost
  0.205 ms on D3D12 with no opaque saving before the fix below, and broke
  even on Vulkan.
* **Fixed**: [attachment VRS on D3D12](/project/d3d12-vrs-attachment.md):
  the rate image was filed as a colour attachment and never bound, and the
  driver's maximum texel size (8) made RD build 8 pixel tiles for a 16
  pixel GPU tile. Both also in upstream. Adaptive VRS on D3D12 went from
  27-39 dB to 47.5-47.9 dB at threshold 0.1, like Vulkan. The adaptive
  kernel reduces with subgroup sums and has direct "VRS Adaptive"
  timestamps.

## 2026-12-02 (diginaat intake: geometry and occlusion)

Taken from diginaat's fork (Diginaat/godot `dev`, commits `d2b8f81716`
`bd91e2aa16` `65baada4b0` `111078c8b3` `1e85ad2566` `b31fae70f0`
`d510700073` `07695fcfd3` `67bf618001` `708942ec4d` `ab296ee937`
`ab0c8b779b`). Cluster LOD stays on by default: diginaat's D041 (off) was
not taken ([decisions](../knowledge/TECHNICAL_DECISIONS.md)).

* **Added**: [Cluster LOD debug draw mode](/project/resident-clod-raster.md#debug-view)
  (`Viewport.DEBUG_DRAW_CLUSTER_LOD`, editor Display Advanced > Cluster LOD).
* **Added**: [per-instance cluster LOD](/project/resident-clod-raster.md#per-instance-control)
  (`MeshInstance3D.cluster_lod`, `INSTANCE_FLAG_USE_CLUSTER_LOD`,
  `rendering/geometry/cluster_lod/mesh_instance_default`, false: no
  enter-tree cooking existed before, so the old behavior is kept).
* **Added**: [GPU occlusion for CPU render list meshes](/project/mesh-occlusion.md)
  (`rendering/geometry/mesh_occlusion/enabled`, default on).
* **Changed**: the `rendering/geometry/*` settings are registered in
  `RenderingServer::init()`, so they exist with every rendering method;
  their defaults are unchanged.
* **Added**: [two-pass MultiMesh occlusion](/project/multimesh-two-pass.md)
  (`multimesh_gpu_culling/occlusion_two_pass`), with batched selection
  dispatches (valley 96-101% of one pass, street grid 9-11% faster).
* **Fixed**: [cluster LOD skipped repeat-batched elements](/project/clod-skipped-for-batched-elements.md):
  CLOD-eligible surfaces are no longer batched (street grid 14-37% faster).
* **Added**: [two-pass depth for CPU list meshes](/project/mesh-occlusion.md#two-pass-depth-2026-11-24-gpu-first-plan-g3)
  (`mesh_occlusion/two_pass`) and [for the GPU path](/project/mesh-occlusion.md#two-pass-depth-for-the-gpu-path-2026-11-24)
  (`gpu_instances/occlusion_two_pass`); CLOD viewport budget 2^20 groups
  and 16,384 draws.
* **Resolved**: [CLOD two-pass zero draws](/project/clod-two-pass-zero-draws.md)
  by [compact CLOD commands](/project/compact-clod-commands.md):
  `RenderingDevice::draw_list_draw_indirect_count()`,
  `SUPPORTS_DRAW_INDIRECT_COUNT`, `cluster_lod/compact_commands`
  (`hzb_bench` GPU frame 2.2-5.5x faster on Vulkan, 1.6-3.3x on D3D12).
* **Added**: [shadow CLOD](/project/shadow-clod.md) (`cluster_lod/shadows`,
  `cluster_lod/shadow_error_texels` 1.0): shadow stage 0.86-0.93 to
  0.08-0.10 ms in diginaat's `shadow_clod_bench` (driver not taken into
  this fork; bench.py is the only benchmark driver; the scene is in
  `misc/large_world_test_project/shadow_clod.tscn`).
* **Fixed**: the valley smoke's "disabled" mode also turns off
  `mesh_occlusion/enabled` and `gpu_instances/occlusion`, so no HZB is
  built there.
* **Updated**: [mesh occlusion](/project/mesh-occlusion.md):
  `mesh_occlusion_bench.tscn`; CPU-list batches stay local while mesh
  occlusion is on (street GPU frame 1.043 to 0.570 ms).

## 2026-12-02 (diginaat intake: DDGI fixes)

Taken from diginaat's fork (Diginaat/godot `dev`, commits `9c13aba514`
`3cd2f2fc60` `81911bd763` `c2847b6f21` `16efb58392` `647923e4c8`).

* **Fixed**: [automatic reflections leaked an instance every frame on the dummy renderer](/ddgi/findings/headless-auto-reflection-leak.md).
* **Fixed**: [scrolled probes traced at another probe's position](/ddgi/findings/negative-modulo-scroll.md)
  (brown squares on floors with `infinite_world`).
* **Mistake**: [ruled out scrolling with a jump smaller than the probe grid](/mistakes/jump-smaller-than-the-grid.md).
* **Seen again**: [render graph finding](/ddgi/findings/render-graph-bounce-loss.md):
  DDGI probes flicker in spots since 0.10.1 (`flicker_px` 8-16%, baseline
  0.18%); `GODOT_RG_REORDER=0` or `GODOT_RG_FULL_BARRIERS=1` restore it.
  Fixed with a timestamp fence after `_ddgi_process()` (GPU cost
  unchanged); the untracked access is still open. Smoke fails above 1%
  `flicker_px`.
* **Added**: [sync points at labels](/successes/sync-point-at-labels.md).
* **Mistake**: [bisected before reading the KB](/mistakes/bisected-before-reading-the-kb.md).
* **Protocol**: a DDGI test run with `--frames` alone never quits; noted in
  [the protocol](/tooling/ddgi-test-protocol.md).
* **Smoke**: both PhysX runs use `--disable-vsync`; the editor run stays
  first (it writes the class cache a fresh clone lacks), so diginaat's
  first-run import step was not taken.
* **Added**: [DDGI stability research](/ddgi/improvements/stability-research.md)
  and [Low preset flicker](/ddgi/findings/low-quality-ray-noise.md).
* **Changed**: the Low DDGI preset is 128 rays x 512 probes per frame
  instead of 64 x 1024 (flicker at Medium's level, same cost, slower to
  follow light changes).
* **Added**: `rendering/global_illumination/ddgi/brightness_clamp`
  (default 0.1, Low and Custom quality only), RTXGI's per-update
  brightness clamp.

## 2026-12-02 (Phase 3.1 outcome on MSVC)

* **Updated**: [container contracts](/project/container-contracts.md):
  "Phase 3.1 candidates": alloc2 is "value 2 rejected on MSVC; value 1
  re-judged in Phase 3.3 under the revised allocator rule (user decision
  2026-12-02)", code kept, off by default; ALLOC-04 dropped unmeasured
  (no Linux series). tkh2 and smallr deleted, code last at `8129fdd89f`.
* **Updated**: [noise floors](/project/benchmark-noise-floors.md): new
  section "Phase 3.1 outcome". BENCH-12 met on MSVC (1975 layout keys,
  1065 micro; 505 of 576 Phase 3 rows within the effective floor; the
  editor_startup peak was the shared doc cache, fixed per binary);
  BENCH-13 dropped (user decision 2026-12-02), the 34 Linux peak floors
  stay `NO-FLOOR`. Description and index line updated.
* **Updated**: [family shares](/project/family-shares.md): Phase 3.1
  outcomes for allocation (value 2 FAIL on 30 rows, value 1 to Phase 3.3)
  and hash tables (HASH-08 and HASH-09 FAIL (engine), deleted); the
  formatting (Phase 4) and trees/lists skips confirmed by the user on
  2026-12-02. Description and index line updated.
* **Updated**: [unit-test baseline](/project/unit-test-baseline.md):
  Phase 3.1 final (MSVC, `0985a8eaeb`): 1597/1597, 9 skipped, `*Fork*`
  100/100 in the tests and dev tests builds, equal to 03.1-06; smoke and
  the runner unit tests passed.

## 2026-12-02 (Phase 3.1: candidates share one control, no previous build, MSVC decides)

* **Updated**: [benchmark protocol](/tooling/benchmark-protocol.md): user
  decisions 2 and 3 of 2026-12-02. A series is one or more candidates
  (`--candidate NAME=DEFINES`) plus one shared same-source control; each
  candidate is judged against the control as if it ran alone, into
  `<series>/<name>/summary.csv` and `counts.csv` (`verdict --series
  <series>/<name>`). Round 1 runs `[candidates..., control]`, even rounds
  the reverse. No previous build: the layout floors measure the layout
  move it showed, and its check of the floors is done (505 of 576 rows
  within the effective floor); PREV is history. MSVC decides every
  verdict; no Linux series or floors are run, and Linux builds, tests and
  smokes once before each release. Budget, micro sides and rounds, what a
  run records, commands, options and disk text follow.
* Smokes at `--max-load 50` (decide nothing, no floor written): a
  two-candidate compare dry run and smoke on the layout twins
  (`layout1`, `layout2`) and a two-candidate micro smoke (`pad1`, `pad2`)
  finished with one summary per candidate.

## 2026-12-02 (Phase 3.1: the hash candidates rejected on MSVC deleted)

* **Updated**: [table-key hash](/project/table-key-hash.md): new section
  "Decision (Phase 3.1)". `FORK_BACKEND_TABLE_KEY_HASH` and
  `hash_table_pointer()` deleted; `hash_table_key()` keeps only the byte
  hash of String and CharString keys. Code last at `8129fdd89f`.
* **Updated**: [small-map HashMap](/project/hashmap-small-map.md): new
  section "Decision (Phase 3.1)". `FORK_BACKEND_HASHMAP_SMALL` and every
  small-map block deleted; `hash_map.h` is upstream's text apart from the
  String-key byte hash. The threshold pins stay, fixed at 8 elements of
  upstream growth. Kept finding: with Variant keys out, Dictionary
  compiled to upstream's code and its 16-element inserts still read +82%
  and +85% in template_release, which fits the heap-state reading of the
  03.1-02 profile. Code last at `8129fdd89f`.
* **Updated**: [container contracts](/project/container-contracts.md):
  "Phase 3.1 candidates" table (tkh2 and smallr deleted, alloc2 rejected
  on MSVC with the allocator kept, off by default, until the Linux
  override is measured); remaining macros `FORK_BACKEND_SELFTEST` and
  `FORK_BACKEND_ALLOCATOR`.
* **Updated**: [unit-test baseline](/project/unit-test-baseline.md): the
  MSVC counts of the tree after the deletion.
* **Updated**: [project index](/project/index.md): both entries name the
  deletion.

## 2026-12-02 (Phase 3.1 candidates on MSVC: smallr)

* **Updated**: [small-map HashMap](/project/hashmap-small-map.md): new
  section "Results (Phase 3.1, MSVC)". Micro gate PASS (layout sentinel 0
  of 256, the four tiny pointer hit rows -57% to -80%, ACCEPT; one
  `ahashmap_i64_copy_256` REGRESSION outside the gate, whose control and
  previous build moved). Engine FAIL: `scene:script:10000@template_release`
  -10.9% (ACCEPT), but 11 template_release rows regress, among them
  `dict_i64_insert_16` +82% and `dict_variant_insert_16` +85% although
  Variant keys no longer take the small path. Rejected on MSVC; HASH-09
  not met. No Phase 3.1 candidate passes on MSVC.
* **Updated**: [first start of new exes](/mistakes/first-start-of-new-exes-planned-n5.md):
  a `--version` start does not warm the project's files (the first level
  run after a power-off took 17 s).
* **Updated**: [project index](/project/index.md): the Phase 3.1 MSVC
  outcome of the three candidates.

## 2026-11-26 (Phase 3.1 candidates on MSVC: tkh2 and alloc2)

* **Updated**: [table-key hash](/project/table-key-hash.md): new section
  "Results (Phase 3.1, MSVC)". Micro gate PASS (layout sentinel 0 of 256,
  no `*_ptr_*` REGRESSION, `live_bytes` unchanged; the 1M AHashMap pointer
  insert, hit, miss, churn and erase rows are now 5-23% faster than the
  control). Engine FAIL in the series
  and its repeat: both targets within their effective floors, six editor
  rows regress (`scene:script:10000` +7.1-7.4%, gdbench Dictionary
  inserts). Rejected on MSVC.
* **Updated**: [mimalloc](/project/mimalloc-allocator.md): new section
  "Results (Phase 3.1, MSVC)". Value 2 keeps the `script:script` gain
  (-23.6%, ACCEPT) and the gdbench peak of the control, but
  `scene:instance:10000` falls to -10.9% (within noise), level `load_ms`
  regresses (+1.85%), and 30 rows regress. Rejected on MSVC. The Phase 3
  lookup rows: 24 of 30 within today's effective floor (layout), 6 beyond
  (real), none regresses with value 2. The `ctl_*` insert slowdowns stay
  when the controls run first: the C runtime heap hypothesis is refuted,
  nine rows unexplained, one layout.
* **Added**: [first start of new exes](/mistakes/first-start-of-new-exes-planned-n5.md):
  never-run bench exes made the cold round slow, so `scene:instance:10000`
  ran n = 5 and read RE-MEASURE-AA.

## 2026-11-26 (small map without Variant keys, Phase 3.1)

* **Updated**: [small-map HashMap](/project/hashmap-small-map.md): new
  sections "Phase 3.1 design (user decision 2026-11-26)" and "Rules stated
  before measuring (Phase 3.1, MSVC)". The user chose variant-out: Variant
  keys (Dictionary and every `HashMap<Variant, ...>`) never take the small
  path, because each small branch in `hash_map.h` sits inside `if
  constexpr`. The other key types keep it at threshold 8. HASH-09 reading:
  the crossing is avoided for Variant keys, not made cheaper; the 03.1-05
  series judges whether that meets HASH-09. The pins follow the built
  threshold (03-REVIEW WR-02), with new boundary (T-1, T, T+1, T+3) and
  Dictionary `"a"`/`&"a"` cases. Candidate `smallr` passes every Fork case
  (production, template_release, dev) and the full suite. Rules: micro gate
  on the tiny pointer hits (effective floors 12.46-15.16%) with no
  `hashmap_*` REGRESSION, then the engine series with targets
  `scene:reparent:10000@editor` (6.06%) and
  `scene:script:10000@template_release` (10.53%), and no REGRESSION on the
  `dict_*_insert_16` and `hashmap_variant_*` rows.
* **Updated**: [unit-test baseline](/project/unit-test-baseline.md): 1597
  cases and 100 `*Fork*` cases in the default and `smallr` builds.

## 2026-11-26 (value 2 and the revised table-key hash, Phase 3.1)

* **Updated**: [mimalloc](/project/mimalloc-allocator.md): new sections
  "Phase 3.1: value 2 (ALLOC-03)" and "Rules stated before measuring
  (Phase 3.1, MSVC)". `FORK_BACKEND_ALLOCATOR=2` is value 1 plus
  `mi_option_set(mi_option_purge_delay, 0)` from a static initializer in
  `core/os/memory.cpp`, the setting the sweep chose; the environment
  cannot change it (`[Fork][Backends] Allocator scope` pins it, and passes
  with `MIMALLOC_PURGE_DELAY=500` set). Rules: target
  `script:script@template_release` (effective floor 6.94%), the
  `scene:instance:10000` and level `load_ms` wins kept beyond 12.07% and
  1.76%, no REGRESSION (both gdbench peaks included), counts identical.
* **Updated**: [table-key hash](/project/table-key-hash.md): pointer keys
  now hash through `hash_table_pointer()`, the 128-bit product with
  `0x9E3779B97F4A7C15` folded by xor (HASH-08); Phase 3's high-half
  formula is gone. New spread and probe-length checks in
  `test_hash_buffer.cpp`. New section "Rules stated before measuring
  (Phase 3.1, MSVC)": micro gate on the `*_ptr_*` rows, then the engine
  series with targets `scene:reparent:10000@editor` (effective floor
  6.06%) and `scene:script:10000@template_release` (10.53%, so Phase 3's
  -3.8% there is within noise).
* **Updated**: [unit-test baseline](/project/unit-test-baseline.md): the
  `tkh2` and `alloc2` bench and dev tests builds.
* **Added**: [deleted previous objects](/mistakes/deleted-prev-objects-rebuild.md):
  `compare --build-only` rebuilt the unchanged previous build from scratch
  after its objects were deleted (about 30 minutes, 19 GB).

## 2026-11-26 (purge sweep, editor cache, small-map profile, Phase 3.1)

* **Updated**: [mimalloc](/project/mimalloc-allocator.md): "Phase 3.1:
  purge-delay sweep (results)": S0 to S4 on `bench.alloc`; only S3
  (`MIMALLOC_PURGE_DELAY=0`, immediate purge) brings both gdbench peaks back
  to the control's (-0.53%, -0.84%) with `script:script` template_release
  still -23.65%; **CHOSEN purge_delay=0 arena_purge_mult=4** for value 2.
  Delays of 1000, 400 and 40 ms keep a gdbench peak excess of 6-63%.
* **Updated**: [small map](/project/hashmap-small-map.md): "Phase 3.1:
  where the threshold cost goes (results)": reading **OTHER**. The
  `dict_*_insert_16` cost reproduces after the whole micro suite (+97%,
  beyond the effective floor) but not with the `dict_i64` cases alone
  (+13%); the extra samples are in the Windows heap, not the list scan or
  the index rebuild.
* **Updated**: [noise floors](/project/benchmark-noise-floors.md):
  "editor_startup peak at two levels: explained": cause, fix and the
  confirmation from sweep series S0 (no doc regeneration, each binary's
  peak within 1.06% of its median).
* **Updated**: [flagged floor merges](/mistakes/flagged-floor-merge-cannot-be-undone.md):
  all ten sweep runs were clock-flagged by the round-mix split; the
  repeats changed no token.

## 2026-11-25 (MSVC layout floors, Phase 3.1)

* **Updated**: [noise floors](/project/benchmark-noise-floors.md): new
  section "Layout floors (MSVC)": three layout twins (map deltas 16, 32
  and 48 mod 64, 5 of 5 hot functions moved), engine and micro layout
  floors with bias and effective floor per row (1975 `layout|...|msvc`
  keys in `floors.json`, variants [1, 2, 3]; no A/A floor changed), the
  conditions and the repeated clock-flagged runs, and the validation over
  the four Phase 3 series (505 of 576 rows beyond the A/A floor are within
  the effective floor).
* **Added**: [flagged floor merges](/mistakes/flagged-floor-merge-cannot-be-undone.md):
  copy `floors.json` before every `--write-floors` run; the clock flag
  compares rounds with different workload mixes.
* **Added**: [Git Bash link flags](/mistakes/git-bash-mangles-link-flags.md):
  `MSYS_NO_PATHCONV=1` for `-LinkFlags "/MAP"`.
* **Updated**: [transient MSVC compiler errors](/mistakes/transient-msvc-internal-compiler-errors.md):
  a C1001 and a `cl.exe` 0xC000001D in the layout twin build, both gone on
  the rerun.

## 2026-11-24 (layout-noise floor in the protocol, Phase 3.1)

* **Updated**: [benchmark protocol](/tooling/benchmark-protocol.md): new
  section "Layout-noise floor (BENCH-12, Phase 3.1)", written before any
  layout floor or candidate is measured: layout twins (16*K-byte pad, 3
  MSVC twins, 2 per Linux compiler), the map check gate, floor and bias per
  twin merged by max, the effective floor max(A/A, layout), the
  `NO-LAYOUT-FLOOR` token, the verdict order with `UNJUDGED` (exit 3), the
  per-binary editor cache and why the `editor_startup` peak read two levels
  (the shared doc cache regenerated by round order), PREV for Phase 3.1 and
  its limits (no re-judging of Phase 3, default-build floors only,
  `previous` never a layout floor).
* **Updated**: [mimalloc](/project/mimalloc-allocator.md): the purge-delay
  sweep rule (settings S0 to S4, inline variables, `MIMALLOC_VERBOSE`
  check, CHOSEN or NONE), stated before the first sweep run.
* **Updated**: [small map](/project/hashmap-small-map.md): the plan for
  locating the threshold cost (two profiles, the layout reading, readings
  SCAN, REBUILD, LAYOUT or OTHER) before any HASH-09 design.

## 2026-11-23 (Phase 3 final tree on GCC and Clang)

* **Updated**: [unit-test baseline](/project/unit-test-baseline.md): the
  Phase 3 final tree `19e5e4ad26` on CachyOS, GCC and Clang `--test`
  1601/1601 (9 skipped), `*Fork*` 98/98, the dev builds with the three kept
  macros on 99/99, smoke passed.
* **Updated**: [ALLOC-02](/project/alloc-vs-pool.md) results of the
  exploratory override (`FORK_BACKEND_ALLOCATOR=3`) on Clang: suite, Fork
  cases with the allocator scope and smoke pass; GCC not built; not
  measured (Phase 3.1, ALLOC-04).

## 2026-11-23 (Phase 3 final: nothing accepted, five candidates deleted)

* **Updated**: every Phase 3 candidate entry has its final decision: all
  rejected on MSVC, which is final (acceptance needs every compiler), so no
  default changed and the GCC and Clang series were not run (user decision).
  Deleted, code last at `e2c08be5d2`: [node pool](/project/hashmap-node-pool.md),
  [power-of-two capacity](/project/hash-pow2-mixer.md),
  [rapidhash](/project/rapidhash-byte-hash.md) with `thirdparty/rapidhash/`,
  [SIMD tags](/project/hash-simd-tags.md) (its +16 bytes per table also fail
  amendment C); the [slot array](/project/hashmap-slot-array.md) never had
  code. Kept, off by default, revised in Phase 3.1:
  [mimalloc](/project/mimalloc-allocator.md),
  [StringName and pointer table hashes](/project/table-key-hash.md),
  [small map](/project/hashmap-small-map.md).
* **Updated**: [ALLOC-02](/project/alloc-vs-pool.md) final decision: neither,
  FINAL_BASE empty; [container contracts](/project/container-contracts.md)
  candidate table in its final state; [family shares](/project/family-shares.md)
  Phase 3 outcome for allocation and hash tables;
  [noise floors](/project/benchmark-noise-floors.md): the Linux peak and
  tiny-maps floors moved to Phase 3.1 (BENCH-13);
  [unit-test baseline](/project/unit-test-baseline.md): the MSVC summary of
  the final tree and its Linux status (pending).

## 2026-11-23 (core design review)

* **Added**: [Godot core designs against current C++ practice](/project/core-design-review.md)
  (draft, research only, nothing built or measured): thirteen core designs
  checked in the tree and against WG21 papers, library docs and Agner Fog's
  manuals, each with whether the fork can change it, its merge cost and
  whether it is worth a candidate. HashMap is already the node variant of
  current open-addressing tables; atomics are acquire/release, not
  `seq_cst`; upstream already replaced `dynamic_cast` in `cast_to`. Ranked
  shortlist: mimalloc with a peak-memory fix, StringName/pointer hash
  follow-up, small map without the threshold cliff, fewer refcount
  operations at call sites (CALL-07), StringName without the global mutex
  (VAR-03).

## 2026-11-23 (hash candidates on MSVC, 03-10)

* **Updated**: the six hash candidate entries have their rules (written and
  amended before the first series) and their MSVC results, provisional
  until GCC and Clang: [slot array](/project/hashmap-slot-array.md) not
  measured (no binary); [power-of-two capacity](/project/hash-pow2-mixer.md)
  value 1, FAIL (engine); [StringName and pointer table hashes](/project/table-key-hash.md)
  FAIL (engine), both targets faster; [rapidhash](/project/rapidhash-byte-hash.md)
  FAIL (gate), and xxHash 0.8.4 shows no slowdown against 0.8.3;
  [SIMD tags](/project/hash-simd-tags.md) FAIL (engine);
  [small map](/project/hashmap-small-map.md) threshold 8, FAIL (engine).
  The layout sentinel moved control rows in 12 of 14 micro series, so only
  rapidhash has an MSVC micro gate reading.
* **Added**: [transient MSVC internal compiler errors](/mistakes/transient-msvc-internal-compiler-errors.md).
* **Updated**: [bench variants filled the disk](/mistakes/bench-variants-filled-the-disk.md):
  cleanup deletes the variant's static libraries too.
* **Tooling**: `bench.py` `MICRO_HEADERS` includes `thirdparty/xxhash/xxhash.h`,
  so `micro --prev` compiles the previous side's xxHash.

## 2026-11-22 (HASH-07 candidate, every candidate in one build)

* **Added**: [Small-map HashMap without an index](/project/hashmap-small-map.md)
  (HASH-07, draft): `FORK_BACKEND_HASHMAP_SMALL`, the threshold; no index
  at or below it, list walk, index built from the list past it; built and
  tested alone (`small8`) and with every other Phase 3 macro on
  (`allhash`); timings to come from 03-10.
* **Updated**: [container contracts](/project/container-contracts.md): the
  Phase 3 candidates table (every macro, its values, what it changes, the
  pins that cover it) and the five threshold pins.

## 2026-11-22 (HASH-06 candidate)

* **Added**: [SIMD tag probing for AHashMap and HashSet](/project/hash-simd-tags.md)
  (HASH-06, draft): `FORK_BACKEND_HASH_TAGS`, one control byte per slot
  matched 16 at a time (SSE2, SWAR fallback), AHashMap dense and HashSet in
  its D013 block; built and tested, timings to come from 03-10.
* **Updated**: [container contracts](/project/container-contracts.md): the
  one-hash, growth-point and empty-table pins for AHashMap and HashSet.

## 2026-11-22 (HASH-04 and HASH-05 candidates, public hash outputs pinned)

* **Added**: [StringName and pointer table hashes](/project/table-key-hash.md)
  (HASH-05, draft): `FORK_BACKEND_TABLE_KEY_HASH`, StringName keys hashed by
  their data pointer and pointer keys by one multiply inside
  `hash_table_key()`; built and tested, timings to come from 03-10.
* **Added**: [rapidhash V3 against wyhash](/project/rapidhash-byte-hash.md)
  (HASH-04, draft): `FORK_BACKEND_BYTE_HASH`, rapidhash V3 vendored at tag
  `rapidhash_v3`; xxHash updated to 0.8.4 in its own commit, same outputs.
* **Updated**: [container contracts](/project/container-contracts.md): the
  public hash outputs (`String`, `StringName`, `Variant`,
  `HashMapHasherDefault`) pinned as literals recorded from the control
  before any hash change (`[Fork][Hash]`).

## 2026-11-22 (HASH-02 and HASH-03 candidates)

* **Added**: [HashMap slot array](/project/hashmap-slot-array.md) (HASH-02,
  draft): design written against the 2026-11-15 result (no second index, no
  per-entry state, 12 to 8 index bytes per slot), then rejected by the D-10
  gate before building: it needs the node pool, and the provisional MSVC
  baseline is empty; without stable node indices the layouts left cost 16 or
  about 14 bytes per slot.
* **Added**: [power-of-two capacity with a mixer](/project/hash-pow2-mixer.md)
  (HASH-03, draft): `FORK_BACKEND_HASH_POW2` 1 and 2 in HashMap and HashSet,
  built and pinned (constant hasher, empty tables, String, StringName, int64
  and pointer keys); timings to come from 03-10.

## 2026-11-22 (ALLOC-02 on MSVC)

* **Updated**: [ALLOC-02](/project/alloc-vs-pool.md) "Results (MSVC)" and
  "Decision (MSVC, provisional)": alloc (-23.1% on
  `script:script@template_release`, ACCEPT) and both (-23.9%) fail on
  REGRESSION rows (hash lookups that allocate nothing, gdbench peak memory
  +56-72%), pool (+2.4%, within noise) fails on 82 rows; the provisional
  MSVC baseline is empty. Pool reallocs explained by its page table; tiny
  maps cost +9.4% bytes at 2 elements and +48% at 8. Step 5 (purge delay)
  not taken.
* **Updated**: MSVC results in [mimalloc allocator](/project/mimalloc-allocator.md)
  and [HashMap node pool](/project/hashmap-node-pool.md).
* **Updated**: [noise floors](/project/benchmark-noise-floors.md): MSVC micro
  floors refreshed (median 7.3%) with the 16 tiny-maps cases.
* **Updated**: [appraiser mistake](/mistakes/windows-appraiser-busies-bench-cpus.md):
  stopping `InventorySvc` fixed it.

## 2026-11-22 (Windows Compatibility Appraiser and the bench CPUs)

* **Added**: mistake [Windows Compatibility Appraiser busied the bench
  CPUs](/mistakes/windows-appraiser-busies-bench-cpus.md): the
  `CompatTelRunner.exe` appraiser held a bench core at 84-92% for more than ten
  minutes, in back-to-back instances, so `bench.py check` failed at the 10%
  limit and the ALLOC-02 window was lost. The scheduled task was
  disabled: the scans come on demand from `InventorySvc`, started while
  the micro A/A built and ran new binaries. Stop the service for the
  session or wait out the scans after building; never raise `--max-load`.

## 2026-11-22 (ALLOC-02 rules and runner options)

* **Added**: [ALLOC-02 decision entry](/project/alloc-vs-pool.md) (draft)
  with its rules stated before any measurement: the four same-source
  builds, target rows per compiler (MSVC `script:script`, GCC and Clang
  `scene:instance:10000`, template_release), the `bench.py verdict` pass
  rule, the count rules, the tiny-maps report and the baseline rule; plus
  the exploratory Linux-only override variant (`FORK_BACKEND_ALLOCATOR=3`,
  mimalloc as the process-wide malloc), reported beside the series and
  never part of the baseline.
* **Updated**: [benchmark protocol](/tooling/benchmark-protocol.md):
  `compare --build-only`, `--base-defines` (compare and micro) and the
  `verdict` subcommand, the mechanical reading of a series that changes no
  rule.

## 2026-11-22 (HashMap node pool candidate)

* **Added**: [per-map HashMap node pool](/project/hashmap-node-pool.md)
  (HASH-01 candidate, draft) behind `FORK_BACKEND_HASHMAP_POOL` (default 0):
  geometric pages from one node, two page pointers in the map and a table
  from the third page, an intrusive free list, the pool moved with the map
  and released by `clear()` and the destructor. Seven new `[Fork][HashMap]`
  pins (move after the source is destroyed, clear then insert, copy
  independence, reserve, page boundaries, re-insert address, node memory)
  pass on the control and the pool in production and dev tests builds.
  Map object 40 to 72 bytes (MSVC x64).
* **Added**: the tiny-maps micro case (D-05, `hashmap_tiny_ptr_*`,
  `hashset_tiny_ptr_*`, 10,000 maps of 1, 2, 3 and 8 keys) in the
  [micro tier](/tooling/benchmark-protocol.md); its untimed `live_bytes` and
  `allocs` are in the pool entry: same bytes at 1 and 3 elements (3: 20%
  fewer allocations), +9.4% bytes at 2 and +48% at 8 (30% fewer
  allocations). Across the matrix the pool cuts allocations by orders of
  magnitude but holds up to 2N-1 nodes at power-of-two sizes and keeps
  erased nodes until `clear()`.
* **Updated**: [unit-test baseline](/project/unit-test-baseline.md) (1576
  cases, 9 skipped).

## 2026-11-22 (allocator mismatch audit)

* **Added**: [allocator mismatch audit](/project/allocator-audit.md): every
  block crossing `Memory::` checked before the mimalloc candidate is
  measured (590 allocation call sites, 178 `memfree`/`memrealloc` sites, 13
  hook tables, GDExtension, C#, PhysX, Blast, Flow, Streamline, Aftermath and
  D3D12); no mismatched pair. Full `--test` with `FORK_BACKEND_ALLOCATOR=1
  MI_DEBUG=1` matches the controls in production (1569), template_release
  (1545) and dev (1569) tests builds with no `mimalloc:` line; smoke passes
  on the production candidate. [mimalloc candidate](/project/mimalloc-allocator.md)
  entry (draft, results to come).
* **Fixed**: two upstream bugs in `ScriptIterator` (text server): after a
  script run with more than 32 emoji runs the freed emoji stack was used and
  freed again (mimalloc's debug checks report it without the fix), and the
  emoji and bracket stacks moved to the heap without their first entries,
  which gave garbage script ranges and an out-of-bounds string read in
  shaping (2 of 7 control `*Fork*` runs crashed).
  Pinned by `[Fork][Memory]` cases in `tests/fork/test_fork_memory.cpp`,
  which also pin realloc to 0, realloc and aligned round trips.
* **Found**: the Windows dev-build smoke (new: `smoke.ps1 -Dev`) fails the
  path tracer and DDGI checks on the control too (a dev-only raytracing-list
  usage check, a loader message); left open.
* **Updated**: [unit-test baseline](/project/unit-test-baseline.md),
  [new translation-unit assumptions](/mistakes/new-translation-unit-assumptions.md).

## 2026-11-21 (mimalloc allocator candidate)

* **Added**: mimalloc 3.7.0 (`1ed67b5156a7`, MIT) vendored in
  `thirdparty/mimalloc/` as the ALLOC-01 candidate behind
  `FORK_BACKEND_ALLOCATOR` (default 0). `core/os/fork_mimalloc.c` compiles
  it only when the macro is 1, so the control links no mimalloc code;
  `memory.cpp` calls it directly, nothing overrides `malloc` or
  `operator new`. The micro harness compiles the wrapper as C on Windows
  and Linux and hashes it in `meta.json`
  ([benchmark protocol](/tooling/benchmark-protocol.md)). No measurement
  yet: the runner and micro runs of this change were smoke runs.
* **Updated**: [new translation-unit assumptions](/mistakes/new-translation-unit-assumptions.md):
  two mimalloc headers missed by an include grep, and cl refusing
  `/std:c++20` with `/std:c17` in one call.

## 2026-11-21 (runner review fixes)

* **Fixed**: from the Phase 2 code review of the runner: `micro --target
  micro/<case>` never reached the accept rule (every micro case has the
  spec `micro`); a target that got slower read WITHIN-NOISE instead of
  REGRESSION, which hid a slowed case of a multi-case target; A/A floors
  now store the pairs they were measured from; negative counts are
  values, not n/a; a gdbench pin whose ITERATIONS line can't be reduced
  is refused; `analyze.py` keeps the file of a `file:?` frame; the Linux
  runner reads its own peak before starting a child; `bench.py` needs
  Python 3.12 and says so at once. No stored floor, share or decision
  changes (every floor series had its full n; all 63 family files are
  identical with the fixes). Rules in the
  [benchmark protocol](/tooling/benchmark-protocol.md).

## 2026-11-21 (GCC and Clang floors, counters and final family decisions)

* **Added**: GCC 16.2.1 and Clang 23.1.5 A/A floors (1942 each) in
  `devtools/bench/floors.json`, MSVC's 1959 unchanged, with the CachyOS
  conditions, perf counters (instructions, IPC, cache misses) next to
  the medians and the Linux micro floors in
  [the noise floors](/project/benchmark-noise-floors.md); Linux shares
  and the final decisions in [the family shares](/project/family-shares.md):
  build allocation, hash tables and CowData, skip formatting and
  trees/lists; Variant containers kept on the table (build) against the
  rule's skip, as two Linux workloads clear their floors; the targets
  moved to Linux workloads.
* **Fixed**: the Linux runner read the runner's own 603 MiB peak for
  every smaller workload (it hashed the level pack in one read; Linux
  starts a child's `ru_maxrss` there): hashes in chunks now, refuses a
  child peak not above its own, and the 34 affected floors are left out
  until the next CachyOS session. `analyze.py` counts glibc's
  `[unknown]` allocator frames (`malloc/malloc.c`) as allocation (up to
  +27 points on Linux) and reads repository-relative paths (the "godot
  (no line)" 30%); `perf record --user-callchains` at paranoid 2;
  `perf_to_tsv.py` reads perf 7.3's call-graph header; Clang profiles
  skip binutils `addr2line`.
* **Added**: mistakes
  [peak memory read the runner's](/mistakes/child-peak-rss-inherits-the-runners.md)
  and [pgrep -f matched its own shell](/mistakes/pgrep-f-matches-its-own-shell.md).

## 2026-11-21 (Linux builds, tests and smoke)

* **Added**: [Linux builds](/project/linux-build.md): on CachyOS (same
  PC), `7b81582fab` builds with GCC 16.2.1 and Clang 23.1.5 (all five
  builds, all eight PhysX SDK patches), `--test` passes 1570/1570 on both
  (six more upstream `[UDSServer]` cases than MSVC), `[Fork]` 67/67 on
  GCC, Clang and the dev build, smoke 4/4. Rows in the
  [unit-test baseline](/project/unit-test-baseline.md); the C++20 `[=]`
  deprecation (WR-06, 17 lambdas in godot_physx) confirmed on both.
* **Fixed**: GCC test compile error in `test_hash_set.cpp` (`uint64_t` is
  `unsigned long` on Linux); 762 Clang override warnings from one
  `override` in `renderer_scene_cull.h`; both smoke scripts run the editor
  check first, so a fresh example clone gets its class cache.
* **Added**: mistakes
  [an ext4 image on NTFS as the build disk](/mistakes/ext4-image-on-ntfs-build-disk.md)
  and [zsh does not split an option string](/mistakes/zsh-unquoted-args-not-split.md).

## 2026-11-21 (Linux adapter of the benchmark runner)

* **Added**: `devtools/bench/bench_linux.py`, the Linux half of
  `bench.py` ([benchmark protocol](/tooling/benchmark-protocol.md),
  "Linux"): P-cores from the `cpu_core` PMU, `wait4` peak RSS and CPU
  time, read-only checks that print their fix (governor, EPP, boost,
  sched_ext, the `IgnorePkg` compiler hold, `perf_event_paranoid`),
  `scons` bench builds with `--compiler gcc|clang`, `--counters`
  (`perf stat` on `cpu_core` after the timed rounds, never judged) and
  `profile` through `perf record` and `perf_to_tsv.py`. Written and
  tested on fixtures on Windows; the CachyOS session (02-12) only
  measures.

## 2026-11-21 (MSVC noise floors and family shares)

* **Added**: [A/A noise floors](/project/benchmark-noise-floors.md) for
  every suite workload, metric and build type and every micro case on the
  i9-14900K with MSVC (`devtools/bench/floors.json`, 1959 entries), with
  the conditions and the A/A allocation counts; and
  [family shares](/project/family-shares.md): allocation, hash tables and
  CowData build, Variant containers, formatting and trees/lists skip, all
  provisional until GCC and Clang (02-12). Editor startup no longer spends
  most of its hash time on Theme lookups.
* **Added**: `bench.py` `SUITE` (`--workloads all`); a full compare plans
  at 27.0 min on MSVC (protocol, Budget). `micro_engine` shares one
  StringName key set per group of cases (11.1 to 5.7 s per process, the
  same 298 cases; 6 `[Bench]` test cases instead of 10).
* **Fixed**: `profile` runs `editor_startup` with its measured command
  (`--quit`); the mistake
  [a profile ran a different command](/mistakes/profile-command-differs-from-workload.md).
* **Updated**: the Ryzen numbers in
  [core CPU profiles](/project/core-cpu-profiles.md) and
  `docs/benchmarks/scene-runtime.md` are marked superseded (hypotheses
  from other hardware); the unit-test baseline counts 9 skipped cases.

## 2026-11-21 (profile and container drivers deleted)

* **Removed**: the profile driver (`devtools/profile/profile.ps1`,
  `core_workload.gd`) and the container driver
  (`devtools/test/core_templates_bench.py`, `core_templates_bench.cpp`),
  against the numbers in [the migration record](/project/benchmark-driver-migration.md);
  `bench.py` is the only benchmark driver now.
* **Updated**: `math_simd_bench.py`, `unique_array_bench.py` and
  `local_vector_copy_candidate.py` compute `ROOT` themselves and take
  `ensure_idle` from `devtools/bench/bench_windows.py`;
  `devtools/README.md`, `devtools/profile/README.md`, the core
  modernization docs (a note under each historical table), the template
  benchmark, storage and C++20 entries, the container A/B success, the
  layout-control success and the benchmark protocol point at
  `bench.py micro`, `bench.py profile` and `devtools/bench/workloads/script.gd`.

## 2026-11-21 (old benchmark drivers reproduced; scene driver deleted)

* **Added**: [the migration record](/project/benchmark-driver-migration.md):
  on the same binaries `bench.py` reproduces the scene driver (instance
  and churn at 10k nodes within 3%, node counts and memory identical),
  the container driver (same-code cases within 1% once the runner's
  allocation counter is accounted for; the integer-map rows are different
  workloads in the matrix) and the profile driver (script-mode directory
  shares within 0.7 points), with the case-name mapping.
* **Removed**: the scene driver (`devtools/test/scene_bench.ps1` and
  `scene_bench.gd`); `devtools/README.md`, the scene runtime docs, the
  scene runtime kb entry and the bench project's header now point at
  `bench.py` and `devtools/bench/workloads/`. The profile and container
  drivers follow in plan 02-13.

## 2026-11-21 (runner profiles and family shares)

* **Added**: `bench.py profile` samples any runner workload on the bench
  control exe it starts itself (no console-wrapper lookup) with
  `sampler.exe`, release builds included; `analyze.py families` gives
  each family's share of the busiest thread and of all busy samples by
  the innermost frame, with the bench counter excluded; `perf_to_tsv.py`
  turns `perf script` output into the same TSV, so Linux shares use the
  same rules. See `devtools/profile/README.md` and the
  protocol's [Shares](/tooling/benchmark-protocol.md) section.
* **Measured** (smoke runs, i9-14900K, MSVC, not recorded shares):
  `scene:instance:10000` on `template_release`: allocation 20.7% of the
  main thread, hash tables 7.0%, bench counter 2.5%; `script:script` on
  the editor: allocation 22.4%, CowData 7.4%, hash tables 5.1%.

## 2026-11-21 (in-engine StringName and Variant-key micro cases)

* **Added**: `tests/fork/test_fork_bench_variant_keys.cpp`, 10 `[Bench]`
  doctest cases, all `doctest::skip()` (BENCH-04 keys the standalone
  harness can't link): HashMap and AHashMap with StringName keys,
  `HashMap<Variant, Variant>`, Dictionary with String, StringName, int and
  Vector2 keys (insert, hit, miss, erase, iterate, copy; N = 0 to
  1048576), and StringName creation from a String or a C string and
  comparison; 298 cases, one BENCH line each. `bench.py` runs them as the
  `aa`/`compare` workload `micro_engine` (`--test --test-case=*Bench*
  --no-skip`, bench tests builds, n = 11, operations and checksum parity);
  `check` prints `disk_free_gb` and a building series refuses below 5 GB.
  See the [benchmark protocol](/tooling/benchmark-protocol.md) and the
  [unit-test baseline](/project/unit-test-baseline.md) (13 skipped now,
  nothing else changed).
* **Probe**: `tests=yes` builds and runs for `template_release`, so
  `micro_engine` covers both build types.
* **Mistake**: [benchmark build variants filled the disk](/mistakes/bench-variants-filled-the-disk.md).
* **Measured** (smoke, i9-14900K, MSVC, n = 5, not floors): one process
  about 12 s; `hit` at N = 4096 5.6 ns AHashMap StringName, 10.0 ns HashMap
  StringName, 18-19 ns Dictionary StringName and int, 34 ns Dictionary
  String; StringName from an existing String 0.42 us. A/A floors median
  30% on both build types, set by per-case outliers (about 10% of cases
  per process above 1.3x their median, process medians within 1%).

## 2026-11-21 (container micro-benchmarks with third-party controls)

* **Added**: `bench.py micro` and `devtools/bench/micro/containers_bench.cpp`
  (BENCH-04): the real Godot containers in one standalone MSVC process per
  side (`--aa`: control and a second control build; `--prev`: previous
  headers, candidate with `--defines`, control), alternating pinned
  rounds, parity of operations, checksum, live bytes and allocations, a
  floor or verdict per case. 793 Godot cases (HashMap, AHashMap, HashSet,
  RBMap, RBSet with `i64`, `ptr` and `str` keys, seven ops; List, Vector,
  LocalVector; N = 0 to 1048576) and 256 `ctl_*` rows of eight
  third-party maps fetched at pins into `devtools/out/bench/src/`
  (unordered_dense v5.3.3 MIT, gtl v1.3.1 Apache-2.0, emhash v1.3.0 MIT,
  the Boost 1.92.0 archive BSL-1.0 checked by size and sha256), never
  vendored. Comparisons print `LAYOUT-SENTINEL`; every run prints `RATIO`
  to the fastest matching control. See the
  [benchmark protocol](/tooling/benchmark-protocol.md) "Micro tier".
* **Mistake**: [a source pin named the tag object, not its commit](/mistakes/tag-object-as-commit-pin.md).
* **Measured** (smoke only, i9-14900K, MSVC 19.51.36260, n = 11,
  `--max-load 50`, bench CPUs about 20% busy, so none of these is a
  floor): one process 11.8-12.5 s; control medians HashMap `i64` hit at
  32768 14.2 ns (4.8x boost flat), AHashMap 9.5 ns (3.2x), HashMap `str`
  hit at 4096 23.2 ns (1.5x), AHashMap 18.6 ns (1.2x), RBMap `i64` hit at
  4096 43.9 ns (1.04x gtl btree), HashMap `i64` insert at 32768 54.5 ns
  (4.9x unordered_dense). A/A floors (largest of 11 paired differences):
  median 24% for Godot rows and 43% for control rows at that load. A
  same-source comparison (n = 5) printed 5 of 256 control rows moved: at
  this load the sentinel also fires on noise.

## 2026-11-21 (real level: the Godot TPS demo)

* **Added**: the runner's workload `level` (the D-08 real level): the
  Godot TPS demo (godotengine/tps-demo, MIT code, CC-BY 3.0 assets) at
  `a82f15448e`, fetched by `bench.py fetch`, never vendored; once per
  series the control editor bench build imports it and exports one `.pck`
  (`--export-pack`, a preset written into the fetched copy, no templates
  needed) that every binary runs with `--main-pack`, `override.cfg` next to
  it. `devtools/bench/workloads/real_level.gd` pins the demo's settings,
  spawns 32 extra robots through `spawn_robot()`, flies its own camera by
  frame index and reports load, instancing, main-thread and render-thread
  CPU per frame; GPU time is stored, never judged. See the
  [benchmark protocol](/tooling/benchmark-protocol.md) "Workloads".
* **Mistake**: [a level driver quit right after freeing the level's audio](/mistakes/quit-right-after-freeing-audio.md).
* **Measured** (smoke only, i9-14900K, MSVC 14.51, n=5, `--max-load 50`,
  bench CPUs 19-29% busy, so none of these is a floor): load 0.53-0.55 s,
  instancing 75-90 ms, main thread 2.9-3.1 ms and render CPU 1.5-1.6 ms per
  frame (p50), GPU 2.6 ms, peak 1.39-1.42 GB; the same `.pck` SHA-256 in
  both series. A/A floors: load 1.5-2.8%, instancing 2.8-7.0%, render CPU
  3.3-5.7%, peak memory under 0.5%, main thread 7.4-10.3%. Allocation
  counts vary by up to 0.2% between rounds (not deterministic).

## 2026-11-21 (GDScript, godot-benchmarks and editor startup workloads)

* **Added**: the runner's workloads `script:<nodes|script|instance>` (the
  `core_workload.gd` modes, 120 frames instead of a time), `gdbench` (a
  godot-benchmarks subset fetched at `ff8e67af1e`, MIT, never vendored,
  plus the fork's Dictionary benchmark; one item per case
  `gdbench/<file stem>.<method>`) and `editor_startup` (headless editor on
  a per-binary copy of `misc/large_world_test_project`, editor only,
  `n/a (editor only)` on `template_release`), `bench.py fetch`, and the
  workload table in the [benchmark protocol](/tooling/benchmark-protocol.md).
* **Mistake**: [a relative benchmark-file path went to the project folder](/mistakes/relative-path-after-project-chdir.md).
* **Measured** (smoke only, i9-14900K, MSVC 14.51, n=5, `--max-load 50`,
  bench CPUs 26-43% busy with everyday apps open, so none of these is a
  floor): allocation counts identical between A/A twins on all three
  `script` modes and all 135 `gdbench` cases on both build types.
  `editor_startup` 1.84 s wall, 690 MB peak, 32 editor workers, floor
  6.2% (wall) and 0.7% (memory). `gdbench` single-call case times are
  noisy at this load: median A/A floor 23% over 270 case rows (16% for
  cases over 20 ms); `script:instance` on `template_release` read +17.7%
  for the twin in 5 of 5 rounds. 02-10 re-measures both at the default
  load before any floor is stored.

## 2026-11-21 (allocation counter for benchmark builds)

* **Added**: [allocation counts in release builds](/project/allocation-counter.md):
  `FORK_ALLOC_COUNTERS` (default 0; `build.ps1 -Bench` sets it) counts
  `Memory::alloc_static`, `alloc_aligned_static` and `realloc_static` calls in
  per-thread slots, read through the custom monitors `fork/alloc_count` and
  `fork/realloc_count`; `scene.gd` prints `allocs=` and `reallocs=` for the
  measured frames, and the runner judges them by the count rule (`COUNTS`
  lines, `counts.csv`). `CUSTOM_BUILD.md` lists the new core hunks.
* **Measured** (i9-14900K, MSVC 14.51, n=5, `--max-load 50`): A/A counts
  identical on both workloads and build types; `scene:instance:10000`
  4,961,487 allocations (editor) and 4,961,727 (`template_release`),
  `scene:churn:10000` 96,924 and 97,164; reallocations 245,775 and 46 in
  both.

## 2026-11-20 (benchmark protocol and three-binary compare)

* **Added**: [benchmark protocol](/tooling/benchmark-protocol.md), written
  before any floor or share is measured, linked from `CUSTOM_BUILD.md`
  "Test"; runner README `devtools/bench/README.md`.
* **Changed**: `bench.py compare` runs the previous commit (built in a git
  worktree under `devtools/out/bench/wt/` with `build.ps1 -SourceRoot`), the
  candidate (`-Variant`/`-Defines`) and the same-source control, alternating
  the order every other round, and judges the candidate against the control
  only. `bench.py check` and every series read the power plan by GUID,
  parking on AC and DC, idle compilers, bench-CPU load and Game Mode, hold an
  OS file lock, check `WorkerThreadPool: 14 threads` per game binary, time
  the cold round and plan the rounds within the 30-minute budget, record the
  effective clock per round and write the full run metadata. `aa
  --write-floors` stores floors with their machine state; `compare` prints
  `RE-MEASURE-AA` when the compiler, BIOS, microcode, OS build or n changed.
  `build.ps1 -Bench -Mono` now generates the glue with the bench .NET editor.
* **Finding**: with everyday desktop apps open, the bench CPUs (P-cores 1-7)
  are 15-24% busy (mean `% Processor Utility`), with two P-cores at 40-80%;
  the E-cores stay near idle. The runner refuses above 10%, so floors and
  shares need those apps closed; the smoke runs of this step used
  `--max-load 50`.
* **Measured** (i9-14900K, MSVC 14.51, editor, n=5, smoke only):
  `scene:instance:10000` previous 8.53 ms, candidate
  (`FORK_BACKEND_SELFTEST=1`) 8.55 ms, control 8.49 ms, candidate +0.72%
  against the control and previous -0.22%; `scene:churn:10000` A/A floor
  1.44% (frame) and 0.35% (peak working set), then candidate +0.71%:
  WITHIN-NOISE. Effective clock of the bench CPUs 5.0-5.5 GHz, no round
  flagged.

## 2026-11-20 (benchmark runner, first slice)

* **Changed**: tooling only, no concept yet (the protocol page comes with
  the rest of the Phase 2 runner). `devtools/bench/bench.py aa` builds a
  control and an A/A twin of editor and `template_release`
  (`build.ps1 -Bench`: `debug_symbols=yes disable_path_overrides=no`,
  suffix `bench`/`bench.aa`, the daily binaries untouched), runs them
  pinned to P-cores 1-7 (mask `0xfffc`, found by EfficiencyClass) on the
  benchmark power plan with parking off, reads peak working set and CPU
  time from the OS, and prints the sign-test rule and an A/A floor.
  `test_bench.py` checks the sign test, verdict and skip rules.
* **Finding**: a template build on a project the editor never opened
  prints `ERROR: Could not load global script cache.`; the runner writes an
  empty cache into the bench project's ignored `.godot/` so its error rule
  can stay strict.
* **Measured** (i9-14900K, MSVC, n=5, smoke check only, not a floor to
  judge with): `scene:instance:10000` frame p50 8.1-8.6 ms (editor) and
  7.1-7.7 ms (`template_release`); largest A/A paired difference 1.1% and
  5.3% (editor, two series) and 5.8% (`template_release`); peak working
  set 114 MB / 94 MB, floor 0.7-0.8%.

## 2026-11-20 (phase 1 review fixes)

* **Added**: mistake [a one-element array return ran the command "p"](/mistakes/powershell-one-element-array-return.md)
  (`Get-SconsPython` in `devtools/common.ps1` now returns with the unary comma).
* **Changed**: [the 2026-11 sync](/project/fork-sync-2026-11.md) lists the
  fork fixes on top of the NVIDIA crash handler, `error_backtrace` and the
  Windows filesystem scan, to re-apply on the next NVIDIA port.
* **Changed**: `CUSTOM_BUILD.md` "Diverged core files": `error_backtrace.cpp`
  and `.h` are now owned by NVIDIA and the fork.

## 2026-11-20 (CowData, Variant containers and C# layouts)

* **Changed**: [container contracts](/project/container-contracts.md) pin
  CowData, String, Packed arrays, Array, Dictionary and StringName (24 new
  `[Fork]` cases and a GDScript `for k in dict` mutation script), and the
  layouts the C# glue reads: `static_assert`s in `core/templates/cowdata.h`,
  `core/variant/array.cpp` and `core/variant/dictionary.cpp`, tied to the
  `runtime_interop.cpp` formula, plus a run-time header read. No suspected
  bug found.
* **Changed**: [unit-test baseline](/project/unit-test-baseline.md) has the
  contracts (MSVC) row: 1564 cases, 0 failed, 3 skipped.
* **Changed**: `CUSTOM_BUILD.md` ("Fork-specific code to preserve" and
  "Diverged core files" for the three layout-assert hunks).

## 2026-11-20 (container contracts)

* **Added**: [container contracts and the backend switch](/project/container-contracts.md):
  `core/templates/fork_backends.h` (`FORK_BACKEND_SELFTEST`, 0 = upstream)
  and `build.ps1 -Variant -Defines -Dev` build a same-source control and
  candidate side by side; 42 contract cases in `tests/fork/` pin HashMap,
  AHashMap, HashSet, RBMap, RBSet and List behavior, pass in the
  production and dev tests builds; no suspected bug found.
* **Changed**: `CUSTOM_BUILD.md` ("Fork-specific code to preserve",
  "Diverged core files", Test). The full `--test` run on the C++20 (MSVC)
  tests build is now 1540 cases, 0 failed, 3 skipped (1497 plus the 43
  `[Fork]` cases).

## 2026-11-20 (C++20)

* **Added**: [the engine switched to C++20](/project/cpp20-switch.md):
  upstream PR godotengine/godot#100749 (head `6619728124`) ported as is,
  floors raised to GCC 11, Clang 14 and Visual Studio 2022; on MSVC no
  extra breakage and no new warning.
* **Changed**: [unit-test baseline](/project/unit-test-baseline.md) has
  the C++20 (MSVC) row: 1497 cases, 0 failed, 3 skipped. Smoke passes.
* **Changed**: `CUSTOM_BUILD.md` (C++20 in "Fork-specific code to
  preserve", Build and "Diverged core files"); three fork benchmark
  scripts compile with `/std:c++20`.

## 2026-11-20 (NVIDIA part of the sync)

* **Changed**: [sync to Godot 4.8-beta4](/project/fork-sync-2026-11.md)
  has an NVIDIA section: `49a825dc52` is a force-push on the same base;
  N1 (crash handler, backtrace API, `c940f8c0ba`) and N2 (faster editor
  filesystem scan, `bdb3398d56`) ported as own commits, N3 and N4
  skipped, N5-N17 deferred.
* **Changed**: [unit-test baseline](/project/unit-test-baseline.md) has
  the post-NVIDIA row: 1497 cases, 0 failed, 3 skipped. Smoke passes.
* **Added**: [a version name change didn't reach the exe after an
  incremental build](/mistakes/version-name-incremental-build.md).
* **Changed**: `CUSTOM_BUILD.md` sync state log (NVIDIA cell of
  2026-11-19), `PATHTRACER_TESTING.md` findings log.

## 2026-11-20 (sync to Godot 4.8-beta4)

* **Added**: [sync to Godot 4.8-beta4 and PhysX module 1302f909ca](/project/fork-sync-2026-11.md):
  upstream `b070e63b16` merged into `dev` (`d08c7580f4`; conflicts in
  the Modern theme's tooltip style and `thirdparty/README.md`, both
  combined), PhysX module updated by a 3-way patch (`2b7e93d07e`,
  `Color::components` adapted). NVIDIA `49a825dc52` not taken yet;
  diginaat has nothing to take.
* **Changed**: [unit-test baseline](/project/unit-test-baseline.md) has
  the post-sync row: 1497 cases, 0 failed, 3 skipped. Smoke passes.
* **Changed**: `CUSTOM_BUILD.md` sync state log row for 2026-11-19.

## 2026-11-20 (unit-test baseline)

* **Added**: [unit-test baseline](/project/unit-test-baseline.md): the
  pre-sync tree (`143b8865d6`) passes the whole `--test` suite (1482
  cases, 0 failed, 3 skipped on purpose) and the smoke tests.
* **Changed**: `devtools/build/build.ps1` builds with the Python that has
  SCons (`Get-SconsPython` in `devtools/common.ps1`), works when started
  from Git Bash through `powershell.exe` (clears `MSYSTEM`), and has
  `-Tests` for the unit-test build.

## 2026-11-17 (release 0.10.3)

* **Released**: `godot4.8-beta-diginaat-physx-v0.10.3` at `db5506be7d`
  (project manager warning instead of a forced backup, D040), editors and
  export templates, standard and .NET; smoke passed for both.

## 2026-11-17 (project manager warning)

* **Changed**: the project manager no longer forces a backup before this
  build first opens a project; it shows a "Your Project Can Break" warning
  with "Open Anyway" and "Cancel" instead (D040, replaces D021).
* **Mistake**: [GUI clicks on a shared desktop](/mistakes/gui-clicks-on-a-shared-desktop.md)
  captured more than the test window.

## 2026-11-17 (release 0.10.2)

* **Released**: `godot4.8-beta-diginaat-physx-v0.10.2` at `09b6ec558f`
  ([shader permutations](/project/shader-permutations.md): feature groups,
  per-shader skipped variants, pruned transparent precompiles, full-key
  pipeline maps, freed load buffers, SDFGI binding fix), editors and export
  templates, standard and .NET; smoke passed for both.

## 2026-11-17 (shader permutations, step 1)

* **Started**: shader and pipeline permutation work on
  `feat/shader-permutations`; audit, counters and benchmark in
  `docs/shader-permutations/memory.md`. Baseline: 120 materials, cold,
  stall the frame that adds them for 146 s (driver pipeline builds: 1577 s
  CPU); 22 of 28 scene shader variants per material are never used.
* **Fixed**: freed compiled shader bytes and the loaded Vulkan PSO cache
  after use (warm memory 353 to 101 MB, same speed).
* **Mistake**: [warm runs on a new exe](/mistakes/warm-runs-on-a-new-exe.md)
  measured NVIDIA's per-exe driver cache.
* **Done**: [shader permutations](/project/shader-permutations.md): feature
  groups, pruned transparent precompiles, full-key pipeline maps, per-shader
  skipped variants, SDFGI binding fix; cold stall 146 to 95 s (Vulkan), 239
  to 97 s (D3D12), warm 2.4 to 0.65 s, memory 353 to 84 MB.

## 2026-11-17 (release 0.10.1)

* **Released**: `godot4.8-beta-diginaat-physx-v0.10.1` at `c968713b0b`
  (GPU-driven instances on by default, scene runtime, core containers,
  PhysX module `847b2ca459`), editors and export templates, standard and
  .NET; smoke passed for both.
* **Mistake**: [an interrupted .NET build](/mistakes/interrupted-mono-build-shared-objects.md)
  left mono-configured objects that broke the next standard link.

## 2026-11-16 (PhysX module sync)

* **Synced**: `modules/godot_physx` to uno1982 `847b2ca459` (56 commits:
  groom hair simulation with an optional Alembic importer, Blast
  background fracture, XR lens effects, PXTGI fixes, icons). Five
  conflicts were the fork's `PS3DE::` enum names and doc wording; one
  include added for master's `node_3d_editor_viewport.h`. SDK pin
  unchanged. NVIDIA unchanged since the 2026-11-07 decision.

## 2026-11-16 (scene runtime: M9, complete)

* **Added**: [scene runtime optimization](/project/scene-runtime.md), the
  finished work's page. Base against final: instancing 2.2x / 10.7x
  (10k / 100k), churn 2.8x / 11.4x, `heavy` -41% at 100k, 100k processing
  nodes -44%; extension API identical; large-world suite and smoke pass.

## 2026-11-16 (scene runtime: M5 rest, not built)

* **Decision**: the remaining per-child allocations (children map
  elements, owned list elements) are about 2% of instancing and churn;
  the open-addressing map would change child notification order, a shared
  pool is not worth its global state. Nodes already have no signal mutex.

## 2026-11-16 (scene runtime: M7 skipped, M8 no change)

* **Finding**: 2D needs no counterpart of M2-M4: groups and the children
  cache are in `Node`, and `CanvasItem::_notify_transform()` already stops
  at invalid nodes; 2D rendering takes local transforms, so nodes stay
  invalid and moves stop at their origin (`parents2d` 100k: 0.10 ms).
  `heavy2d` and `parents2d` added to the scene benchmark.

## 2026-11-16 (scene runtime: M6)

* **Implemented**: the process loop prefetches the next nodes' cache
  lines; 100k processing nodes were about 115 ns each in DRAM misses.
  `native` (100k Timers) 10.9 to 6.5 ms, `script` 100k -5%.

## 2026-11-16 (scene runtime: M5)

* **Implemented**: a node's groups in an ordered vector instead of a
  HashMap (one allocation instead of three), and no `StringName` built per
  node in scene instancing. `instance` -20-24%, `churn` -8-10%; each node
  24 bytes smaller.

## 2026-11-16 (scene runtime: M4)

* **Implemented**: Node3D transform propagation stops at dirty children
  that a propagation walked since the last transform notifications
  (`SceneTree::xform_change_epoch`); no work per notification. `heavy`
  (MeshInstance3D, headless) op 100k 53.6 to 36.2 ms, 10k -12%; `wide`,
  `parents` within 1.3%.
* **Mistakes**: [renderer-bound frame time](/mistakes/renderer-bound-frame-for-scene-changes.md)
  (code layout moved windowed runs 2-11%) and
  [five builds of one milestone](/mistakes/iterated-builds-instead-of-design.md).

## 2026-11-16 (scene runtime: M3)

* **Implemented**: `SceneTree::remove_from_group` nulls the member's
  recorded slot instead of searching and shifting; readers compact the
  holes in order. `churn` 100k 47.5 to 9.05 ms, `instance` 100k 812 to
  247 ms; controls unchanged. With M1, groups no longer make node churn and
  instancing quadratic.

## 2026-11-16 (scene runtime: M2)

* **Implemented**: removing a child leaves a hole in the parent's children
  cache; the next reader compacts it in place instead of rebuilding and
  sorting it. `churn_read` (new scenario: reads after removals) -15-17%,
  the profiled node workload -6.4%; scenarios without reads unchanged.
* **Finding**: a new per-node field outside existing padding made `wide`
  at 100k nodes 9% slower; moved into a bool's padding, no cost.

## 2026-11-16 (scene runtime: Phase 0 and M1)

* **Started**: data-oriented SceneTree work on `feat/scene-runtime`:
  docs/architecture/hybrid-scene-runtime.md (three approaches, targeted
  fixes chosen), docs/implementation/scene-runtime-roadmap.md,
  docs/benchmarks/scene-runtime.md, docs/scene-runtime/MEMORY.md; scenario
  benchmark `devtools/test/scene_bench.ps1` (12 scenarios, 1k-100k nodes).
* **Finding**: groups make scene instancing and node churn quadratic (a
  linear duplicate check per added member, a search and shift per removed
  one); 100k-node trees are memory-bound (about 1.45 KB per Node3D).
* **Implemented**: M1, the duplicate check only in dev builds: scene
  instancing of 100k nodes per frame 2,002 to 798 ms, churn 95.5 to 46.4 ms.

## 2026-11-16 (core: DynamicBVH volumes in SSE, D014)

* **Implemented**: `DynamicBVH::Volume` in aligned 16-byte corners with
  SSE2 kernels on x86-64 single precision, bit-identical to the scalar code;
  first `DynamicBVH` unit test (brute force). Node churn -2.6% against a
  scalar control build. docs/core-modernization/phases/04-x86-simd.md.
* **Success**: [a control build of the same source](/successes/control-build-for-layout-effects.md)
  showed that a 3% instancing "regression" was code layout, not the change.

## 2026-11-16 (core: HashMap one block, not kept)

* **Tried**: `HashMap`'s two arrays in one block, as D013 did for
  `HashSet`. No measurable change on three workloads (differences of both
  signs within the spread); reverted. docs/core-modernization/phases/02-hashing.md.

## 2026-11-16 (core: one allocation per HashSet, D013)

* **Implemented**: `HashSet` keeps its index arrays and keys in one block
  (one allocation per table and resize instead of four);
  `DependencyTracker::update_end()` uses a `LocalVector`. Scene instancing
  12.58 to 11.69 ms per frame, node churn 14.84 to 14.59 ms; large-set
  microbench neutral. docs/core-modernization/phases/02-hashing.md.

## 2026-11-16 (core: CPU profiles, lock-free RID ownership checks, D012)

* **Added**: `devtools/profile/`, a user-mode stack sampler (no elevation)
  with inlined frames and summaries by directory, type and caller.
* **Finding**: [where engine CPU time goes in core code](/project/core-cpu-profiles.md):
  hash lookups 3-16% of the busiest thread; scene instancing 21% in RID
  checks, locks and refcounts and 14% in heap calls; the callers' patterns
  cost more than the container internals.
* **Implemented**: thread-safe `RID_Alloc::owns()` lock-free on x86-64
  (D012); scene instancing 13.83 to 12.37 ms per frame, node churn
  unchanged. Upstream's all-CPU version was reverted for an Apple-Silicon
  bug (godotengine/godot#114900).

## 2026-11-15 (core templates: keep only the measured wins)

* Dropped the packed storage and robin-hood index migration (numeric hash
  tables 1.3-2.6x slower, 50-57% more live bytes); the working tree was
  saved on a local backup branch first. [Decision](/project/core-template-storage.md).
* Kept the byte hash for String/CharString keys inside HashMap, AHashMap and
  HashSet: String-key hits 0.62x (16 characters) and 0.55x (128) of the old
  time, integer tables and memory unchanged, full unit suite passes.
  [Numbers](/project/core-template-benchmarks.md).
* Recorded the specialized copy-only LocalVector run: small copies neutral,
  256+ elements 2.6-5x faster; the earlier small-copy regression was the
  harness. Bulk copy stays. [Evaluation](/project/unique-array-evaluation.md).

## 2026-11-15 (GPU path: no command uploads, D039)

* **Implemented**: the GPU instance path clears its indirect commands on
  the GPU and the cull writes each filled command's index count; bucket
  data is uploaded only when it changes; shadow rows test visibility first.
  No GPU change on the game level beyond the spread; `unique_lod_2k` GPU
  0.44-0.46 to 0.41-0.43 ms. docs/renderer/benchmarks.md, D039.
* **Finding**: stage timestamps put the GPU path's remaining cost on the
  level in its draws (about 50-60 ns more per draw in depth-only passes),
  not in the culls (camera below 0.01 ms, a shadow batch about 7 us). Not
  the indirect draw either: direct draws with read-back counts (temporary
  build) gained at most 0.03 ms. HZB occlusion does not run on the level
  (MSAA 2x).
* **Updated**: [D3D12 copy mistake](/mistakes/d3d12-buffer-copy-then-compute-write.md):
  a GPU clear before compute writes works there.
  [Mistake](/mistakes/fix-before-locating-the-cost.md): built the fix
  before timing the stages.

## 2026-11-15 (GPU path on game levels, D038)

* **Implemented**: the GPU path draws only the commands a listed member can
  fill (CPU copy of the cull's LOD choice, walked when the instances are
  not many more than the commands), per-pass shadow stats, and
  `gpu_instances/shadow_min_casters` (small shadow passes on the CPU list).
  Game level loss 0.27-0.30 to 0.05-0.12 ms; new bench case
  `unique_lod_2k`. docs/renderer/benchmarks.md, D038.
* **Implemented**: all shadow passes of a render culled in one dispatch
  (`MODE_SHADOW_BATCH`); the level is +0.04-0.08 ms, inside the A/A floor.
* **Finding**: the loss was the shadow passes' fixed cost (omni cube
  faces), not the empty draws the earlier entry suspected.
  [Mistake](/mistakes/separate-runs-order-bias.md).

## 2026-11-15 (GPU path on a real level)

* **Finding**: in a game level with many unique meshes and few copies each,
  the GPU instance path doubles the draw count and costs 0.15-0.3 ms of GPU
  time against the CPU path (3 alternating pairs). Recorded under known
  problems in docs/renderer/MEMORY.md; the level now sets
  `gpu_instances/enabled=false`.

## 2026-11-15 (moved instances)

* Render-side cost of a moved instance measured at about 510 ns (dirty
  loop, `dynamic_20k`); quantizing from the float exponent and no AABB
  recompute on transform-only changes cut it 9%. Rest is memory-bound; the
  main thread's share is larger and next. See docs/renderer/benchmarks.md.

## 2026-11-15 (GPU-first renderer: material parameter tables, D036)

* Forward+ material parameters moved from one UBO per material to per-shader
  storage-buffer tables with shared uniform sets; `unique_10k` render CPU
  7.5-8.1 to 0.42-0.47 ms, draws 8,776 to 11, D3D12 video memory 734-822 to
  130.7 MiB. [Finding](/project/material-parameter-tables.md).
* Startup crash during the work found with a map file and dumpbin, no
  symbol build. [Success](/successes/map-file-crash-location.md).

## 2026-11-10 (LocalVector threshold boundary follow-up)

* Tools-only extension: copy-only 64/128/255/257/512 neighborhoods, independent
  output directory, automated allocation/capacity parity and embedded manifests.
* Twelve sizes / eleven alternating process pairs pass contracts and checksum/
  allocation checks. Small copies regress ~9–33% with close STL controls; 256+
  copies improve. Performance acceptance blocked despite existing 279-test
  correctness pass. No engine edit, threshold retuning or new engine-wide claim.
* Corrected copy retained-byte reporting only in the untimed count binary;
  historical zero fields were omissions, not measured zero memory. Recorded
  [metric lesson](/mistakes/copy-benchmark-retained-bytes.md) and
  [all results/caveats](/project/unique-array-evaluation.md).

## 2026-11-10 (LocalVector copy checkpoint validation)

* MSVC production editor build with tests=yes completed successfully in 15m09s.
  Focused LocalVector/Vector/Array/Dictionary/hash/String/Variant selection:
  279 tests, 3,803,093 assertions, zero failures.
* Checkpoint only the LocalVector trait-aware bulk-copy path (>=256 elements),
  its regression tests and validation records. Layout, allocator and storage
  remain unchanged; inherited hash/String/Mono/COW experiments stay unstaged.
* Existing 11-pair copy measurements support 256/4K integer-copy improvements;
  small-copy overhead, 32K control confounding and outstanding platform/threshold
  gates remain explicit. No engine-wide or complete Phase 1 acceptance claimed.
  See [evidence](/project/unique-array-evaluation.md).

## 2026-11-10 (core modernization Phase 1 unique arrays)

* Added baseline-only LocalVector/std::vector-Godot-allocator evaluation: 56
  paired operations/sizes, basic contracts and untimed CRT allocation-event/peak
  instrumentation separate from timing. No allocator/storage backend change.
* Isolated LocalVector Span-copy candidate: use existing trait-aware bulk helper
  for >=256 trivial elements; preserve small/nontrivial copy loops. Added lifetime,
  no-default-constructor, independence, empty-span and bulk-path regression tests.
* Eleven alternating copy-only process pairs: 256 ints 126.39 -> 52.70 ns,
  4K ints 1524.79 -> 347.40 ns; allocation counts/capacities/bytes identical.
  Empty/single-copy extra cost and 32K STL-control confounding recorded explicitly.
  Editor build/test gate running; candidate not promoted. See
  [evidence](/project/unique-array-evaluation.md).

## 2026-11-10 (core modernization Phase 0 checkpoint)

* Created `feat/core-stl-simd-modernization` from `dev-stl-core` at
  `172e099b95307708005dafcf719693d20b1e7088`, preserving inherited dirty work.
* Added `docs/core-modernization/` architecture, compatibility, benchmark,
  decisions, persistent memory and six phase records. User-supplied Ankerl 2019
  methodology reviewed; engine-owned hashmap is primary Phase 2 candidate.
* Phase 0 benchmark isolation passed: original HEAD source snapshot plus only
  benchmark files and configured generated profiling header builds both control
  executables; all 24 container workloads pass. Math finite checks pass and
  reproduce slower explicit SSE dot/cross. No engine implementation accepted.
* Existing prototype implementation, vendor changes and prior KB records remain
  outside the Phase 0 commit. See [audit](/project/core-modernization-audit.md).

## 2026-11-10 (core template storage migration)

* Replaced former shared buffer implementation with packed `FlatSharedBuffer`;
  preserved String/Vector handle layout and COW, used STL lifecycle/algorithms
  and character traits. Mono reads shared layout constants instead of copies.
* Migrated HashMap/AHashMap/HashSet lookup to a pinned robin-hood index, retaining
  stable nodes or dense indices as required and handling full hash collisions.
* Added internal wyhash/XXH3 policy; preserved public legacy hash helpers and
  default-hasher outputs because API fingerprints and public type hashes use them.
* Regression tests added; MSVC C++17 syntax check passed. Isolated editor build
  and runtime tests pending. No speed/memory claims. See
  [compatibility boundary and validation](/project/core-template-storage.md).
* Standalone MSVC integer-mixer check matched pinned upstream `wyhash64` for
  1,000,000 deterministic value/seed pairs.
* Added 24-case actual-container A/B benchmark, baseline read from `HEAD`
  without checkout changes. Both executables pass correctness/allocation-cleanup
  checks. Timing collection correctly refused while the editor rebuild runs;
  contended probe timings discarded. Controlled samples pending.
* Narrowed standalone String linking to verbatim required methods after the
  full translation unit pulled unrelated engine services; updated the
  [translation-unit lesson](/mistakes/new-translation-unit-assumptions.md).
* **Bench completed:** 24 cases, 11 alternating baseline/candidate pairs on Ryzen
  5 3600, MSVC C++17 `/O2 /MT`, no overlapping compiler load. Integer AHashMap hit
  8.76 -> 22.67 ns (2.59x slower), churn 2.64x slower; numeric hash-container live
  allocations +50–57%. UTF-32 String-key lookup at 128 characters 182.54 ->
  111.56 ns; 64 KiB byte hash 19.74 -> 2.29 us. This is a microbenchmark, not a
  frame-time result. [Full conditions, p50/p95 and memory](/project/core-template-benchmarks.md).
* **Correctness:** isolated production editor build passes. Fixed duplicate
  upstream wyhash prime-helper symbols by namespacing only the reference-test
  copy; production benchmark code unchanged. Migration tests: 9 / 3,749,785
  assertions; focused core selection: 269 / 3,801,958 assertions, all passed.
  Full suite/rendering/.NET/sanitizers not run. Do not publish as a performance
  upgrade; container indexing needs redesign.
* Recorded [actual-container A/B workflow](/successes/actual-container-ab-bench.md)
  and the reference-header ODR lesson; no production performance fixes or
  benchmark-driven tuning applied during this measurement task.
* Focused compilation caught Zstandard's disabled XXH3 and a wrong constexpr
  expected value; recorded [thirdparty configuration lesson](/mistakes/bundled-xxhash-without-xxh3.md).


## 2026-11-10 (GPU-first renderer, Phase 0)

* **Started**: GPU-driven Forward+ work on `dev-gpu-renderer`, tracked in
  docs/renderer/ (audit, capability matrix, roadmap, bench protocol) and
  D025. New many-instance CPU bench `devtools/test/instance_bench.ps1`.
* **Finding**: baseline is render-thread CPU bound; at 100k nodes 16.4 of
  20.4 ms is main-pass render-list preparation, the cull 1.2 ms, GPU 1.15 ms
  (docs/renderer/benchmarks.md).
* **Implemented**: GPU instance table (persistent per-instance records,
  dirty uploads with a compute scatter, validation), opt-in, tasks 1.1-1.4.
* **Decision**: D027. The per-element CPU walk (about 63 ns per element,
  pointer chasing) dominates `_fill_instance_data`, so slot-ID elements were
  dropped; eligible instances will leave the CPU camera lists (Phase 2).
* **Implemented**: GPU path for eligible instances (Phase 2.1-2.4, D028),
  opt-in: draw buckets, compute cull writing instance data, one indirect
  draw per bucket. Images identical to the CPU path on Vulkan and D3D12;
  `massive_100k` render CPU 22.0 to 5.5 ms.
* **Implemented**: index LODs on the GPU path (Phase 2.5, D029): per-instance
  LOD in the cull kernel with the CPU rule, a visible-ID list per bucket
  level (D3D12 has no base instance). Meshes with LODs are now eligible;
  per-level counts and images equal to the CPU path on Vulkan and D3D12.
* **Implemented**: meshes with a separate shadow mesh on the GPU path: the
  depth pre-pass draws through twin indirect commands with the shadow
  mesh's index counts.
* **Implemented**: views with a motion pass (FSR 2, DLSS, MetalFX) on the GPU
  path (D030); `gpu_instances.ps1` compares TAA and FSR 2 motion vectors
  with the CPU path through a velocity readback.
* **Finding**: motion vectors of the same draws can differ only in the sign
  of a zero between pipeline specializations on D3D12; compare them as
  numbers. Equal depths of a moving and a resting instance let the draw
  order pick the vector, so such tests keep movers clear of other geometry.
* **Implemented**: viewport render info (objects, primitives) for GPU-drawn
  instances: workgroup sums in the cull pass, read back per view; equal to
  the CPU lists' counts (`instance_bench` now reports 83,924 objects at 100k).
* **Implemented**: GPU path buckets updated in place (D031): joins, leaves
  and material changes without a rebuild; new bench case `churn_100k`.
* **Fixed**: a crash on quit in about 70% of `gpu_instances.ps1` runs: the
  per-frame render-info readback completed after the renderer was gone.
  Added [readback callback after renderer teardown](/mistakes/readback-callback-after-renderer-teardown.md).
* **Implemented**: the GPU path draws what the scene cull found visible
  (D032): slot bits from the cull threads, so occluders apply. Building the
  bits from the pointer list on the render thread cost 2.7 ms at 100k; from
  the cull's slot list 0.2 ms.
* **Implemented**: directional shadow casters on the GPU path (Phase 6.1,
  D033): `massive_100k` render CPU 5.2 to 2.8 ms, `shared_20k` 4.3-5.5 to
  0.7-0.8 ms. A view with many buckets and few listed instances skips the
  empty buckets (`unique_10k` shadow draws 30,003 back to the CPU count).
* **Implemented**: spot, dual paraboloid and cube omni casters on the GPU
  path (Phase 6.2).
* **Finding**: when the shadow list's instance buffer grows mid-frame,
  `_fill_instance_data` copies all elements again from the first, which
  turned earlier passes' GPU path elements into CPU draws (only seen with
  enough passes: a dual paraboloid omni light made it show). The copy now
  keeps them. Found by isolating the light type, then looking at where the
  images differed (the sun's shadows everywhere, not near the omni light).
* **Implemented**: shadow render info for GPU-drawn casters (Phase 6.3).
* **Changed**: shadow passes draw from the camera view's instance data (the
  camera kernel writes every live member): buffers at 100k 147.5 to 125.5 MiB.
* **Changed**: the motion age-out visits a list of instances with motion
  instead of every listed instance (camera, RT and GPU path):
  `massive_100k` render CPU 2.8-3.2 to 1.5-1.6 ms on the GPU path, about
  1 ms lower on the CPU path.
* **Implemented**: HZB occlusion of GPU path instances for the colour passes
  (D034, `rendering/geometry/gpu_instances/occlusion`, opt-in).
* **Fixed**: shadow render info counted earlier passes' elements again when
  the instance buffer was remapped mid-frame (upstream has the same order).
* **Changed**: the GPU geometry paths (GPU path and its occlusion, table,
  MultiMesh GPU culling, cluster LOD, streaming) are on by default (D035).

## 2026-11-08 (release 0.9.1)

* **Updated**: release 0.9.1 (weather and wind, shadow speed-ups) in
  CUSTOM_BUILD.md; README.md lists the weather, the performance work and a
  Credits section.
* **Updated**: the engine calls itself "Godot Diginaat" (window titles,
  startup header, version button), set in `methods.get_version_info()`.

## 2026-11-08 (render speed: shadow LODs, grass)

* **Implemented**: [coarser mesh LODs for shadow
  casters](/project/shadow-lod-scale.md)
  (`mesh_lod/lod_change/shadow_threshold_scale`, default 4): valley shadows
  2.02 to 1.62 ms. `GrassField3D` no longer captures a timestamp per field.
* **Finding**: a real level's grass costs 3.3 ms (of 7), pixel-bound:
  alpha-tested overdraw inside Megascans clump meshes and the lit colour
  pass. Near-first patch order and gating frame-level timestamps did not
  help (recorded on the same page).

## 2026-11-08 (render speed: directional shadow cascade cache)

* **Implemented**: [far directional cascades kept between
  frames](/project/directional-cascade-cache.md)
  (`directional_shadow/far_cascade_update_interval`, default 4). Valley
  shadows 3.53 to 2.03 ms held, 2.53 to 1.41 ms flying; whole frame -1.1
  to -1.5 ms.
* **Tooling**: `gpu_intervals.ps1 -FixedFps` (frame-locked moving cameras)
  and the valley's `--view-time=T` (one held view, every flying feature on).

## 2026-11-08 (stability: separate render thread shutdown)

* **Fixed**: with the separate render thread, the main RenderingDevice
  stayed bound to the ended server thread, so `finalize()` failed its thread
  guard at exit ("can only be called from the render thread") and skipped
  the shutdown; two ObjectDB instances leaked. `RenderingServerDefault::finish()`
  now makes it current on the main thread again. A real level exits clean.

## 2026-11-08 (render speed: rain collision)

* **Fixed**: the rain's collision height field moved with the camera-following
  root every frame, and any move re-renders it: 0.25 ms GPU per frame in a
  real level, even with a still camera. It now follows in grid steps (0.02
  ms average). Checked: rain still stops on a roof after walking 20 m. See
  [World wind and weather core](/project/world-wind.md).

## 2026-11-08 (render speed: GPU voxel field)

* **Fixed**: `VoxelField3D` captured a GPU timestamp per field, which
  serialized the render graph: 149 fields in the valley took 3.1 ms of GPU
  selection, now 0.5 ms. Whole frame 10.4 to 7.5 ms on Vulkan.
* **Tooling**: `devtools/test/gpu_intervals.ps1` (whole-frame GPU time per
  timestamp interval).
* **Mistake**: [the viewport's GPU time missed pre-viewport
  work](/mistakes/viewport-time-misses-pre-viewport-work.md); the far-field
  cost figures were corrected in [its page](/project/far-field-gpu-voxel-levels.md).

## 2026-11-08 (weather sky material)

* **Implemented**: `WeatherSkyMaterial`, the built-in weather sky as a
  `ShaderMaterial`, so it shows in a sky's material list. The shader is
  served from memory at `res://.builtin/weather_sky.gdshader`; saved
  materials refer to it by path.
* **Finding**: a constructor that sets object properties (a shader, noise
  textures) makes ClassDB keep them as default values until exit, after
  the RenderingServer is gone: leaked RIDs and an "Instantiated ... used as
  default value" warning on save. Fix: `ClassDB::set_property_default_value()`
  with null for those properties. See
  [World wind and weather core](/project/world-wind.md).

## 2026-11-08 (rain emission)

* **Implemented**: `WeatherRainEffect.emission`, a self-lit glow of the
  drops in the rain colour (default 0.5), so rain stays visible at night
  and where the refracted background hides it. Checked on Vulkan in a dark
  storm at 0, 0.5 and 1.5. See
  [World wind and weather core](/project/world-wind.md).

## 2026-11-07 (weather step 8: wind zones)

* **Implemented**: `WindZone3D` (directional, radial, vortex; sphere or
  box; add or replace), zones in `WindServer.sample()` and the wind shader
  include through a float texture, `WindServer.sample_global()`, an
  editor gizmo. 22 checks; GPU matched CPU within 0.031 m/s. See
  [World wind and weather core](/project/world-wind.md).

## 2026-11-07 (weather step 7: sound)

* **Implemented**: `WeatherSoundEffect` and `WeatherSoundSynth`: rain,
  wind and thunder synthesized in C++ on worker threads (no audio files),
  crossfaded rain, wind by speed, thunder delayed by distance through a
  low-pass and reverb bus. 22 checks. See
  [World wind and weather core](/project/world-wind.md).

## 2026-11-07 (weather step 6: lightning)

* **Implemented**: `WeatherLightningEffect` (return-stroke flashes lighting
  the scene and the sky, branched bolts, Strike Lightning button) and
  `Weather.lightning_struck`. Fixed: the sun search took internal lights.
  20 checks headless and on Vulkan. See
  [World wind and weather core](/project/world-wind.md).

## 2026-11-07 (weather step 5: haze and motes)

* **Implemented**: `WeatherHazeEffect` (volumetric ground mist, rain shafts
  and spray in a camera-following `FogVolume`), `WeatherMotesEffect`
  (floating droplets) and `Weather.get_effect()`. 16 checks headless and on
  Vulkan. See [World wind and weather core](/project/world-wind.md).

## 2026-11-07 (weather step 4: rain)

* **Implemented**: `WeatherRainEffect` (GPU drops and impacts around the
  camera, collision height field, top-down rain occlusion map) and the
  built-in wetness include and wet surface shader, served from memory and
  left out of exports. Wet ground darkened to 0.77 on Vulkan while the
  ground under a roof stayed dry. See
  [World wind and weather core](/project/world-wind.md).

## 2026-11-07 (weather step 3: sky)

* **Implemented**: `WeatherSkyEffect`: drives a weather-ready sky material
  in place, or shows the built-in weather sky (shader kept as a C++ string,
  noise textures built in code) in place of the scene's while it runs.
  Clouds drift with the wind aloft. 17 headless checks and Vulkan
  screenshots. See [World wind and weather core](/project/world-wind.md).

## 2026-11-07 (weather step 2: core)

* **Implemented**: `WeatherProfile`, `WeatherLibrary` (11 built-in types),
  `Weather` node (blending, wind driving, wetness globals, borrowed scene
  values restored before save), `WeatherEffect` resources and
  `WeatherLightingEffect`. 24 headless checks pass. See
  [World wind and weather core](/project/world-wind.md) and `WEATHER.md`.

## 2026-11-07 (weather step 1: wind)

* **Implemented**: `modules/weather/` with the `WindServer` singleton (gusts
  that travel with the wind, same noise in C++ and in the built-in shader
  include `res://.builtin/wind.gdshaderinc`), `WindReceiver3D` (drag on rigid
  bodies), wind in `GrassField3D`'s default material and
  `PhysXCloth3D.use_global_wind`. GPU matched CPU within 0.043 m/s. See
  [World wind](/project/world-wind.md) and `WEATHER.md`.

## 2026-11-07 (sync)

* **Updated**: CUSTOM_BUILD.md sync log: upstream `b47a795aa5`, physx module
  `92da57bda8`. PXTGI needed `node_3d_editor_viewport.h` (master split it out
  of the 3D editor plugin). Smoke: PhysX GPU, path tracer and DDGI pass.
* **Decision**: NVIDIA force-pushed `nvidia-pt-dlss` (`49a825dc52`, same base,
  about 28k changed lines). Not merged: against the old tip it conflicts in
  53 files (130 hunks, mostly the path tracer and the renderer interface,
  where this fork added planar reflections and DDGI). The fork keeps NVIDIA
  `135dff3887`. A later merge should use `135dff3887` as the base
  (`git merge-tree --merge-base=135dff3887`), not the upstream merge base.

## 2026-11-07 (popup corner transparency)

* Follow-up reproduced the remaining rectangle: native Vulkan composition added
  the GDI early-clear RGB behind an already zero-alpha popup texture. A black
  GDI erase experimentally restores exact background pixels; patched
  `WM_ERASEBKGND` for transparent windows. Production rebuild passed; Vulkan and
  D3D12 each verified 24 zero-alpha pixels with zero background mismatches.
  User confirmed the fix works.

* Enabled editor/project-manager per-pixel transparency independently of project
  settings; Modern Compact menus now retain rounded corners without a theme shadow.
  See [theme notes](/project/modern-compact-editor-theme.md). Production build and
  Vulkan/D3D12 project-manager startup passed; user confirmed popup appearance.

## 2026-11-07 (split workspace and Live Runtime view)

* **Implemented**: second main screen panel (`DOCK_SLOT_MAIN_SCREEN_SPLIT`) so
  the Game view and the 2D/3D editor show at once; Live Runtime toggle in the
  2D/3D toolbars that streams changed transforms and visibility from the game
  over the debugger and applies them to rendering server instances, with
  ghosts for spawned instances. Design, evaluation of a runtime camera,
  limits and costs in `SPLIT_WORKSPACE.md`.
* **Validated**: scratch 3D (rigid bodies, spawner) and 2D (parented sprites,
  despawning bullets) scenes, play/stop cycles, hidden views, smoke tests.

## 2026-11-07 (transparent popup perimeter)

* **Refined**: reserve 2px fully transparent padding around compact popup menus,
  panels and tooltips using existing shadow insets, with no visible shadow.
  Rounded antialiasing no longer touches the native window boundary; fill,
  radius and item spacing stay unchanged.
* **Evidence**: prior popup readback had transparent corner pixels but opaque
  straight-edge pixels at the window boundary. Add a full-perimeter alpha check,
  rather than treating one transparent corner pixel as sufficient proof.
* **Validated**: production build and OpenGL/Vulkan/D3D12 checks passed. The
  complete outer popup perimeter now has zero alpha in both compact presets;
  dock defaults, floating tabs and switch stability still pass. Project Manager
  and unchanged game-default checks pass. Desktop visual confirmation pending.

## 2026-11-07 (compact header and gray theme)

* **Implemented**: darker compact header, selectable Modern Compact Gray with
  untinted surfaces, and clearly bounded inactive scene/dock tabs. Shared compact
  geometry and approved opaque antialiased outlines remain unchanged.
* **Padding correction**: main-screen switches share identical normal/hover/
  selected/disabled margins and consistent gaps; selection no longer shifts content.
  Verified failing margin checks before the patch, then passing equal-margin and
  live fixed-tab-rectangle checks in both compact presets after rebuilding.
* **Inactive tabs**: removed outlines from unselected/hovered/disabled tabs,
  including inner tab variants; selected-tab outlines and fixed spacing remain.
  Rebuilt and passed live checks for zero inactive borders on all four sides,
  retained selected borders, and unchanged main-screen switch rectangles.
* **Active marker**: user requested a neutral 2px top edge on selected tabs;
  shared treatment covers scene/dock, main-screen and bottom-panel tabs without
  adding colored toolbar lines or changing content margins.
  Production build and live checks passed: neutral 2px markers, borderless
  inactive states, fixed switch rectangles, both compact presets and Default.
  **Reverted after visual feedback**: user rejected the marker. Restore prior
  selected-tab styling only; keep borderless inactive tabs and fixed padding.
* **Floating tabs**: slightly darker inactive fill, four rounded corners and a
  2px vertical drawing inset with 4px gaps at Compact spacing. Layout/content
  margins remain unchanged; inactive tabs stay borderless, with no top marker.
  Production build and live checks passed for both compact presets and Default;
  verified rounded corners, insets, darker inactive fill, borderless inactive
  states and stable switch rectangles. Captured editor screenshot inspected.
* **Rounded popups**: context menus/submenus, popup panels and tooltips share
  compact themes' smooth 6px corners and opaque 1px outlines. Other presets and
  native OS window decorations remain unchanged.
* **Contrast**: brighter text, darker inputs, lighter elevated/button surfaces
  and slightly stronger opaque neutral outlines; width and density unchanged.
* **Dock defaults**: Text and Icon for dock and bottom-dock tabs, matching the
  desktop main-screen default. Saved preferences and Android's main-screen
  default are preserved.
* **Tab height**: scene/dock and inner tabs gain 2px padding above/below;
  floating insets, widths and main-screen switch padding stay unchanged.
* **Black popup corners**: enable layered windows only for editor/Project Manager
  startup, independent of the game's transparency setting. Transparent popup
  image corners alone did not prove native composition was enabled.
* **Validated**: production build; live compact/gray/Default checks passed on
  OpenGL, Vulkan and D3D12, including native transparency availability, popup
  alpha, taller tab padding and stable switch rectangles. Project Manager startup
  passed; a separate game run confirmed transparency remains disabled by default.
  User confirmed final desktop appearance, including popup corners.
* **Validated**: rebuilt production editor; both compact presets and Default
  passed live checks, including dock revert defaults, increased text contrast,
  popup corner geometry/transparent outer pixels, inactive tabs and stable main
  switches. Rendered popup screenshots for both compact presets inspected.
* **Scope**: native editor theme only; no control or runtime UI changes.
* **Validated**: Windows production build; live Modern Compact / Gray / Default
  switching and generated style assertions passed on OpenGL Compatibility at
  100% scale. Both compact editor screenshots inspected. Other scales and
  renderer/physics smoke tests were not run for this theme-only refinement.
* **Test harness correction**: use `EditorInterface.get_editor_theme()` rather
  than a Control's local (possibly null) theme; record script errors separately
  from the bounded editor process's exit status.

## 2026-11-07 (MultiMesh HZB occlusion and the HZB bench)

* **Implemented**: `rendering/geometry/multimesh_gpu_culling/occlusion`
  (D024): instance HZB test after the depth pre-pass, colour passes only;
  shared HZB setup/build; statistic `hzb_instances_occluded`; always-on stage
  timestamps while GPU geometry is active.
* **Measured**: `hzb_bench` city scene, four modes, Vulkan and D3D12: instance
  occlusion -0.4 to -0.6 ms opaque; CLOD two-pass a net +0.2-0.3 ms here.
* **Mistakes**: D3D12 buffer copy then compute write; a bench whose shared
  mesh and material batched every CLOD object out of CLOD (now self-checked).

## 2026-11-06 (CLOD HZB occlusion under jitter)

* **Fixed**: HZB occlusion no longer switches off under TAA, FSR2 or DLSS
  jitter; the test already used the jittered projection (D023).
* **Validated**: `hzb_two_pass` TAA and FSR2 cases (bit-equal images, groups
  occluded), forest TAA A/B 0 px, on Vulkan and D3D12.

## 2026-11-06 (two-pass CLOD HZB occlusion)

* **Implemented**: `rendering/geometry/cluster_lod/occlusion_two_pass`: split,
  test and phase-2 depth with a per-viewport group history, after a reference
  engine's culling (D023); four new statistics words.
* **Validated**: `hzb` kernel fixture (two-pass rounds), new `hzb_two_pass`
  scene fixture on Vulkan and D3D12, full large_world suites and smoke.

## 2026-11-06 (GrassField3D level of detail rings)

* **Implemented**: `GrassField3D.inner_radius`, `inner_fade`, `edge_dither`:
  fields with the same seed hand each blade over between a detailed near
  ring and a card ring (D022).
* **Validated**: `grass_field` fixture LOD ring phase on Vulkan and D3D12
  (2551 + 3447 = 5998 blades, same origins as one field).
* **Measured**: grass test scene at 1080p 10.2 to 7.6 ms GPU.

## 2026-11-06 (paged-out cluster indices, backup before opening)

* **Implemented**: `MeshClusterData.save_pages(path, keep_indices)` and
  `are_indices_paged()`; with `keep_indices` false the resource holds only the
  roots' indices and the renderer reads the rest from the page file, or the
  whole file without streaming (D020). Scene import uses it.
* **Implemented**: the project manager requires a backup before this build
  opens a project the first time, showing project size and free disk space
  (D021).
* **Validated**: `import_paged` extended (paged-out record checks, file-read
  resident copy, missing file with streaming on and off) and all 16
  large_world fixtures on Vulkan and D3D12. The backup dialog builds; it was
  not clicked through yet.

## 2026-11-06 (CLOD page files from scene import)

* **Implemented**: import option `meshes/cluster_lod_page_files`; scene import
  writes one `.clodpages` file per cooked mesh into the imported folder before
  saving and lists it as a generated file, so export takes it along (D019).
  Idea from CRYENGINE 5.7's split of a mesh into a header and a stream-only
  geometry file (ideas only, no code).
* **Validated**: new `import_paged` fixture and the full large_world suite on
  Vulkan and D3D12; standard smoke passes.

## 2026-11-06 (modern compact editor theme)

* **Font changed**: editor UI font is now Atkinson Hyperlegible Next 2.66
  (OFL), with Inter kept as first fallback for Greek, Cyrillic and symbols.
  Ubuntu Sans was reviewed and not bundled (Ubuntu Font Licence, not OFL).
* **Typography research**: recommend existing embedded Inter UI and JetBrains
  Mono code fonts; source confirms both already implemented, with user overrides
  and international fallbacks. No font replacement required.
* **Refined**: user-approved opaque antialiased outlines; Avalonia-inspired
  opaque surface hierarchy, neutral hover/pressed buttons and muted-blue selection.
  Icon saturation increased to 1.25 following visual feedback.
* **Implemented**: native Modern Compact editor color preset and Compact default
  spacing, using neutral charcoal surfaces, restrained blue interaction states,
  colored native icons, small corner radii, subtle tree hierarchy guides and
  low-contrast one-logical-pixel neutral outlines. Selected tabs use a raised
  neutral surface and outline rather than decorative accent lines.
* **Scope**: shared editor theme settings and generation only; no editor control,
  layout, runtime project theme or plugin behavior changes.

## 2026-11-06 (GPU voxel levels for the far field)

* **Implemented**: `VoxelFieldData`, `VoxelProxyBuilder.build_field` and
  `VoxelField3D`, voxel levels with per-brick level selection in a
  compute pass that fills an indirect MultiMesh (D018). Splats are round discs,
  for the static proxies too. The valley flies with GPU levels (64 voxels,
  2 px).
* **Validated**: new `voxel_field` fixture (GPU selection exactly matches the
  CPU at 300-4000 m and orthogonal, frustum, cap, coverage and colour) and the
  full large_world suite on Vulkan and D3D12. Smoke passes.
* **Measured**: image error against the source meshes 3.69 against 5.13 for
  the static proxies; +0.71 ms GPU in the widest valley view. The first bench
  loop measured static in both modes (args dropped by `powershell -File`;
  mistake updated).

## 2026-11-06 (CLOD pages from disk)

* **Implemented**: `MeshClusterData.save_pages` / `clear_pages` /
  `get_page_file` write and record a checked `.clodpages` file; CLOD streaming
  then holds only root indices and reads other groups on worker threads,
  dropping reads of released surfaces (D017).
* **Validated**: new `streaming_disk` fixture (disk convergence, pool rebuild,
  damaged and stale files, free with reads in flight) on Vulkan/D3D12.
  Found and fixed: finished reads were not collected once no streamed surface
  was left.

## 2026-11-06 (GPU grass, far-field cross-fade)

* **Implemented**: `GrassField3D`, GPU-generated grass in a compute-filled
  indirect MultiMesh (hashed blades, height and density grids, frustum-culled
  patches, continuous fade); the valley's meadows use it (key B,
  `--gpu-grass`). The far-field switch cross-fades over 8 m with Godot's
  visibility-range fade (`--far-hard-cut` keeps the old switch). The streaming
  fixture checks the streaming-memory monitor.
* **Validated**: new `grass_field` fixture (exact blade count, heights exact on
  a non-linear triangulated grid, density mask, frustum bounds, budget cap,
  coverage) and all large_world suites, dense forest and valley day/night on
  Vulkan/D3D12.
* **Measured**: grass +0.21-0.45 ms GPU for 72-93k blades (D015); cross-fade
  costs nothing measurable against the hard cut (D016).

## 2026-11-06 (CLOD paging, voxel far field, distance thinning, monitors)

* **Implemented**: opt-in in-memory CLOD paging (one page per cluster group in a
  budgeted GPU index pool, pinned roots, async feedback, LRU eviction);
  `VoxelProxyBuilder` far-field splat proxies, used for valley patches beyond
  180 m; `MultiMesh.distance_thinning_*` applied in the GPU culling kernel;
  Performance monitors for GPU-culled instances, CLOD triangles, HZB-occluded
  triangles and CLOD streaming memory.
* **Validated**: new `streaming` and `voxel_proxy` fixtures and a thinning phase
  in `multimesh_lod`; all large_world suites, dense forest and valley day/night
  on Vulkan/D3D12; standard smoke.
* **Measured**: far field saves 0.23-1.0 ms GPU (7-16%) per valley view,
  repeated on Vulkan and D3D12 (D013). Thinning draws 13-23% fewer instances
  with no GPU change in the valley (D014). Streaming has no timing yet (D012).
* **Mistakes recorded**: splats wound as back faces lost direct light under
  `cull_disabled`; a pressure budget taken as a fraction of the cooked size never
  constrained the test views.

## 2026-11-06 (shadow-pass culling, jittered views, kernel binding)

* **Implemented**: opt-in `multimesh_gpu_culling/shadows` culls MultiMesh
  casters per shadow camera (near plane never culls); GPU culling and CLOD now
  run under TAA/upscaler jitter with a jitter-widened frustum (HZB stays off);
  cull kernel binds shared buffers once per mode; shadow counters in statistics.
* **Validated**: all large_world suites on Vulkan/D3D12 (statistics: exact spot
  shadow counts), dense forest with shadow culling and a TAA A/B (0 px), valley
  day/night, standard smoke.
* **Measured**: shadow culling costs 0.05-0.1 ms CPU without a clear GPU gain in
  the valley, so it is off by default (D011). Mistake recorded: positional
  shadows are cached, so static tests must dirty them.

## 2026-11-06 (per-instance MultiMesh LOD on the GPU)

* **Implemented**: the MultiMesh culling kernel picks an index LOD per visible
  instance (up to four levels between the CPU LOD of the bounds' nearest and
  farthest points); reduced-LOD surfaces are now culled too. Statistics report
  visible instances per level. Valley vegetation generates index LODs by default.
* **Validated**: new `multimesh_lod` fixture (exact per-level counts, coverage
  against per-instance CPU LOD, LOD-off pixel identity) and all large_world
  suites on Vulkan/D3D12, dense forest, valley day/night, standard smoke.
* **Measured**: large-range MultiMesh GPU 1.24 ms to 0.42 ms; valley GPU
  unchanged within noise, CPU +0.05-0.1 ms. A fixed-bucket first version
  regressed and was replaced (D010).

## 2026-11-06 (native GPU geometry statistics)

* **Implemented**: `RenderingServer.viewport_get_gpu_geometry_statistics`;
  MultiMesh culling, CLOD selection and HZB kernels add into a per-viewport
  buffer, cleared and read back asynchronously only while polled. Valley HUD and
  bench show the counts.
* **Validated**: new exact-count fixture (`statistics.tscn`) on Vulkan/D3D12,
  all large_world suites, dense-forest A/B, valley day/night and standard smoke.
* **Finding**: CLOD draws 17k–95k triangles in the valley while the frame
  submits 1.3–6.5 M primitives, mostly full-detail MultiMesh vegetation.

## 2026-11-06 (skip GPU culling for fully visible MultiMeshes)

* **Implemented**: MultiMeshes inside all frustum planes keep the direct draw and
  skip their three culling dispatches; never removes geometry.
* **Validated**: large_world suites and dense-forest A/B (new fully visible view:
  identical pixels, no culling dispatch) on Vulkan/D3D12. Valley bench: culling
  CPU overhead 0.1–0.18 ms lower where 112 of 172 patches were fully inside; no
  change in a view without such patches (noise about 0.1 ms).

## 2026-11-06 (CLOD multi-draw submission and valley benchmark)

* **Measured first**: new `devtools/test/forest_bench.ps1` (three fixed valley
  views, four modes, two alternating rounds of 240 frames). Resident CLOD added
  +0.17–0.31 ms render-thread CPU p50 over culling alone because it recorded one
  indirect call per group record.
* **Implemented**: internal `RD::SUPPORTS_MULTI_DRAW_INDIRECT` (Vulkan feature
  bit, D3D12 true, Metal false); CLOD submits each surface's records in one call,
  with the per-record loop as fallback.
* **Validated**: CLOD overhead now +0.02–0.06 ms on Vulkan and D3D12, GPU time
  unchanged; large_world suites, dense-forest pixel A/B, valley day/night and
  standard PhysX/PT/DDGI smoke pass. Also measured: GPU culling saves 0.17–0.36 ms
  GPU but costs up to 0.29 ms CPU; HZB costs 0.03–0.13 ms GPU and saves nothing
  in this scene.

## 2026-11-06 (visual valley smoke tests)

* **Added**: day and night valley fly-through scenes built from ordinary Godot
  nodes (720 m CLOD terrain, about 26k MultiMesh trees in 48 m patches, grass,
  flowers, 280 CLOD rocks, SSR water). Night adds volumetric fog, a lake
  FogVolume, 68 local lights, emissive props and vertex-animated fireflies that
  must use the conventional path. Also kept the dense-forest A/B pixel test.
* **Validated**: day/night on Vulkan and D3D12: all eight route views dispatch
  culling, CLOD and HZB; disabling GPU geometry dispatches none; night light and
  volumetric-fog negative controls differ. Dense-forest A/B passes on both.
* **Testing correction**: the first fly-through read timestamps after
  `get_image()`, which resets them; see the new mistake entry. One-run GPU times
  (enabled vs disabled, one view) differ by about 1%; no performance claim.

## 2026-11-05 (residency cut protocol)

* **Implemented**: CPU coverage snapshots and GPU missing-representation cuts,
  complete coarse fallback and shared requested/used feedback. No page pool or
  streaming claimed; native raster retains full residency.
* **Validated**: production build, Vulkan/D3D12 eight-part suites and standard
  smoke; 24 snapshots, two thresholds, two roots, cut coverage and guarded commands.

## 2026-11-05 (deferred editor help lifetime)

* **Investigated**: repeated editor --import shutdown failure; static help-worker
  callback can outlive EditorNode and enter script-cache work after teardown.
* **Patched**: guard editor lifetime at script-doc-cache entry; no automatic retry
  or broad singleton behavior change. Production build, six repeated imports
  (exit 0, no errors) and standard PhysX/PT/DDGI smoke pass. Other shutdown races
  are not claimed excluded without a crash stack.

## 2026-11-05 (current-frame CLOD HZB)

* **Implemented**: optional complete-depth-then-opaque occlusion, per-viewport
  padded reverse-Z minimum-depth pyramid, guarded native commands and conservative
  clip/coverage/float-uncertainty bounds. No temporal visibility or CPU readback.
* **Validated**: production build, final Vulkan/D3D12 seven-part matrices,
  exact mip oracle, actual command rejection and one-pixel-hole recovery; native
  material/shadow pixels, moving occluders, MSAA/depth fallback and lifetime.
  Numerical uncertainty and 100000-unit source/camera cancellation also pass;
  final standard PhysX/PT/DDGI smoke rerun passes. No performance improvement is claimed.
* **Testing correction**: shared mip-view readback used the wrong base subresource;
  owner-chain readback proves the actual GPU pyramid without a production fix.
* **Unresolved observation**: one editor --import shutdown hit null EditorNode;
  isolated retry, five repeated imports and subsequent complete suites pass.
  Root cause unknown, not hidden by automatic retries.

## 2026-11-05 (scene-import cook and optimized shadows)

* **Implemented**: default-off scene import cluster cooking after final source
  processing, before embedded/external save, once per shared mesh; unsupported
  geometry retains conventional data with warning.
* **Extended**: native CLOD camera depth uses source vertices even with separately
  indexed shadow meshes; shadows retain their own resource.
* **Validated**: production build, class-help checks, real enabled/disabled/morph
  glTF imports and Vulkan/D3D12 six-part matrices. Reversed shadow vertex IDs,
  source/fine pixels and coarse-cast-shadow receiver proof pass. Final standard
  PhysX/PT/DDGI smoke also passes.
* **Runner finding**: first 120-second outer budget expired; targeted import
  checks and complete 300-second-budget reruns pass, with no engine fix inferred.

## 2026-11-05 (native resident CLOD raster integration)

* **Implemented**: ArrayMesh attachment uploads checked
  resident group/index buffers through RenderingServer; per-viewport native
  selection produces source-index commands for existing depth/opaque materials.
* **Preserved**: source geometry/material RID, ordinary shadow/RT geometry,
  conventional fallback for unsupported views, deformation and budgets.
* **Limits**: 4096 groups/surface, 64 MiB/mesh resident index/group data;
  65536 groups and 4096 draws per viewport. No streaming or speedup claim.
* **Validated**: production build and Vulkan/D3D12 five-part matrices. Native
  raster fine/coarse, original materials, three views, transforms, source/RD
  mutation, recook, shadow pixels, fallback and destruction pass. Final standard
  PhysX/PT/DDGI smoke rerun also passes after multi-pass fallback hardening.

## 2026-11-05 (GPU hierarchy selection kernel)

* **Implemented**: source-index group commands selected by projected error and
  ancestor veto, equivalent to exclusive root cuts without a bounded local stack.
* **Validated**: real Vulkan/D3D12 compute versus independent root
  oracle, perspective/orthographic and frustum views, guarded five-word commands.
  Changing-input/recovery and repeated reverse submission pass on both backends.
  Production build and standard smoke pass. Not native raster integration.

## 2026-11-05 (ArrayMesh cluster attachment)

* **Implemented**: serialized optional cluster hierarchy, convenience generation,
  SHA-256 source-array matching, shared-resource change checks and conservative
  mutation invalidation. Materials, names and source RID remain authoritative.
* **Refactored**: same cache validator shared below scene/rendering boundary.
* **Validated**: production build, Vulkan/D3D12 tests of source mismatch, shared
  cache mutation, save/load, region updates and surface lifetime; focused XML
  checks and standard PhysX/PT/DDGI smoke pass. No GPU CLOD submission claimed.

## 2026-11-05 (stable GPU compaction)

* **Fixed**: unordered atomic append replaced by local ranks, block-prefix scan
  and stable scatter, preserving coplanar instance draw order and source identity.
* **Validated**: Vulkan/D3D12 ordered-ID kernel checks across 261 scan blocks,
  shared-view/resource A/B and 100k instances with coplanar colored IDs; standard
  PhysX/PT/DDGI smoke suite passes. No performance improvement claimed.

## 2026-11-05 (native cluster cooker)

* **Implemented**: MeshClusterData resource, module-backed meshlet/group cooker,
  checked cache, border-locked attribute-aware simplification and root-traversed
  reference cuts. Existing meshoptimizer 1.2, no new dependency or copied engine code.
* **Validated**: production build, headless and Vulkan/D3D12 fixture runs;
  curved-grid topology/cut coverage, source preservation, resource roundtrip,
  corrupt-data rejection and extreme-finite projection inputs.
* **Fixed during smoke**: self-closing tutorials section was accepted by RST but
  rejected by native editor help parser; explicit section closing added. Final
  standard PhysX/PT/DDGI smoke rerun passes.

## 2026-11-05 (signed instance-ID compatibility)

* **Fixed**: visible-ID remap must return shader-language `int`, not `uint`.
  Regression shader exercises signed arithmetic and an `int` function argument
  with both conventional and GPU-culled rendering. Production build and
  Vulkan/D3D12 focused regression matrices pass.

## 2026-11-05 (continuous implementation and commits)

* **Updated**: working rules: commit each tested part with its records, then
  continue the explicitly authorized implementation rather than stop per slice.

## 2026-11-05 (native GPU frustum culling)

* **Implemented**: experimental Forward+ MultiMesh compute visibility, stable
  source IDs, per-viewport buffers/indirect commands and conventional fallback.
* **Validated**: final production build; Vulkan/D3D12 native-kernel and native
  raster A/B checks at 65/100k potential instances, dual viewport dispatch,
  resize and shared-resource replacement. Standard PhysX/PT/DDGI smoke rerun passes.
* **Recorded**: explicit virtual geometry / CLOD / far-field voxel follow-on
  scope in `knowledge/VIRTUAL_GEOMETRY.md`; no placeholders called implemented.
* **Updated**: project concepts, source audit, architecture, status and validation;
  new-TU and typed-GDScript-fixture mistakes. Full docs check has unrelated
  existing PhysX errors; focused ProjectSettings docs check passes.

## 2026-11-05 (native large-world rendering foundation)

* **Added**: source audit, architecture, decisions, port status and validation
  runbooks in `knowledge/`; project/native-indirect-foundation.md links them.
* **Found**: indirect MultiMesh setter uploaded the CPU `-1` sentinel as an
  unsigned GPU count; real-RD reproducer checks both surface command layouts.
* **Validated**: production editor build, focused Vulkan/D3D12 command/pixel
  tests and standard PhysX/PT/DDGI smoke suite pass. No scalability/performance claim.
* **Added**: mistakes/python-build-interpreter.md and
  successes/inspect-indirect-before-draw.md.

## 2026-11-02 (release 0.8.1)

* **Updated**: release 0.8.1 (reflections, DDGI adaptive update budget)
  in CUSTOM_BUILD.md; README.md lists the reflection features.

## 2026-11-02 (mirror probes off by default)

* **Updated**: REFLECTIONS.md: `auto_mirror_probes` defaults to off.

## 2026-11-02 (planar distance limits, presets)

* **Updated**: REFLECTIONS.md settings (`planar_max_distance`,
  `planar_mirror_max_distance`), findings, performance plan P7.

## 2026-11-02 (mirrors first for the mirror pass)

* **Updated**: REFLECTIONS.md settings and findings: upright reflectors get
  the mirror pass before floors.

## 2026-11-02 (mirror pass shadow LODs)

* **Updated**: REFLECTIONS.md performance plan P4: shadow passes in the
  mirror pass use the view's whole projection for LODs; mirror occlusion
  culling deferred.

## 2026-11-02 (probe recaptures with a moving sun)

* **Updated**: REFLECTIONS.md performance plan P6: measured, bounded, no
  change needed.

## 2026-11-02 (sky flashing in the mirror)

* **Updated**: REFLECTIONS.md issue J and findings (fog volume created
  before the sky is set up; no reprojection on a new volume's first frame).
* **Added**: mistakes/metric-blind-to-the-artifact.md.

## 2026-11-02 (mirror pass LODs)

* **Updated**: REFLECTIONS.md performance plan: the mirror pass picks mesh
  LODs from the view's whole projection and its own resolution (P4).
* **Added**: mistakes/test-scene-without-hard-quit.md.

## 2026-11-01 (brightness against the path tracer)

* **Added**: mistakes/tonemapped-noise-averages-darker.md.
* **Updated**: REFLECTIONS.md issue I and findings; probe emissive-light limitation.

## 2026-11-01 (DDGI in probe captures, performance plan)

* **Updated**: REFLECTIONS.md: `probe_capture_ddgi`, step 9 done, issue H
  done, performance plan, findings; reflections/planar-open-issues.md.

## 2026-11-01 (reflections: bugs seen in play)

* **Added**: mistakes/motion-test-that-did-not-move.md.
* **Updated**: REFLECTIONS.md findings (mirror pass selection by screen
  coverage, edge halo, mirror pass jitter) and open issues H and I;
  reflections/planar-open-issues.md.

## 2026-11-01 (reflections: open issues)

* **Added**: mistakes/stale-generated-shader-header.md.
* **Updated**: REFLECTIONS.md open issues (A, B, F done; C physical; D
  and G status), findings; reflections/planar-open-issues.md.

## 2026-11-01 (glass research)

* **Added**: research/cheap-glass-shading.md.

## 2026-11-01 (mirror pass cost)

* **Updated**: REFLECTIONS.md findings and limitations: mirror pass cropped
  to the reflector, no post-processing; timestamps before and after.

## 2026-11-01 (mirror pass, step 8)

* **Updated**: REFLECTIONS.md: `planar_mirror_render`, `planar_mirror_scale`,
  findings (clip distances, light culler winding, DDGI sharing, hybrid
  resolve, cost); reflections/planar-open-issues.md.

## 2026-11-01 (reflection resolution, mirrored-camera research)

* **Added**: research/mirrored-camera-reflections.md (step 8 sources).
* **Updated**: REFLECTIONS.md: DDGIVolume `auto_reflection_resolution`.

## 2026-11-01 (mirror probes)

* **Updated**: REFLECTIONS.md: DDGIVolume `auto_mirror_probes` (a probe in
  front of each mirror, for what close mirrors reflect off screen),
  findings log; reflections/planar-open-issues.md.

## 2026-11-01 (planar quality, paused)

* **Added**: reflections/planar-open-issues.md; REFLECTIONS.md "Open issues"
  (A to G) with repro positions and movement test commands.
* **Updated**: REFLECTIONS.md findings: temporal filter, footprint fill,
  coverage, normal check, automatic scan bounds and filters.

## 2026-11-01 (automatic reflections)

* **Updated**: REFLECTIONS.md: DDGIVolume `auto_reflections` (volume probe and
  planar reflectors found from mesh planes and material roughness).

## 2026-10-31 (reflections)

* **Added**: REFLECTIONS.md (runbook) and reflections/: overview and the
  architecture decision (pixel-projected planar reflections, budgeted and
  DDGI-normalized reflection probes, atlas on demand).
* **Added**: research/pixel-projected-reflections.md,
  research/cubemap-normalization.md.
* **Added**: mistakes/powershell-single-arg-splat.md,
  successes/reflection-atlas-on-demand.md.
* **Updated**: ddgi/improvements/specular-occlusion.md: probe reflections
  are now normalized by DDGI.

## 2026-10-31 (sync)

* **Updated**: CUSTOM_BUILD.md sync log: upstream `95c0fa5fe8` (4.8-beta),
  physx module `97bd583c28`. Shader `CONTAINER_VERSION` 5 -> 6 (upstream
  added a container header). Smoke: PhysX GPU, path tracer and DDGI pass;
  the PhysX tests report one error only because the checkout's `bin/` has
  no Streamline DLLs.

## 2026-10-31 (near-field rays removed, glass rays)

* **Added**: ddgi/findings/near-field-camera-spots.md: near-field rays
  removed from the engine (dark spots moving with the camera).
* **Added**: ddgi/findings/glass-probe-rays.md: four bugs on DDGI rays at
  refractive surfaces, fixed.
* **Updated**: near-field proposal and success marked deprecated.

## 2026-10-12 (performance and stability pass)

* **Updated**: DDGI.md findings: baseline per pass, apply sub-pass
  timestamps, reflection buffer written once, upsample block loads, the
  dropped distance blend skip, the `--chaos` stability test.
* **Updated**: tooling/vulkan-sync-validation.md: a too old layer reports
  false SPIR-V errors.

## 2026-10-12 (dark places)

* **Updated**: DDGI.md step 30: no flicker or blotches in dark places;
  new `tunnel` test view.

## 2026-10-12 (moving objects of any shape)

* **Updated**: DDGI.md step 29: moving objects as oriented boxes with exact
  face form factors (0.7.1).

## 2026-10-12 (moving objects vs path tracer)

* **Updated**: DDGI.md step 28: moving objects' light matched against the
  path tracer.

## 2026-10-12 (moving objects, no noise)

* **Updated**: DDGI.md step 27: moving objects lit as spheres by one ray
  per block, no noise.

## 2026-10-12 (moving objects)

* **Updated**: DDGI.md step 26: probes skip moving objects, near-field
  history lets go faster near them (the smears behind a moving ball).

## 2026-10-12 (near-field rays)

* **Added**: [near-field rays](/ddgi/improvements/near-field-rays.md)
  (proposal 12, done), finding [probes put nearby bounce light in the
  wrong place](/ddgi/findings/near-field-blob.md), success
  [near-field rays](/successes/near-field-rays.md), mistakes
  [a test setting in the animation callback](/mistakes/test-setting-in-animation-callback.md)
  and [a long run of an unfit scene](/mistakes/long-run-of-an-unfit-scene.md).
* **Updated**: [test protocol](/tooling/ddgi-test-protocol.md) with the
  bleed view tests (still and animated).
* **Verified**: emissive surfaces as direct lights (previous entry): the
  storm level shows a smooth light pool from the moving sphere.

## 2026-10-12 (emissive lights, work in progress)

* **Added**: references [DDGI papers and reference code](/research/majercik-ddgi-reference.md)
  and [O3DE DiffuseProbeGrid](/research/o3de-diffuse-probe-grid.md).
* **In progress**: emissive surfaces as direct lights in the DDGI apply pass
  (`rendering/global_illumination/ddgi/emissive_lights`), against light
  spots, blocky glow and bleeding from small emitters. Not verified yet.

## 2026-10-12 (least-squares bake)

* **Implemented**: [least-squares baking](/ddgi/improvements/least-squares-bake.md)
  on `dev-ddgi-quality`; [success](/successes/least-squares-bake.md).
* **Reread** the six GI papers for these two features: SDFDDGI's min/max
  checkerboard went into the low resolution apply; Enemies' dilation
  caveat (it creates new leaks) kept probes inside geometry out of the
  solve and its smoothness term.

## 2026-10-12 (low resolution apply)

* **Implemented**: [low-resolution apply](/ddgi/improvements/low-res-apply-directional.md)
  on `dev-ddgi-quality`, default 1/4: DDGI 1.40 -> 1.13 ms at 1080p.
* **Added**: finding [full resolution pass floor](/ddgi/findings/full-res-pass-floor.md),
  mistake [encoding convention mismatch](/mistakes/encoding-convention-mismatch.md).

## 2026-10-12 (second research set)

* **Added**: 6 references (Unity 6 APV, tetrahedral interpolation, CoD:
  Infinite Warfare precomputed lighting, Stupid SH Tricks, GI downscaling,
  FF7 Rebirth GI) and an unread stub for a Zhihu article (HTTP 403).
* **Added**: proposals 9-11 (low-resolution apply with directional output,
  specular occlusion, least-squares baking) and two small ideas.

## 2026-10-12 (scheduler 2x, moving lights)

* **Corrected**: [favored probes and flicker](/ddgi/findings/scheduler-favored-set-stability.md):
  the cause was the 3x rate, not the window; shipped 2x.
  [Mistake recorded](/mistakes/three-runs-of-a-noisy-test.md).
* **Added**: [moving light trailing](/ddgi/findings/moving-light-trailing.md)
  (open issue, two rejected fixes), the emissive step and weather stepping
  tests in [the test protocol](/tooling/ddgi-test-protocol.md).
* **Updated**: sample-driven results in the proposal and the success page.

## 2026-10-12 (mistakes and successes)

* **Added**: [mistakes](/mistakes/) (7) and [successes](/successes/) (6)
  sections, the `Mistake` and `Success` types, and rule 8 in
  [the howto](/kb-howto.md): record both as they happen.

## 2026-10-12 (later)

* **Added**: [DDGI test protocol](/tooling/ddgi-test-protocol.md), from
  the measurements for sample-driven updates: step response with
  `--sun_step`, startup not reproducible, flicker spread over 3 runs,
  A/B with one editor copy per variant, and a storm game-level test with a
  moving emissive object (fixed exposure, `--fixed-fps 60`, averages
  only).
* **Added**: findings [extra code in the apply pass costs](/ddgi/findings/shader-code-cost-without-work.md)
  and [favored set stability](/ddgi/findings/scheduler-favored-set-stability.md).
* **Updated**: [sample-driven updates](/ddgi/improvements/sample-driven-updates.md)
  is implemented on `dev-ddgi-sched`, with results.

## 2026-10-12

* **Initialization**: Created the bundle: project overview, DDGI and XeGTAO
  state, the findings from the XeGTAO work (render graph ordering issue,
  convergence measuring), six GI papers and talks with what they mean for
  DDGI, and a ranked list of DDGI improvement proposals.
