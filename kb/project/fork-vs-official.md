---
type: Finding
title: The fork against official Godot 4.8-rc1
description: Measured on the i9-14900K (MSVC, Phase 3.3), official Godot 4.8-rc1 against the fork control at 259e8050e2 and the fork with mimalloc (value 1); official median over fork median, template_release - scene instancing 2.77x at 10k and 16.68x at 100k, node churn 4.27x at 10k and 22.18x at 100k (with mimalloc 5.11x, 29.62x, 4.65x, 26.47x), so the Ryzen 5 3600 claim (2.2x, 10.7x, 2.8x, 11.4x) holds and is exceeded; script workloads 0.96-1.40x, bullet hell 1.06x, level peak memory 1.77x; spike and per-thread figures of level and bullets as information. The i5-4590 low-end run (GCC, information only) - official / control 3.62x and 29.03x instancing, 4.25x and 28.91x churn, level n/a (official timed out); mimalloc -15.9% on script:script but +9.3% and +10.9% on churn and +17.5-37.6% peak memory; against the same binaries on the i9 under GCC the relative gains are about the same or smaller.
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
  - id: i5
    resource: ../../devtools/out/bench/p33-i5
    title: The i5-4590 run (gitignored) - p33-i5/{alloc1,official}/summary.csv, raw.csv, threads.csv, p33-i5-aa/summary.csv, both logs and check logs
  - id: i9gcc
    resource: ../../devtools/out/bench/p33-i9gcc
    title: The same binaries on the i9 under CachyOS (gitignored, unplanned) - p33-i9gcc/{alloc1,official}/summary.csv, raw.csv, threads.csv, p33-i9gcc-aa/summary.csv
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

# i5-4590 (GCC, template_release, information only)

The low-end reference run (BENCH-17, D-13): no floors, no verdict, and
nothing here changes the allocator decision.

- **Machine:** Intel Core i5-4590 (Haswell, 4 cores, 4 threads), BIOS
  3602, microcode 0x28, CachyOS kernel 7.3.7-2-cachyos; conditions in
  [benchmark protocol](/tooling/benchmark-protocol.md), "Low-end profile:
  i5-4590".
- **Binaries:** control (`259e8050e2`, value 0), `alloc1` (value 1,
  mimalloc 3.7.0) and official 4.8-rc1 (`7c97c29779`), GCC 16.2.1
  template_release with production LTO and the bench options, built on
  the i9-14900K's CachyOS install and copied to the i5 with the level
  `.pck` (`53c3b4bcd079274d`, 569 MB, the same file as on the i9).
- **Runs:** bench CPUs 1-3 (mask `0xe`); the game's worker pool kept at
  14 workers on every side (`WORKERS` lines, the user's choice in plan
  03.3-09); the A/A pair 2026-12-03 from 13:52 UTC, the compare from
  14:36 UTC; no runner patch.
- **Noise:** the A/A pair is a byte copy of the control binary, so its
  median differences are run-to-run noise only, not layout noise.
- **Ratio** = official median / control median, as on the i9 (above 1
  the fork is faster or smaller).

Template_release; time in ms, memory in MB, medians over the rounds:

| Row | Metric | Control | alloc1 | alloc1 vs control (wins of n) | Official | Official / control | A/A (n) |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `scene:instance:10000` | `frame_ms_p50` | 10.609 | 8.691 | -18.2% (5 of 5) | 38.451 | 3.624 | -1.5% (5) |
| `scene:instance:10000` | `peak_ws_mb` | 121.559 | 148.039 | +21.9% (0 of 5) | 114.699 | 0.944 | -0.4% (5) |
| `scene:churn:10000` | `frame_ms_p50` | 0.354 | 0.399 | +9.3% (3 of 11) | 1.506 | 4.254 | -1.1% (11) |
| `scene:churn:10000` | `peak_ws_mb` | 122.969 | 151.852 | +23.0% (0 of 11) | 115.887 | 0.942 | +0.1% (11) |
| `scene:reparent:10000` | `frame_ms_p50` | 0.106 | 0.092 | -13.2% (9 of 11) | 0.107 | 1.009 | +0.9% (11) |
| `scene:reparent:10000` | `peak_ws_mb` | 121.812 | 150.219 | +23.3% (0 of 11) | 112.449 | 0.923 | -0.1% (11) |
| `scene:script:10000` | `frame_ms_p50` | 2.116 | 2.016 | -5.4% (9 of 11) | 2.266 | 1.071 | -0.3% (11) |
| `scene:script:10000` | `peak_ws_mb` | 123.406 | 152.277 | +23.4% (0 of 11) | 113.977 | 0.924 | -0.1% (11) |
| `scene:instance:100000` | `frame_ms_p50` | 105.543 | 86.666 | -17.5% (5 of 5) | 3064.382 | 29.034 | +0.6% (5) |
| `scene:instance:100000` | `peak_ws_mb` | 231.484 | 298.488 | +29.0% (0 of 5) | 251.254 | 1.085 | +0.1% (5) |
| `scene:churn:100000` | `frame_ms_p50` | 4.550 | 5.035 | +10.9% (0 of 11) | 131.535 | 28.909 | -0.6% (11) |
| `scene:churn:100000` | `peak_ws_mb` | 248.016 | 296.062 | +19.4% (0 of 11) | 267.734 | 1.080 | -0.1% (11) |
| `script:script` | `frame_ms_p50` | 4.074 | 3.394 | -15.9% (11 of 11) | 3.908 | 0.959 | -3.2% (11) |
| `script:script` | `peak_ws_mb` | 124.742 | 146.574 | +17.5% (0 of 11) | 114.906 | 0.921 | +0.1% (11) |
| `script:nodes` | `frame_ms_p50` | 4.456 | 4.162 | -7.3% (9 of 11) | 5.889 | 1.322 | +0.9% (11) |
| `script:nodes` | `peak_ws_mb` | 145.781 | 176.742 | +21.0% (0 of 11) | 139.578 | 0.957 | +0.0% (11) |
| `script:instance` | `frame_ms_p50` | 8.333 | 6.523 | -21.7% (11 of 11) | 9.738 | 1.169 | +1.9% (11) |
| `script:instance` | `peak_ws_mb` | 117.855 | 145.098 | +23.1% (0 of 11) | 108.168 | 0.918 | +0.0% (11) |
| `level` | `load_ms` | 823.184 | 802.299 | +0.5% (1 of 3) | n/a (official: timeout) | n/a | -0.5% (2) |
| `level` | `instance_ms` | 108.111 | 97.873 | -11.5% (3 of 3) | n/a (official: timeout) | n/a | +4.8% (2) |
| `level` | `main_ms_p50` | 4.502 | 4.343 | -3.1% (3 of 3) | n/a (official: timeout) | n/a | +1.7% (2) |
| `level` | `render_cpu_ms_p50` | 3.798 | 3.531 | -7.8% (3 of 3) | n/a (official: timeout) | n/a | +5.2% (2) |
| `level` | `peak_ws_mb` | 620.754 | 752.270 | +21.2% (0 of 3) | n/a (official: timeout) | n/a | +0.1% (2) |
| `bullets` | `frame_ms_p50` | 14.642 | 11.374 | -22.3% (5 of 5) | 15.699 | 1.072 | -0.1% (5) |
| `bullets` | `peak_ws_mb` | 263.316 | 362.203 | +37.6% (0 of 5) | 260.426 | 0.989 | +0.1% (5) |
| `gdbench` | `peak_ws_mb` | 509.961 | 550.988 | +8.1% (0 of 5) | 506.266 | 0.993 | +0.0% (5) |
| `gdbench` | `time_ms`, 135 cases | | | median case -2.7% (range -49.5% to +4.8%; faster in 102) | | median 0.987 (range 0.795-1.069) | median of the absolute differences 0.5%, largest 12.9% |
| `editor_startup` | both | n/a (template_release only) | | | | | |
| `micro_engine` | every case | n/a (not run on the i5) | | | | | |

n/a rows and short rows, as the run shows them:

- **The level timed out** (the runner's 600 s limit) in several rounds:
  official in its cold round, after 204 s of CPU, so the runner skipped
  official's level in every round and its level rows are n/a; `alloc1`
  in 2 of the 5 compare rounds (the control in none), so the level rows
  have 3 pairs (`INCOMPLETE` in the runner's terms); the A/A control in 3
  of 5 rounds, so the level's A/A noise rests on 2 pairs. The timed-out
  fork processes had used 12.8-13.2 s of CPU, about what a complete
  level run uses (11.8-12.4 s), so they stalled rather than ran slowly;
  two more rounds finished, but slowly (177 s and 57 s of wall time
  against about 25.5 s). The cause was not looked into. The same
  binaries ran the level without a timeout on the i9 under CachyOS
  (below).
- The level is GPU-bound on this machine (`gpu_ms_p50` 30.2 ms, frame
  p50 31.4 ms), so its frame times say little about the CPU.
- **Memory:** `alloc1` peaks 17.5-37.6% higher than the control on every
  row but gdbench (+8.1%), well past the +15% allowance of the i9 rule;
  on GCC and glibc it is slower on `scene:churn` at both sizes (+9.3%,
  +10.9%). Neither is a verdict (D-13); the Linux default stays value 1
  while the mimalloc 2.5.5 trial (Phase 3.3, plans 11 onward) decides it.

## i9-14900K under CachyOS (GCC, unplanned, information only)

Not in the plan: the CachyOS session also ran the same four binaries
from the same run directory on the i9 under CachyOS (microcode 0x137,
same kernel and GCC), with the same runner, workers (14) and level
`.pck`, on P-cores 1-7 (mask `0xfffc`): A/A from 12:55 UTC, compare
from 13:00 UTC on 2026-12-03, no round timed out. It has no floors and
decides nothing; it is here so the i5 can be compared on the same
compiler. Its A/A noise is at most 1.1% on every row (median absolute
difference 0.5% over the gdbench cases). Its `alloc1` peaks are
7.5-28.3% above the control (level +7.5%, bullets +14.7%, the scene and
script rows 17.3-28.3%), and `scene:churn` is +11.1% (10k) and +15.9%
(100k) slower with `alloc1`, as on the i5.

## Bigger gains on an older CPU?

Same binaries and compiler on both machines: i5 GCC against i9 GCC.
The i9 MSVC figures (the Phase 3.3 series above, other binaries and
compiler) are context only. "alloc1" is its median paired difference
against the control (negative is faster); "Official / control" is the
ratio defined above; the noise is the i5 A/A median difference.

| Family | Row | alloc1: i5 GCC | alloc1: i9 GCC | alloc1: i9 MSVC | Official / control: i5 GCC | i9 GCC | i9 MSVC | i5 A/A |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| scene 10k | `scene:instance:10000` | -18.2% | -17.1% | -44.4% | 3.624 | 3.942 | 2.771 | -1.5% |
| scene 10k | `scene:churn:10000` | +9.3% | +11.1% | -8.0% | 4.254 | 5.017 | 4.275 | -1.1% |
| scene 10k | `scene:reparent:10000` | -13.2% | -3.0% | -6.3% | 1.009 | 0.970 | 0.980 | +0.9% |
| scene 10k | `scene:script:10000` | -5.4% | +0.3% | -18.8% | 1.071 | 0.988 | 0.967 | -0.3% |
| scene 100k | `scene:instance:100000` | -17.5% | -19.0% | -43.8% | 29.034 | 26.629 | 16.680 | +0.6% |
| scene 100k | `scene:churn:100000` | +10.9% | +15.9% | -17.1% | 28.909 | 29.743 | 22.178 | -0.6% |
| script | `script:script` | -15.9% | -10.7% | -24.9% | 0.959 | 0.969 | 0.963 | -3.2% |
| script | `script:nodes` | -7.3% | -8.0% | -7.8% | 1.322 | 1.458 | 1.395 | +0.9% |
| script | `script:instance` | -21.7% | -20.8% | -20.1% | 1.169 | 1.225 | 1.230 | +1.9% |
| gdbench | 135 time cases, median | -2.7% | -2.9% | -12.8% | 0.987 | 0.980 | 1.000 | 0.5% (median absolute) |
| level | `instance_ms` | -11.5% (n=3) | -18.0% | -18.6% | n/a | 1.013 | 1.060 | +4.8% (n=2) |
| level | `load_ms` | +0.5% (n=3) | -3.4% | -14.7% | n/a | 0.997 | 1.032 | -0.5% (n=2) |
| bullets | `frame_ms_p50` | -22.3% | -29.0% | -17.2% | 1.072 | 1.068 | 1.057 | -0.1% |

Per family, i5 against i9 on GCC:

- **Scene 10k:** about the same for `alloc1` on instancing and churn
  (within 2 points, about the A/A noise), bigger on reparent and
  `scene:script` (10 and 6 points, well past it); the fork's lead over
  official is smaller on the i5 for instancing and churn (3.6x and 4.3x
  against 3.9x and 5.0x) and about the same on the small rows.
- **Scene 100k:** `alloc1` about the same on instancing (1.5 points) and
  a smaller slowdown on churn (+10.9% against +15.9%); the fork's lead
  over official is bigger on instancing (29.0x against 26.6x) and about
  the same on churn (28.9x against 29.7x).
- **Script:** `alloc1` bigger on `script:script` (5 points, past its
  3.2% A/A noise) and about the same on `script:nodes` and
  `script:instance`; the fork's lead over official is smaller on
  `script:nodes` and `script:instance` (1.32x and 1.17x against 1.46x and
  1.23x) and the same on `script:script`.
- **gdbench:** about the same for both (median case -2.7% against -2.9%,
  official / control 0.987 against 0.980).
- **Level:** `alloc1` smaller on the i5 (instancing -11.5% against
  -18.0%, load +0.5% against -3.4%), on 3 pairs and an A/A noise of up to
  5% from 2 pairs; the fork against official has no i5 figure (official
  timed out).
- **Bullets:** `alloc1` smaller on the i5 (-22.3% against -29.0%); the
  fork's lead over official about the same (1.072x against 1.068x).

So the older CPU does not show bigger relative gains in general: on GCC
they are about the same or smaller, except `alloc1` on reparent,
`scene:script:10000` and `script:script`, and the fork against official
on `scene:instance:100000`.

## Spikes and threads (i5)

As for the i9 (BENCH-18): medians over the rounds of each process's own
p50, p99 and max, from the compare's `INFO` lines over `raw.csv` (bullets
`frame_ms_p50` is its median from the table); ms, template_release.
Official has no level figures (timeout); `alloc1`'s level figures come
from its 3 complete rounds.

| Workload | Side | `frame_ms_p50` | `frame_ms_p99` | `frame_ms_max` | `main_ms_p99` | `main_ms_max` |
| --- | --- | --- | --- | --- | --- | --- |
| level | official | n/a | n/a | n/a | n/a | n/a |
| level | control | 31.4 | 38.3 | 38.8 | 5.0 | 5.4 |
| level | alloc1 | 31.5 | 38.4 | 38.7 | 4.9 | 5.2 |
| bullets | official | 15.699 | 18.3 | 19.4 | | |
| bullets | control | 14.642 | 17.8 | 18.5 | | |
| bullets | alloc1 | 11.374 | 12.6 | 13.6 | | |

The level's frames are paced by the GPU (worst frame 38.7-38.8 ms on
both fork sides, main thread at most 5.4 ms), so the 20 ms worst frame
the fork shows on the i9 does not stand out here. Its first frame is
441.7 ms on the control and 414.1 ms with `alloc1`. On the i9 under
CachyOS the level's worst frame is again about 17 ms on both fork sides
and 5.7 ms on official.

Per-thread CPU over the driver's window, ms, median over the rounds
(`threads.csv`, `INFO THREADS`; the share is of the process's CPU;
`render` and `physics` are parts of `main`):

| Workload | Side | main | render (in main) | physics (in main) | WorkerThreadPool | other | Window |
| --- | --- | --- | --- | --- | --- | --- | --- |
| level | official | n/a | n/a | n/a | n/a | n/a | n/a |
| level | control | 6320.0 (81.3%) | 2269.9 | 3471.6 | 1350.0 (17.5%) | 100.0 (1.3%) | 18998 |
| level | alloc1 | 5910.0 (80.5%) | 2072.5 | 3404.8 | 1310.0 (18.1%) | 100.0 (1.3%) | 19003 |
| bullets | official | 9170.0 (98.5%) | 1521.2 | 403.4 | 0.0 (0.0%) | 150.0 (1.6%) | 9423 |
| bullets | control | 8650.0 (98.3%) | 1484.3 | 404.5 | 0.0 (0.0%) | 150.0 (1.7%) | 8899 |
| bullets | alloc1 | 6580.0 (98.0%) | 1294.2 | 469.1 | 0.0 (0.0%) | 130.0 (1.9%) | 6855 |

Worker branch: keep-14 (14 workers on 3 bench CPUs). The level spends
17.5-18.1% of its CPU on the workers here, against 28-37% on the i9
(MSVC) and 38-39% on the i9 under CachyOS; the bullet hell runs on the
main thread on every side, as on the i9.
