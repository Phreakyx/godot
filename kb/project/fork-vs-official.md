---
type: Finding
title: The fork against official Godot 4.8-rc1
description: Measured on the i9-14900K (MSVC, Phase 3.3), official Godot 4.8-rc1 against the fork control at 259e8050e2 and the fork with mimalloc (value 1); official median over fork median, template_release - scene instancing 2.77x at 10k and 16.68x at 100k, node churn 4.27x at 10k and 22.18x at 100k (with mimalloc 5.11x, 29.62x, 4.65x, 26.47x), so the Ryzen 5 3600 claim (2.2x, 10.7x, 2.8x, 11.4x) holds and is exceeded; script workloads 0.96-1.40x, bullet hell 1.06x, level peak memory 1.77x; spike and per-thread figures of level and bullets as information.
tags: [benchmark, scene, official, phase-3.3]
status: stable
generated: { by: claude_code/claude-opus-5-5, at: 2026-12-03T12:00:00Z }
sources:
  - id: series
    resource: ../../devtools/out/bench/p33-series
    title: The Phase 3.3 series (gitignored) - official/summary.csv (ratio column), alloc1/summary.csv, raw.csv, threads.csv, meta.json and the series log
  - id: official
    resource: ../../devtools/out/bench/p33-state/official.txt
    title: What the official side ran (editor_startup, level .pck)
  - id: claim
    resource: ../../docs/benchmarks/scene-runtime.md
    title: The scene-runtime claim, measured on the former maintainer's Ryzen 5 3600
  - id: protocol
    resource: ../tooling/benchmark-protocol.md
    title: Benchmark protocol ("Official reference side", "Spike metrics and per-thread CPU")
---

# Method

- **Official side:** Godot 4.8-rc1, commit
  `7c97c297793ce4711679491d34693a5719a79ebe`, built in its own worktree
  with the fork's bench flags (MSVC, `production=yes debug_symbols=yes`,
  C++17 as upstream builds it), editor and template_release. It ran in the
  same series, machine and rounds as the fork (`bench.py compare
  --reference`), never judged: its rows read `INFO`.
- **Fork sides:** the control (plain `bench` variant of `259e8050e2`,
  every backend macro 0) and `alloc1` (`FORK_BACKEND_ALLOCATOR=1`, the
  value Phase 3.3 accepted, see
  [mimalloc allocator](/project/mimalloc-allocator.md)).
- **Ratio** = official median / fork median. Above 1 the fork is faster
  (time) or smaller (memory). "Official / control" is the `ratio` column
  of `official/summary.csv` as the series log printed it (`REF` lines,
  three decimals); "official / alloc1" is the official median over the
  `alloc1` median of `alloc1/summary.csv`, computed the same way.
- **Level `.pck` (D-11):** every side ran the one `.pck` the fork's
  control editor exported (`53c3b4bcd079274d`, 569 MB, tps-demo
  `a82f15448e`); official loaded it cleanly (`official.txt`:
  `level: fork-pck`), so no second export was made.
- **n/a rows (D-10):** official `micro_engine` reads
  `n/a (official: no tests/fork)` (the official tree has no `tests/fork/`),
  and official allocation counts read n/a (no `FORK_ALLOC_COUNTERS`).
  `editor_startup` ran on the official editor (`official.txt`:
  `editor_startup: ok`); its template_release rows are `n/a (editor only)`
  on every side.
- **Conditions:** 2026-12-03 10:18-10:53 UTC, MSVC 14.51.36231, BIOS
  1.K0, microcode 0x12b, Windows build 26100.9974, clocks 3712-4016 MHz,
  no round clock-flagged; full conditions in
  [mimalloc allocator](/project/mimalloc-allocator.md), "Results (Phase
  3.3, MSVC)". n = 11 for the cheap rows, 5 for `scene:instance:100000`,
  the level, bullets, gdbench and editor startup.

# The scene-runtime claim, measured on the i9-14900K

The claim in [scene runtime benchmarks](../../docs/benchmarks/scene-runtime.md)
(Ryzen 5 3600, release, headless, upstream scene code at `12cd0e0924`
against the scene-runtime branch): scene instancing **2.2x** at 10k and
**10.7x** at 100k, node churn **2.8x** at 10k and **11.4x** at 100k.

`frame_ms_p50`, ms, median:

| Row | Build | Official | Control | Official / control | alloc1 | Official / alloc1 | Ryzen 5 3600 claim |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `scene:instance:10000` | editor | 22.462 | 8.084 | 2.779 | 5.244 | 4.283 | |
| `scene:instance:10000` | template_release | 20.993 | 7.576 | 2.771 | 4.108 | 5.110 | 2.2x |
| `scene:instance:100000` | editor | 1369.137 | 93.907 | 14.580 | 55.483 | 24.677 | |
| `scene:instance:100000` | template_release | 1352.973 | 81.113 | 16.680 | 45.686 | 29.615 | 10.7x |
| `scene:churn:10000` | editor | 0.910 | 0.251 | 3.625 | 0.232 | 3.922 | |
| `scene:churn:10000` | template_release | 0.855 | 0.200 | 4.275 | 0.184 | 4.647 | 2.8x |
| `scene:churn:100000` | editor | 67.061 | 3.708 | 18.085 | 3.128 | 21.439 | |
| `scene:churn:100000` | template_release | 65.692 | 2.962 | 22.178 | 2.482 | 26.467 | 11.4x |

The i9 confirms the claim and exceeds it on all four rows (template_release
2.77x, 16.68x, 4.27x and 22.18x for the control), though the two
comparisons differ: the Ryzen one isolated the scene-runtime branch
against upstream's scene code of its day, while this one is official
4.8-rc1 against the whole fork (scene runtime plus the core containers,
built as C++20) on a faster machine.

# The rest of the suite

Median per side; time in ms, memory in MB:

| Workload | Metric | Build | Official | Control | Official / control | alloc1 | Official / alloc1 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `scene:instance:10000` | `peak_ws_mb` | editor | 110.121 | 113.219 | 0.973 | 116.895 | 0.942 |
| `scene:instance:10000` | `peak_ws_mb` | template_release | 90.676 | 93.012 | 0.975 | 96.293 | 0.942 |
| `scene:instance:100000` | `peak_ws_mb` | editor | 270.043 | 245.473 | 1.100 | 280.301 | 0.963 |
| `scene:instance:100000` | `peak_ws_mb` | template_release | 238.168 | 209.879 | 1.135 | 246.582 | 0.966 |
| `scene:churn:10000` | `peak_ws_mb` | editor | 110.645 | 114.391 | 0.967 | 118.562 | 0.933 |
| `scene:churn:10000` | `peak_ws_mb` | template_release | 91.172 | 94.160 | 0.968 | 98.418 | 0.926 |
| `scene:churn:100000` | `peak_ws_mb` | editor | 304.582 | 282.051 | 1.080 | 269.441 | 1.130 |
| `scene:churn:100000` | `peak_ws_mb` | template_release | 271.668 | 244.508 | 1.111 | 245.410 | 1.107 |
| `scene:reparent:10000` | `frame_ms_p50` | editor | 0.063 | 0.066 | 0.955 | 0.061 | 1.033 |
| `scene:reparent:10000` | `frame_ms_p50` | template_release | 0.049 | 0.050 | 0.980 | 0.047 | 1.043 |
| `scene:reparent:10000` | `peak_ws_mb` | editor | 106.957 | 113.324 | 0.944 | 117.016 | 0.914 |
| `scene:reparent:10000` | `peak_ws_mb` | template_release | 87.758 | 93.074 | 0.943 | 96.875 | 0.906 |
| `scene:script:10000` | `frame_ms_p50` | editor | 1.480 | 1.474 | 1.004 | 1.232 | 1.201 |
| `scene:script:10000` | `frame_ms_p50` | template_release | 1.208 | 1.249 | 0.967 | 1.015 | 1.190 |
| `scene:script:10000` | `peak_ws_mb` | editor | 108.492 | 114.875 | 0.944 | 118.305 | 0.917 |
| `scene:script:10000` | `peak_ws_mb` | template_release | 89.188 | 94.414 | 0.945 | 97.676 | 0.913 |
| `script:script` | `frame_ms_p50` | editor | 2.654 | 2.650 | 1.002 | 2.164 | 1.226 |
| `script:script` | `frame_ms_p50` | template_release | 2.241 | 2.326 | 0.963 | 1.761 | 1.273 |
| `script:script` | `peak_ws_mb` | editor | 109.527 | 115.172 | 0.951 | 116.422 | 0.941 |
| `script:script` | `peak_ws_mb` | template_release | 88.297 | 94.043 | 0.939 | 93.844 | 0.941 |
| `script:nodes` | `frame_ms_p50` | editor | 2.046 | 1.512 | 1.353 | 1.408 | 1.453 |
| `script:nodes` | `frame_ms_p50` | template_release | 1.756 | 1.259 | 1.395 | 1.147 | 1.531 |
| `script:nodes` | `peak_ws_mb` | editor | 136.770 | 139.520 | 0.980 | 142.012 | 0.963 |
| `script:nodes` | `peak_ws_mb` | template_release | 115.129 | 118.039 | 0.975 | 120.492 | 0.955 |
| `script:instance` | `frame_ms_p50` | editor | 4.457 | 3.753 | 1.188 | 2.979 | 1.496 |
| `script:instance` | `frame_ms_p50` | template_release | 4.097 | 3.330 | 1.230 | 2.725 | 1.503 |
| `script:instance` | `peak_ws_mb` | editor | 102.262 | 108.105 | 0.946 | 110.109 | 0.929 |
| `script:instance` | `peak_ws_mb` | template_release | 82.855 | 88.820 | 0.933 | 89.730 | 0.923 |
| `level` | `load_ms` | editor | 534.943 | 525.907 | 1.017 | 449.217 | 1.191 |
| `level` | `load_ms` | template_release | 520.027 | 503.715 | 1.032 | 431.040 | 1.206 |
| `level` | `instance_ms` | editor | 89.942 | 81.417 | 1.105 | 66.886 | 1.345 |
| `level` | `instance_ms` | template_release | 74.236 | 70.005 | 1.060 | 57.240 | 1.297 |
| `level` | `main_ms_p50` | editor | 2.757 | 2.597 | 1.062 | 2.560 | 1.077 |
| `level` | `main_ms_p50` | template_release | 2.506 | 2.713 | 0.924 | 2.670 | 0.939 |
| `level` | `render_cpu_ms_p50` | editor | 1.271 | 1.425 | 0.892 | 1.405 | 0.905 |
| `level` | `render_cpu_ms_p50` | template_release | 1.224 | 1.362 | 0.899 | 1.334 | 0.918 |
| `level` | `peak_ws_mb` | editor | 2503.719 | 1425.207 | 1.757 | 1464.820 | 1.709 |
| `level` | `peak_ws_mb` | template_release | 2472.949 | 1397.621 | 1.769 | 1432.820 | 1.726 |
| `bullets` | `frame_ms_p50` | editor | 5.489 | 5.223 | 1.051 | 4.796 | 1.144 |
| `bullets` | `frame_ms_p50` | template_release | 4.905 | 4.642 | 1.057 | 3.838 | 1.278 |
| `bullets` | `peak_ws_mb` | editor | 490.062 | 480.211 | 1.021 | 496.793 | 0.986 |
| `bullets` | `peak_ws_mb` | template_release | 461.055 | 450.320 | 1.024 | 465.824 | 0.990 |
| `gdbench` | `peak_ws_mb` | editor | 334.594 | 339.562 | 0.985 | 582.660 | 0.574 |
| `gdbench` | `peak_ws_mb` | template_release | 316.141 | 320.371 | 0.987 | 497.961 | 0.635 |
| `editor_startup` | `wall_ms` | editor | 1545.632 | 1643.494 | 0.940 | 1434.798 | 1.077 |
| `editor_startup` | `peak_ws_mb` | editor | 658.273 | 686.730 | 0.959 | 683.340 | 0.963 |
| `editor_startup` | both | template_release | n/a (editor only) | n/a | | n/a | |
| `micro_engine` | every case | both | n/a (official: no tests/fork) | | | | |

What it shows:

- **Scripts:** `script:nodes` and `script:instance` are 1.19-1.40x
  faster on the fork control; `script:script` and `scene:script:10000`
  are within 4% of official (0.96-1.00x). With mimalloc every script row
  is 1.19-1.53x faster than official.
- **The level** loads (1.017-1.032) and instances (1.060-1.105) faster
  on the fork control and peaks at 1.4 GB against official's 2.5 GB
  (1.757-1.769); its render CPU is about 10% lower on official
  (0.892-0.899). `main_ms_p50` is faster on the fork control on editor
  (1.062) and slower on template_release (0.924).
- **Bullet hell** 1.05-1.06x faster on the fork control, 1.14-1.28x with
  mimalloc.
- **Memory of the small workloads:** official peaks lower on every 10k
  scene and script row (0.933-0.980 against the control, 0.906-0.963
  against alloc1); the 100k rows peak lower on the fork control
  (1.080-1.135).
- **Editor startup** is 6% slower on the fork control (0.940) and 7.7%
  faster with mimalloc (1.077); its peak is 4% higher on both fork sides.
- **gdbench**, 270 cases (time, information only): official over control
  median 1.000, range 0.451-1.516, from the `ratio` column; its peak is
  within 1.5% of official on the control and 57-74% above it with
  mimalloc (purge delay; see [mimalloc allocator](/project/mimalloc-allocator.md)).

# Spikes and threads (i9, information only, BENCH-18)

The medians over rounds of each process's own p50, p99 and max (never a
percentile of pooled frames), from the series' `INFO` lines over
`raw.csv` (bullets `frame_ms_p50` is its judged median); ms, one decimal
as the driver prints them except the judged bullets p50:

| Workload | Build | Side | `frame_ms_p50` | `frame_ms_p99` | `frame_ms_max` | `main_ms_p99` | `main_ms_max` |
| --- | --- | --- | --- | --- | --- | --- | --- |
| level | editor | official | 5.2 | 6.9 | 8.5 | 3.1 | 4.3 |
| level | editor | control | 5.3 | 7.1 | 20.4 | 2.9 | 4.1 |
| level | editor | alloc1 | 5.2 | 7.0 | 20.8 | 2.8 | 4.1 |
| level | template_release | official | 4.8 | 6.5 | 7.9 | 2.8 | 3.9 |
| level | template_release | control | 5.3 | 7.2 | 21.1 | 2.9 | 3.9 |
| level | template_release | alloc1 | 5.2 | 7.0 | 20.6 | 2.9 | 4.2 |
| bullets | editor | official | 5.489 | 6.3 | 7.4 | | |
| bullets | editor | control | 5.223 | 5.9 | 8.2 | | |
| bullets | editor | alloc1 | 4.796 | 5.4 | 7.0 | | |
| bullets | template_release | official | 4.905 | 5.7 | 7.4 | | |
| bullets | template_release | control | 4.642 | 5.3 | 6.1 | | |
| bullets | template_release | alloc1 | 3.838 | 4.4 | 4.9 | | |

The level's worst frame is about 20 ms on both fork sides and about 8 ms
on official, while its main-thread maximum is about 4 ms on all three:
the fork's long frame is not main-thread work (its frame p99 is 6.5-7.2
ms on every side). Its first frame also differs: official 307.7 and
303.0 ms, the fork control 156.4 and 143.3 ms (editor, template_release).

Per-thread CPU over the driver's window, ms, median over the rounds
(`threads.csv`, `INFO THREADS`; the share is of the process's CPU).
`render` and `physics` are parts of `main` (the engine's own render and
physics-process times on the main thread), not extra threads; the
physics figure on the level includes the step whose jobs run on the
workers:

| Workload | Build | Side | main | render (in main) | physics (in main) | WorkerThreadPool | other | Window |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| level | editor | official | 2968.8 (72.0%) | 746.3 | 2758.7 | 1156.2 (28.0%) | 0.0 (0.0%) | 3203 |
| level | editor | control | 3109.4 (67.8%) | 841.9 | 2623.0 | 1468.8 (31.9%) | 0.0 (0.0%) | 3297 |
| level | editor | alloc1 | 3078.1 (68.6%) | 828.2 | 2590.7 | 1343.8 (31.4%) | 0.0 (0.0%) | 3246 |
| level | template_release | official | 2750.0 (66.0%) | 719.0 | 2590.9 | 1375.0 (33.2%) | 31.2 (0.8%) | 2979 |
| level | template_release | control | 3078.1 (63.3%) | 806.5 | 2717.5 | 1765.6 (36.7%) | 0.0 (0.0%) | 3318 |
| level | template_release | alloc1 | 2968.8 (68.6%) | 791.6 | 2709.6 | 1359.4 (31.4%) | 0.0 (0.0%) | 3258 |
| bullets | editor | official | 3109.4 (100.0%) | 460.8 | 117.9 | 0.0 (0.0%) | 0.0 (0.0%) | 3316 |
| bullets | editor | control | 2984.4 (100.0%) | 462.4 | 117.4 | 0.0 (0.0%) | 0.0 (0.0%) | 3151 |
| bullets | editor | alloc1 | 2750.0 (100.0%) | 465.8 | 99.9 | 0.0 (0.0%) | 0.0 (0.0%) | 2896 |
| bullets | template_release | official | 2859.4 (100.0%) | 422.8 | 113.3 | 0.0 (0.0%) | 0.0 (0.0%) | 2957 |
| bullets | template_release | control | 2656.2 (100.0%) | 417.1 | 106.3 | 0.0 (0.0%) | 0.0 (0.0%) | 2785 |
| bullets | template_release | alloc1 | 2234.4 (100.0%) | 402.5 | 82.3 | 0.0 (0.0%) | 0.0 (0.0%) | 2316 |

"Window" is the median window length (ms, `window_ms` in `threads.csv`).
The bullet hell runs entirely on the main thread on every side; the
level spends 28-37% of its CPU on the workers.
