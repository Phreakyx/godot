---
type: Finding
title: A/A noise floors on the i9-14900K (MSVC, GCC, Clang)
description: The largest paired difference between two same-source builds for every suite workload, metric and build type, and for every micro case, on MSVC, GCC and Clang; frame floors 1-15% (cheap Linux frames up to 53% from one round), level 0.3-8%, gdbench cases median 2-4%, micro cases median 5-7%; perf counters next to the Linux medians; Linux peak memory of the small workloads not measured (BENCH-13 dropped 2026-12-02, MSVC decides). MSVC layout floors (Phase 3.1, three twins, BENCH-12 met): frame rows up to 18.8%, one-sided offsets of 5-10% where A/A was 1-2%, case medians about doubled. Bullets (Phase 3.3, template_release): frame_ms_p50 A/A 0.92%, layout 1.99%; peak_ws_mb A/A 0.43%, layout 0.45%.
tags: [benchmark, noise-floor, msvc, gcc, clang, linux, i9-14900K, phase-2]
status: stable
generated: { by: claude_code/claude-opus-5-5, at: 2026-11-21T03:00:00Z }
sources:
  - id: floors
    resource: ../../devtools/bench/floors.json
    title: The floors as data, read by bench.py compare
  - id: protocol
    resource: ../tooling/benchmark-protocol.md
    title: Benchmark protocol
---

# What a floor is

The floor of a metric is the largest |paired difference| of n alternating
rounds between the bench control and its A/A twin, two builds of the same
source with their own objects (D-04, [protocol](/tooling/benchmark-protocol.md)).
`compare` reads them from `devtools/bench/floors.json` (7834 entries: 5859 A/A floors keyed
`workload|case|metric|build|compiler`, 1975 MSVC, 1942 each GCC and Clang, and
1975 MSVC layout floors keyed `layout|...|msvc`, see "Layout floors (MSVC)") and refuses a stored floor whose
compiler, BIOS, microcode, OS build or n differ from the run
(`RE-MEASURE-AA`).

# Conditions

| Item | Value |
| --- | --- |
| Source | `dev` at `1fe5a7927c` plus plan 02-10's changes (the commit that adds this entry) |
| Compiler | MSVC toolset 14.51.36231, Visual Studio 18.11.0, `production=yes`, bench builds (`FORK_ALLOC_COUNTERS=1`) |
| CPU | Intel i9-14900K, bench CPUs 0xfffc (P-cores 1-7, both threads of each); the runner on the others |
| Firmware | BIOS 1.K0, microcode 0x12b |
| OS | Windows 11 IoT Enterprise LTSC 2024, build 26100.9711 |
| Power | plan `fe1217fb-3f66-46bf-adc6-e48c27825f80` (Bitsum Highest Performance), core parking off (all `CPMINCORES` 100), Game Mode on |
| Load at start | bench CPUs 4.6% busy (suite), 8.5% (micro); default `--max-load 10`; PC left idle |
| Clocks | suite 3880-4277 MHz, round 5 flagged (1 of 11, more than 5% off the median); micro 3495-3678 MHz, no measured round flagged |
| Workers | game runs 14, editor-mode runs (`editor_startup`) 32 (D-12) |
| Series | `aa --workloads all` (12.8 min planned) and `micro --aa`, 2026-11-21 |

Rounds 6-11 of the suite run only the n = 11 workloads, so their effective
clock (an average over all bench CPUs, idle ones included) is lower than
that of rounds 1-5, where gdbench, the level and editor startup run too.

# Floors per workload (MSVC)

| Workload | Metric | editor | template_release | n |
| --- | --- | --- | --- | --- |
| `scene:instance:10000` | `frame_ms_p50` | 3.04% | 10.80% | 11 |
| `scene:instance:10000` | `peak_ws_mb` | 0.51% | 0.99% | 11 |
| `scene:churn:10000` | `frame_ms_p50` | 6.75% | 9.90% | 11 |
| `scene:churn:10000` | `peak_ws_mb` | 0.55% | 0.40% | 11 |
| `scene:reparent:10000` | `frame_ms_p50` | 3.13% | 8.93% | 11 |
| `scene:reparent:10000` | `peak_ws_mb` | 0.44% | 0.41% | 11 |
| `scene:script:10000` | `frame_ms_p50` | 1.16% | 1.79% | 11 |
| `scene:script:10000` | `peak_ws_mb` | 0.43% | 0.62% | 11 |
| `script:nodes` | `frame_ms_p50` | 5.38% | 5.12% | 11 |
| `script:nodes` | `peak_ws_mb` | 0.44% | 0.71% | 11 |
| `script:script` | `frame_ms_p50` | 1.04% | 6.94% | 11 |
| `script:script` | `peak_ws_mb` | 0.48% | 0.56% | 11 |
| `script:instance` | `frame_ms_p50` | 7.16% | 14.82% | 11 |
| `script:instance` | `peak_ws_mb` | 1.23% | 1.04% | 11 |
| `gdbench` | `peak_ws_mb` | 0.17% | 0.10% | 5 |
| `gdbench` cases (135) | `time_ms` | median 3.8%, p90 11.5%, max 71% | median 3.1%, p90 10.0%, max 33% | 5 |
| `editor_startup` | `wall_ms` | 6.41% | n/a (editor only) | 5 |
| `editor_startup` | `peak_ws_mb` | 1.06% | n/a | 5 |
| `level` | `main_ms_p50` | 5.60% | 0.30% | 5 |
| `level` | `render_cpu_ms_p50` | 7.99% | 1.86% | 5 |
| `level` | `instance_ms` | 5.14% | 2.08% | 5 |
| `level` | `load_ms` | 0.89% | 1.35% | 5 |
| `level` | `peak_ws_mb` | 0.32% | 0.28% | 5 |
| `micro_engine` | `peak_ws_mb` | 0.20% | 0.26% | 11 |
| `micro_engine` cases (298) | `ns_per_op` | median 7.4%, p90 25.6%, max 116% | median 6.7%, p90 24.3%, max 1238% | 11 |

Each per-case floor is in `floors.json`; the table summarizes them.

What sets the large ones:

- **Systematic A/A offset.** `script:script` on template_release reads the
  twin 4.3-6.9% slower in all 11 rounds: the two same-source builds differ
  in code layout, not in noise. Its 6.94% floor is that offset. On editor
  the same workload is 1.04%.
- **Two-sided spread.** `script:instance` template_release ranges from
  -14.8% to +13.0% over the rounds (editor -2.0% to +7.2%). In 02-04 (5
  rounds, loaded PC) the twin read +17.7% in every round; at the default
  load it is no longer one-sided, so it is noise, not layout.
- **Single rounds.** Most scene floors on template_release come from one
  or two rounds (`scene:instance` +10.8% in round 4, `scene:churn` +9.9%
  in round 8, with the others within 4%); the level's `main_ms_p50` on
  editor is the one clock-flagged round (+5.6%, the rest within 0.1%).
  The floor is the largest difference by definition (D-04), so one such
  round sets it.
- **gdbench cases.** Each case times one call per process. At the default
  load the median case floor is 3.1-3.8% (02-04 saw about 23% on a busy
  PC); 14-19 of 135 cases are above 10%, the widest
  `gdbench_dictionary.benchmark_iterate_string_100k` (71%, editor) and
  `string_manipulation.benchmark_find` (33%, template_release). The
  runner stays at one call per case; a candidate whose target is one of
  the wide cases needs several timed calls per case first.
- **micro_engine cases.** At n = 11 the median case floor is 6.7-7.4%
  (30% at n = 5 in 02-07 on a busy PC); about a third of the cases are
  above 10%, mostly small N (timed regions of 0.1-1 ms), where one slow
  process sets the floor. Micro cases never decide acceptance
  (Pitfall 2), so the timed regions stay as they are; a Variant-container
  candidate (kept on the table, [family shares](/project/family-shares.md))
  would lengthen them first.

# Floors per workload (GCC and Clang)

Measured in one CachyOS session on the same PC
([Linux builds](/project/linux-build.md)), `bench.py aa --workloads all
--counters` and `micro --aa` per compiler.

| Item | Value |
| --- | --- |
| Source | `7b81582fab` plus the session's local fixes (test and runner files only, committed afterwards) |
| Compilers | GCC 16.2.1 20260810 (full LTO), Clang 23.1.5 (ThinLTO, lld), held with `IgnorePkg`; bench builds (`FORK_ALLOC_COUNTERS=1`) |
| CPU | i9-14900K, bench CPUs 0xfffc (CPUs 2-15, P-cores 1-7, both threads); the runner on 0xffff0003 |
| Firmware | BIOS 1.K0, microcode 0x137 (loaded at boot; Windows runs 0x12b) |
| OS | CachyOS, kernel 7.3.5-2-cachyos |
| Power | governor `performance`, EPP `performance`, boost on (`no_turbo` 0), sched_ext disabled (`scx_loader` stopped for the series), `perf_event_paranoid` 2 |
| Load at start | bench CPUs 2.3% (GCC suite), 0.1% (Clang suite), 0.0-0.2% (micro) |
| Clocks | mean `scaling_cur_freq`: GCC suite 4950-5543 MHz, rounds 7 and 10 flagged; Clang suite 5245-5441 MHz, none flagged; micro 5475-5704 MHz, none flagged. A different measure from the Windows effective clock, which averages idle CPUs in, so the two are not compared |
| Workers | game runs 14, editor-mode runs 32, on Linux too (D-12, research A1) |
| Series | GCC suite 13.2 min planned, Clang 9.0 min; 2026-11-21 |

| Workload | Metric | GCC editor | GCC template_release | Clang editor | Clang template_release | n |
| --- | --- | --- | --- | --- | --- | --- |
| `scene:instance:10000` | `frame_ms_p50` | 9.04% | 1.33% | 7.74% | 8.31% | 11 |
| `scene:churn:10000` | `frame_ms_p50` | 1.32% | 21.55% | 8.55% | 53.45% | 11 |
| `scene:reparent:10000` | `frame_ms_p50` | 2.38% | 6.25% | 4.76% | 21.43% | 11 |
| `scene:script:10000` | `frame_ms_p50` | 3.44% | 3.44% | 10.06% | 8.16% | 11 |
| `script:nodes` | `frame_ms_p50` | 9.62% | 15.90% | 15.21% | 13.32% | 11 |
| `script:script` | `frame_ms_p50` | 5.61% | 3.00% | 3.28% | 2.20% | 11 |
| `script:instance` | `frame_ms_p50` | 9.02% | 9.10% | 9.99% | 7.22% | 11 |
| scene and script (7), `gdbench` | `peak_ws_mb` | not stored (below) | not stored | not stored | not stored | |
| `gdbench` cases (135) | `time_ms` | median 3.4%, p90 9.1%, max 53% | median 2.8%, p90 9.8%, max 24% | median 2.3%, p90 7.5%, max 45% | median 2.2%, p90 5.8%, max 38% | 5 |
| `editor_startup` | `wall_ms` | 0.16% | n/a | 7.42% | n/a | 5 |
| `editor_startup` | `peak_ws_mb` | 0.10% | n/a | 0.28% | n/a | 5 |
| `level` | `main_ms_p50` | 1.55% | 0.69% | 0.47% | 0.36% | 5 |
| `level` | `render_cpu_ms_p50` | 1.76% | 0.52% | 2.39% | 1.48% | 5 |
| `level` | `instance_ms` | 4.39% | 4.48% | 2.28% | 6.10% | 5 |
| `level` | `load_ms` | 2.12% | 1.78% | 2.71% | 1.36% | 5 |
| `level` | `peak_ws_mb` | 0.19% | 0.20% | 1.29% | 1.11% | 5 |
| `micro_engine` | `peak_ws_mb` | 0.21% | not stored | 0.31% | not stored | 11 |
| `micro_engine` cases (298) | `ns_per_op` | median 5.9%, p90 28.4%, max 315% | median 5.9%, p90 27.6%, max 83% | median 7.3%, p90 33.8%, max 345% | median 5.1%, p90 21.1%, max 251% | 11 |

What sets the large ones on Linux:

- **Single rounds on cheap frames.** Every Linux floor above 10% comes
  from one or two rounds, with the rest within a few percent:
  `scene:churn` template_release reads +21.6% (GCC) and +53.4% (Clang)
  in one round and within 6% in the other ten; Clang `scene:reparent`
  template_release -21.4% in one round; `script:nodes` 13-16% in one
  round on both compilers. `scene:churn` and `scene:reparent` frames
  take 0.12-0.15 ms and 0.03-0.04 ms, so their medians also move in
  steps of 0.7-3%. A candidate aimed at them needs a heavier variant of
  the workload, not more rounds.
- **Clang editor startup** is bimodal: two of five rounds read -7.2% and
  -7.4%, the others within 0.1% (GCC: 0.16%).
- **No layout offset on `script:script` template_release.** The MSVC
  twin reads 4.3-6.9% slower in every round; on GCC and Clang all rounds
  but one lie within 1%, and the floors (3.00%, 2.20%) are that one
  round. The editor floors are 5.61% and 3.28%, the reverse of MSVC.
- **gdbench and micro_engine cases** look like MSVC's: median case
  floors 2-4% and 5-7%, the widest cases one call or one small-N process
  (`array.benchmark_packed_*` on GCC editor, `string_manipulation` split
  and rsplit on Clang, `*_sname_insert_0` and iterate at 16-256 in
  micro_engine).

**Peak memory of the small workloads is not measured yet.** In these
series every Linux workload whose peak stayed below about 604 MiB read
exactly the runner's own peak (603.39 MiB GCC, 604.39 MiB Clang, every
round, both builds): the runner had read the 569 MB level pack into
memory to hash it, and Linux starts a child's `ru_maxrss` at the
spawning process's peak (the old address space's high-water mark is
kept across `exec`; with `vfork` that space is the runner's). The 34
affected entries (scene and script workloads and gdbench on both builds,
micro_engine on template_release, per compiler) are left out of
`floors.json`, so `compare` reports `NO-FLOOR` for them, not a verdict.
The runner now hashes in chunks and refuses a child peak that is not
above its own (`bench_linux.child_peak_bytes`); the next CachyOS session
would have re-measured these floors (`aa --workloads all` per compiler);
BENCH-13 dropped that (below). Editor
startup, the level and micro_engine on editor peaked above the runner,
so their floors are real. See
[the mistake](/mistakes/child-peak-rss-inherits-the-runners.md).

**Dropped (BENCH-13, user decision 2026-12-02).** Phase 3 moved the Linux
peak-memory floors of the small workloads and the Linux tiny-maps micro
floors to Phase 3.1 (BENCH-13). Phase 3.1 dropped them unmeasured: MSVC
results decide, and there is no Linux series, so no Linux floors or
layout floors are measured. The 34 entries stay out of `floors.json`
and read `NO-FLOOR`.

## Counters (perf stat, one pass per binary after the timed rounds)

Counted on the P-cores (`cpu_core/*/u`), never judged. The time is the
control's median (frame median for scene and script, wall time for
editor startup, main-thread frame median for the level).

| Workload | Build | GCC time | GCC instructions | GCC IPC | GCC cache misses (rate) | Clang time | Clang instructions | Clang IPC | Clang cache misses (rate) |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `scene:instance:10000` | editor | 4.34 ms | 12.69 G | 2.88 | 1.4 M (1.9%) | 4.33 ms | 13.31 G | 3.02 | 1.8 M (2.3%) |
| `scene:instance:10000` | template_release | 3.58 ms | 10.80 G | 2.86 | 1.2 M (1.7%) | 3.66 ms | 11.22 G | 3.02 | 1.2 M (1.8%) |
| `scene:churn:10000` | editor | 0.15 ms | 1.48 G | 2.44 | 1.3 M (18.2%) | 0.15 ms | 1.45 G | 2.43 | 1.6 M (21.3%) |
| `scene:churn:10000` | template_release | 0.12 ms | 1.25 G | 2.54 | 1.0 M (16.5%) | 0.12 ms | 1.21 G | 2.54 | 1.2 M (18.4%) |
| `scene:reparent:10000` | editor | 0.04 ms | 1.22 G | 2.44 | 1.3 M (22.9%) | 0.04 ms | 1.18 G | 2.43 | 1.5 M (24.9%) |
| `scene:reparent:10000` | template_release | 0.03 ms | 1.05 G | 2.56 | 1.0 M (21.1%) | 0.03 ms | 1.01 G | 2.54 | 1.1 M (22.6%) |
| `scene:script:10000` | editor | 0.73 ms | 4.18 G | 3.49 | 1.5 M (3.5%) | 0.73 ms | 4.47 G | 3.77 | 1.7 M (4.0%) |
| `scene:script:10000` | template_release | 0.59 ms | 3.59 G | 3.70 | 1.1 M (2.9%) | 0.62 ms | 3.73 G | 3.80 | 1.2 M (3.4%) |
| `script:nodes` | editor | 1.18 ms | 4.21 G | 2.64 | 10.6 M (10.2%) | 1.22 ms | 4.39 G | 2.71 | 10.6 M (10.2%) |
| `script:nodes` | template_release | 1.03 ms | 3.59 G | 2.58 | 8.8 M (8.8%) | 1.04 ms | 3.67 G | 2.66 | 8.4 M (8.7%) |
| `script:script` | editor | 1.71 ms | 5.68 G | 2.78 | 1.3 M (4.6%) | 1.71 ms | 5.68 G | 2.81 | 1.6 M (5.3%) |
| `script:script` | template_release | 1.39 ms | 4.99 G | 2.99 | 1.0 M (4.1%) | 1.34 ms | 4.85 G | 3.02 | 1.1 M (4.7%) |
| `script:instance` | editor | 2.85 ms | 7.39 G | 2.33 | 1.3 M (0.9%) | 2.91 ms | 7.61 G | 2.41 | 1.5 M (1.1%) |
| `script:instance` | template_release | 2.50 ms | 6.62 G | 2.42 | 1.0 M (0.8%) | 2.52 ms | 6.79 G | 2.48 | 1.1 M (0.9%) |
| `gdbench` | editor | per case | 111.54 G | 2.97 | 84.6 M (37.4%) | per case | 110.76 G | 3.00 | 83.9 M (37.5%) |
| `gdbench` | template_release | per case | 100.09 G | 3.15 | 73.7 M (35.9%) | per case | 97.06 G | 3.16 | 73.7 M (36.2%) |
| `editor_startup` | editor | 1188.5 ms | 11.70 G | 1.74 | 27.4 M (42.7%) | 1187.4 ms | 12.13 G | 1.80 | 27.2 M (44.4%) |
| `level` | editor | 1.95 ms | 99.64 G | 1.94 | 200.2 M (18.5%) | 1.48 ms | 56.09 G | 1.73 | 115.6 M (15.7%) |
| `level` | template_release | 1.75 ms | 102.06 G | 1.92 | 206.3 M (17.8%) | 1.40 ms | 51.31 G | 1.66 | 99.6 M (14.4%) |
| `micro_engine` | editor | per case | 24.84 G | 1.03 | 196.2 M (36.1%) | per case | 25.52 G | 1.05 | 194.4 M (35.7%) |
| `micro_engine` | template_release | per case | 23.74 G | 1.03 | 183.8 M (34.6%) | per case | 24.48 G | 1.06 | 181.2 M (34.9%) |

The A/A twin's instruction count is within 0.25% of the control's on
every workload but the level (+5.8 to +14.7% on GCC, -0.3 to +5.4% on
Clang): the level runs for a fixed time, so the pass counts whatever
frames and loading fit, not a fixed amount of work. So a counted
instruction difference between candidate and control is evidence on the
scene, script, gdbench and micro_engine workloads, not on the level. The
level's counts also differ about 2x between the compilers for a run of
the same length; why was not looked into.

## A/A allocation counts on Linux

Identical on both builds for every count of every workload, as on MSVC,
except the level's `load_allocs` (within 30 of 1.07-1.11M) and
`fly_allocs` (within 54 of 0.68-0.70M), COUNT-NONDETERMINISTIC on both
compilers; `fly_reallocs` is identical.

# Micro tier floors (standalone harness, n = 11)

MSVC, refreshed 2026-11-22 with `micro --aa --write-floors` in the idle
window of the ALLOC-02 series ([alloc-vs-pool](/project/alloc-vs-pool.md)),
same compiler, firmware and OS as above; bench CPUs 2.9% busy at the
start, effective clocks 3707-4113 MHz, rounds 0 and 7 of 12
clock-flagged. Every MSVC micro floor was rewritten and the 16 tiny-maps
cases were added; no engine floor changed. The first measurement
(2026-11-21, median 5.4%, 1049 cases) is replaced.

| Family | Cases | Median floor | Largest case floor |
| --- | --- | --- | --- |
| `hashmap` | 138 | 7.3% | 40.1% (`hashmap_i64_miss_0`) |
| `ahashmap` | 138 | 9.2% | 132.4% (`ahashmap_ptr_churn_16`) |
| `hashset` | 138 | 8.5% | 99.8% (`hashset_i64_copy_0`) |
| `rbmap` | 132 | 6.8% | 82.3% (`rbmap_str_miss_1`) |
| `rbset` | 132 | 6.7% | 102.0% (`rbset_str_miss_1`) |
| `list` | 27 | 7.8% | 28.7% (`list_i64_copy_0`) |
| `vector` | 40 | 6.7% | 74.2% (`vector_str_iterate_32768`) |
| `localvector` | 40 | 7.5% | 110.5% (`localvector_i64_copy_0`) |
| `string` | 2 | 5.8% | 7.2% (`string_copy_detach_128`) |
| `hash` | 6 | 6.4% | 14.3% (`hash_bytes_8`) |
| tiny maps (`hashmap_tiny_*`, `hashset_tiny_*`) | 16 | 9.7% | 16.6% (`hashset_tiny_ptr_hit_2`) |
| third-party controls | 256 | 7.0% | 97.2% (`ctl_gtl_flat_str_iterate_256`) |

All 1065 cases: median 7.3%. Godot rows p90 22.1%, controls p90 17.0%.
Tiny-maps floors: `build` 7.6-10.4% (HashMap), 9.2-11.2% (HashSet);
`hit` 6.4-12.6% (HashMap), 5.4-16.6% (HashSet).

GCC 16.2.1 and Clang 23.1.5 (`g++` and `clang++ -O2`, the same flags on
every side):

| Family | Cases | GCC median | GCC largest | Clang median | Clang largest |
| --- | --- | --- | --- | --- | --- |
| `hashmap` | 138 | 6.4% | 216.6% (`hashmap_str_iterate_32768`) | 6.9% | 247.3% (`hashmap_str_iterate_32768`) |
| `ahashmap` | 138 | 6.1% | 160.6% (`ahashmap_str_iterate_1`) | 6.3% | 81.7% (`ahashmap_i64_erase_1`) |
| `hashset` | 138 | 7.0% | 94.5% (`hashset_i64_insert_16`) | 6.2% | 94.7% (`hashset_str_erase_1`) |
| `rbmap` | 132 | 4.1% | 46.2% (`rbmap_ptr_erase_0`) | 3.9% | 80.0% (`rbmap_ptr_iterate_1`) |
| `rbset` | 132 | 4.5% | 58.1% (`rbset_i64_miss_1`) | 3.6% | 78.4% (`rbset_i64_hit_1`) |
| `list` | 27 | 3.8% | 246.4% (`list_i64_iterate_32768`) | 2.9% | 242.6% (`list_i64_iterate_32768`) |
| `vector` | 40 | 5.4% | 219.6% (`vector_str_copy_0`) | 6.0% | 69.1% (`vector_str_iterate_16`) |
| `localvector` | 40 | 7.3% | 69.4% (`localvector_str_iterate_1048576`) | 5.3% | 28.3% (`localvector_i64_push_4096`) |
| `string` | 2 | 3.1% | 3.6% | 3.5% | 4.6% |
| `hash` | 6 | 2.8% | 9.4% (`hash_bytes_65536`) | 0.8% | 2.4% (`hash_bytes_32`) |
| third-party controls | 256 | 6.7% | 57.3% (`ctl_unordered_dense_str_insert_1048576`) | 6.5% | 65.2% (`ctl_boost_flat_str_insert_1048576`) |

All cases: median 5.8% (GCC) and 5.7% (Clang); Godot rows p90 25.7% and
21.7%, controls p90 14.5% and 29.7%. 34 (GCC) and 39 (Clang) cases are
above 50%, the same kinds on both compilers: `iterate` at 4096 and
32768, which is bimodal between processes, and `erase` and `copy` at
small sizes.

**Layout sentinel at the default load.** A same-source compare
(`micro --prev HEAD`, the candidate the same source in its own build
directory) against these floors read 9 of 1049 cases as REGRESSION
(`list_i64_copy` at 16, 256 and 4096, `rbmap`/`rbset` `churn`, two
`ahashmap_i64` cases) and the sentinel fired with 2 of 256 control rows
moved. The regressions cluster by case at several sizes, which points at
layout between separately built binaries rather than random noise. So one
moved control row is not yet evidence of a layout run: until the false
alarm rate is measured over more same-source runs, read a sentinel with a
few moved rows as "same-source level" and look at which rows moved.

# Layout floors (MSVC)

Phase 3.1 (BENCH-12): the code-layout noise of every suite row and micro
case, measured with three layout twins under the rule in the
[protocol](/tooling/benchmark-protocol.md) ("Layout-noise floor"). Each
twin is the control source plus `FORK_LAYOUT_PAD=K` (engine) or
`FORK_LAYOUT_PAD_MICRO=K` (micro), a never-called 16*K-byte pad linked
first in `.text`. A twin's layout floor is its A/A floor against the
control; `floors.json` keeps the max over the three twins as
`layout|<workload>|<case>|<metric>|<build>|msvc` with `floor`, `bias` and
`variants: [1, 2, 3]` (1975 keys: 910 engine rows, 1065 micro cases). The
A/A floors above are unchanged. `compare` and `micro` judge every row
against the effective floor, max(A/A floor, layout floor).

**Twins and map checks** (template_release `/MAP` of the twin against the
control: `Memory::realloc_static`, `GDScriptFunction::call`,
`Node::_propagate_enter_tree`, `HashMap<StringName, ...>::_insert_element`,
`CowData<char32_t>::_ref`; the pad only in the twin, at 0x1400126a0):

| Twin | Define | Moved | Delta mod 64 |
| --- | --- | --- | --- |
| K=1 | `FORK_LAYOUT_PAD=1` | 5 of 5 | 16 |
| K=2 | `FORK_LAYOUT_PAD=2` | 5 of 5 | 32 |
| K=3 | `FORK_LAYOUT_PAD=3` | 5 of 5 | 48 |

**Conditions.** Source `62b4bad7c0` (the protocol commit), MSVC toolset
14.51.36231, Visual Studio 18.11.0, BIOS 1.K0, microcode 0x12b, OS build
26100.9711, the power plan and parking of the A/A floors above, Game
Mode on, PC idle, default `--max-load 10`. Engine A/A n = 11 (5 for
gdbench, level, editor_startup), micro n = 11, all on 2026-11-25:

| Series | Load at start | Effective clocks | Clock-flagged rounds |
| --- | --- | --- | --- |
| engine K=1 | 6.6% | 3963-4338 MHz | 9, 10 |
| engine K=2 | 4.4% | 3990-4405 MHz | 0 (cold), 1 |
| engine K=3 | 3.5% | 3695-4160 MHz | 0 (cold) |
| micro K=1 | 4.6% | 3599-4007 MHz | 7, 8 |
| micro K=2 | 3.7% | 3816-4654 MHz | 10 |
| micro K=3 | 2.1% | 3058-3523 MHz | 0 (cold), 1, 2 |

Two engine runs were repeated under the rule "more than a fifth of the
rounds clock-flagged": K=2 twice (7 of 11 rounds, then 5 of 12: Windows
idle maintenance ran `defragsvc` right after it) and K=3 once (8 of 12).
Each flagged run's `--write-floors` merge was undone from a copy of
`floors.json` taken before it
([flagged floor merges](/mistakes/flagged-floor-merge-cannot-be-undone.md)).
Allocation counts were identical between control and every twin; only
the level's `load_allocs` and `fly_allocs` read COUNT-NONDETERMINISTIC, as
in the A/A run.

**Engine rows** (A/A floor, layout floor, layout bias, effective floor):

| Workload | Metric | Build | A/A | Layout | Bias | Effective |
| --- | --- | --- | --- | --- | --- | --- |
| `scene:instance:10000` | `frame_ms_p50` | editor | 3.04% | 3.40% | 2.38% | 3.40% |
| `scene:instance:10000` | `frame_ms_p50` | template_release | 10.80% | 12.07% | 2.98% | 12.07% |
| `scene:instance:10000` | `peak_ws_mb` | editor | 0.51% | 0.72% | 0.17% | 0.72% |
| `scene:instance:10000` | `peak_ws_mb` | template_release | 0.99% | 0.92% | 0.17% | 0.99% |
| `scene:churn:10000` | `frame_ms_p50` | editor | 6.75% | 7.60% | 0.80% | 7.60% |
| `scene:churn:10000` | `frame_ms_p50` | template_release | 9.90% | 6.42% | 1.92% | 9.90% |
| `scene:churn:10000` | `peak_ws_mb` | editor | 0.55% | 0.63% | 0.15% | 0.63% |
| `scene:churn:10000` | `peak_ws_mb` | template_release | 0.40% | 0.54% | 0.10% | 0.54% |
| `scene:reparent:10000` | `frame_ms_p50` | editor | 3.13% | 6.06% | 3.03% | 6.06% |
| `scene:reparent:10000` | `frame_ms_p50` | template_release | 8.93% | 11.11% | 5.56% | 11.11% |
| `scene:reparent:10000` | `peak_ws_mb` | editor | 0.44% | 0.60% | 0.19% | 0.60% |
| `scene:reparent:10000` | `peak_ws_mb` | template_release | 0.41% | 0.65% | 0.11% | 0.65% |
| `scene:script:10000` | `frame_ms_p50` | editor | 1.16% | 6.96% | 2.49% | 6.96% |
| `scene:script:10000` | `frame_ms_p50` | template_release | 1.79% | 10.53% | 8.54% | 10.53% |
| `scene:script:10000` | `peak_ws_mb` | editor | 0.43% | 0.52% | 0.09% | 0.52% |
| `scene:script:10000` | `peak_ws_mb` | template_release | 0.62% | 0.67% | 0.08% | 0.67% |
| `script:nodes` | `frame_ms_p50` | editor | 5.38% | 3.50% | 0.25% | 5.38% |
| `script:nodes` | `frame_ms_p50` | template_release | 5.12% | 6.24% | 1.91% | 6.24% |
| `script:nodes` | `peak_ws_mb` | editor | 0.44% | 0.62% | 0.12% | 0.62% |
| `script:nodes` | `peak_ws_mb` | template_release | 0.71% | 0.56% | 0.15% | 0.71% |
| `script:script` | `frame_ms_p50` | editor | 1.04% | 5.69% | 1.64% | 5.69% |
| `script:script` | `frame_ms_p50` | template_release | 6.94% | 5.55% | 0.89% | 6.94% |
| `script:script` | `peak_ws_mb` | editor | 0.48% | 0.70% | 0.10% | 0.70% |
| `script:script` | `peak_ws_mb` | template_release | 0.56% | 0.91% | 0.20% | 0.91% |
| `script:instance` | `frame_ms_p50` | editor | 7.16% | 8.30% | 0.16% | 8.30% |
| `script:instance` | `frame_ms_p50` | template_release | 14.82% | 18.79% | 11.14% | 18.79% |
| `script:instance` | `peak_ws_mb` | editor | 1.23% | 1.23% | 0.19% | 1.23% |
| `script:instance` | `peak_ws_mb` | template_release | 1.04% | 1.33% | 0.38% | 1.33% |
| `gdbench` | `peak_ws_mb` | editor | 0.17% | 1.25% | 0.05% | 1.25% |
| `gdbench` | `peak_ws_mb` | template_release | 0.10% | 0.29% | 0.02% | 0.29% |
| `editor_startup` | `wall_ms` | editor | 6.41% | 6.59% | 0.29% | 6.59% |
| `editor_startup` | `peak_ws_mb` | editor | 1.06% | 0.71% | 0.49% | 1.06% |
| `level` | `main_ms_p50` | editor | 5.60% | 6.87% | 6.51% | 6.87% |
| `level` | `main_ms_p50` | template_release | 0.30% | 10.49% | 7.06% | 10.49% |
| `level` | `render_cpu_ms_p50` | editor | 7.99% | 2.15% | 0.96% | 7.99% |
| `level` | `render_cpu_ms_p50` | template_release | 1.86% | 2.52% | 1.01% | 2.52% |
| `level` | `instance_ms` | editor | 5.14% | 4.73% | 1.92% | 5.14% |
| `level` | `instance_ms` | template_release | 2.08% | 3.02% | 1.82% | 3.02% |
| `level` | `load_ms` | editor | 0.89% | 1.13% | 0.51% | 1.13% |
| `level` | `load_ms` | template_release | 1.35% | 1.76% | 0.48% | 1.76% |
| `level` | `peak_ws_mb` | editor | 0.32% | 0.51% | 0.23% | 0.51% |
| `level` | `peak_ws_mb` | template_release | 0.28% | 0.57% | 0.07% | 0.57% |
| `micro_engine` | `peak_ws_mb` | editor | 0.20% | 0.20% | 0.05% | 0.20% |
| `micro_engine` | `peak_ws_mb` | template_release | 0.26% | 0.19% | 0.05% | 0.26% |

**Per-case rows** (medians over the cases; "above" counts cases whose
layout floor exceeds their A/A floor):

| Family | Build | Cases | A/A median | Layout median (max) | Bias median | Effective median | Above |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `gdbench` `time_ms` | editor | 135 | 3.76% | 7.77% (75.4%) | 2.49% | 8.08% | 119 |
| `gdbench` `time_ms` | template_release | 135 | 3.08% | 6.93% (52.0%) | 3.47% | 7.50% | 115 |
| `micro_engine` `ns_per_op` | editor | 298 | 7.45% | 11.99% (1129%) | 1.73% | 13.11% | 245 |
| `micro_engine` `ns_per_op` | template_release | 298 | 6.69% | 13.51% (661%) | 1.59% | 13.95% | 257 |
| micro `hashmap` (tiny maps included) | standalone | 146 | 7.38% | 9.04% (58.2%) | 1.07% | 11.34% | 85 |
| micro `ahashmap` | standalone | 138 | 9.17% | 11.62% (79.9%) | 1.70% | 13.84% | 97 |
| micro `hashset` (tiny sets included) | standalone | 146 | 8.98% | 13.16% (166.7%) | 1.74% | 15.45% | 98 |
| micro `rbmap` | standalone | 132 | 6.81% | 9.44% (108.9%) | 1.59% | 10.05% | 88 |
| micro `rbset` | standalone | 132 | 6.69% | 9.53% (118.6%) | 1.82% | 11.35% | 90 |
| micro `list` | standalone | 27 | 7.77% | 6.83% (56.8%) | 0.61% | 8.16% | 13 |
| micro `vector` | standalone | 40 | 6.72% | 9.86% (320.1%) | 0.66% | 10.07% | 27 |
| micro `localvector` | standalone | 40 | 7.52% | 8.23% (219.5%) | 0.78% | 10.29% | 21 |
| micro `string` | standalone | 2 | 5.75% | 7.05% (8.6%) | 0.75% | 7.05% | 2 |
| micro `hash` | standalone | 6 | 6.36% | 5.66% (7.2%) | 0.31% | 6.78% | 3 |
| micro third-party controls | standalone | 256 | 6.99% | 9.66% (96.9%) | 1.59% | 10.77% | 183 |

What it shows:

- **Layout is a one-sided offset where A/A was small.** `scene:script`
  (1.2-1.8% A/A, 7.0-10.5% layout, bias up to 8.5%), `script:script`
  editor (1.0% to 5.7%), the level's `main_ms_p50` template_release (0.3%
  to 10.5%, bias 7.1%) and `script:instance` template_release (bias 11.1%)
  move with the pad, as `script:script` template_release did between the
  Phase 2 A/A builds (6.9%). Same-source builds that differ only in code
  placement disagree by that much in every round.
- **Memory barely moves**: every `peak_ws_mb` layout floor is below 1.4%;
  gdbench editor goes from 0.17% to 1.25%.
- **Per-case rows double**: gdbench case medians go from 3-4% to 7-8%,
  micro_engine from 7% to 13-14%; most cases have a layout floor above
  their A/A floor. Micro and gdbench cases stay informative, never
  deciding (Pitfall 2).

**Validation** (no new runs; `devtools/out/bench/p31-layout-validation.txt`):
the four Phase 3 MSVC series (`hash-tkh`, `hash-small8`, `alloc02-alloc`,
`alloc02-pool`, 910 rows each) have 576 rows whose previous-vs-control
difference exceeded the A/A floor; 505 of them (88%) are within the new
effective floor, and every row has a layout floor. Per series: 140 and
119, 131 and 113, 142 and 129, 163 and 144. So most of Phase 3's
"previous moved beyond noise" was layout; 71 rows remain beyond both
floors, which the previous build's different source can explain. Not a
gate: Phase 3 decisions are not re-judged.

**editor_startup peak at two levels: explained.** Cause: the editor doc
cache (`editor_doc_cache-4.8.res` in the user cache directory) is named by
the Godot version only and holds one binary's hash. With one cache
directory shared by all three binaries, a binary that ran right after one
of another commit found the hash changed and regenerated the docs
(`[EditorHelp] Generate Documentation (Run 2)` in its benchmark JSON):
728-755 MB `peak_ws_mb` and 1740-1836 ms `wall_ms` instead of 683-694 MB
and about 1645 ms. The control never followed the previous build in the
alternating order, so it never regenerated. Fix (03.1-01): every binary
gets its own cache directory (`LOCALAPPDATA` on Windows, `XDG_CACHE_HOME`
on Linux), warmed by the cold round, and a measured sample that holds the
Run 2 key fails as `doc cache regenerated`
([protocol](/tooling/benchmark-protocol.md), "Editor cache").
Confirmation (purge-sweep series S0, 2026-11-26, previous `02ed552e67`
against candidate and control from `62b4bad7c0`, n = 5): no sample failed
and no benchmark JSON holds the Run 2 key (every one has Run 1); each
binary's peak stays within the A/A floor (1.06%) of its own median:
previous 685.8 MB (683.9-689.5, 0.54% at most), control 684.1 MB
(683.3-688.9, 0.71%), candidate 681.8 MB (681.4-681.8, 0.05%). `wall_ms`:
previous 1641-1645 ms, control 1640-1643 ms, candidate (mimalloc)
1434-1436 ms. One level per binary; the first S0 run read the same
(previous 683.7 MB, control 685.4 MB, candidate 681.8 MB, all within 0.49%).

# Phase 3.1 outcome

- **BENCH-12 met on MSVC.** 1975 `layout|...|msvc` keys (910 engine rows,
  1065 micro cases) from the twins K = 1-3; 505 of the 576 Phase 3 rows
  beyond their A/A floor are within the effective floor. The two-level
  editor_startup peak was the shared doc cache, fixed by a cache per
  binary (peaks within 1.06% of each binary's median).
- **BENCH-13 dropped** by the user's decision of 2026-12-02: MSVC decides,
  with no Linux series and no Linux floors or layout floors. The 34 Linux
  peak floors of the small workloads stay `NO-FLOOR`.

# Bullets floors (Phase 3.3, MSVC)

The bullet hell (`bullets`, windowed on Vulkan) got its floors on
2026-12-03 (10:13-10:18 UTC, PC idle), before the Phase 3.3 series, from
source `259e8050e2`: template_release only, MSVC 14.51.36231, n = 5,
`bench.py aa --skip-build --workloads bullets --builds template_release --write-floors`
and the same with `--layout K` for K = 1, 2, 3. The `FLOOR` lines of
`devtools/out/bench/p33-bullets-aa.log` and `p33-bullets-layout{1,2,3}.log`:

| Run | `frame_ms_p50` | `peak_ws_mb` | Clocks (MHz) |
| --- | --- | --- | --- |
| A/A | 0.92% | 0.43% | 4245-4577 |
| layout twin 1 | 1.99% (bias 0.80%) | 0.20% (bias 0.01%) | 4274-4385 |
| layout twin 2 | 1.73% (bias 0.02%) | 0.45% (bias 0.18%) | 4216-4372 |
| layout twin 3 | 1.08% (bias 0.06%) | 0.31% (bias 0.03%) | 4210-4363 |

Stored in `floors.json` (`bullets||<metric>|template_release|msvc` and
`layout|bullets||<metric>|template_release|msvc`, variants [1, 2, 3]):

| Metric | A/A | Layout | Bias | Effective |
| --- | --- | --- | --- | --- |
| `frame_ms_p50` | 0.92% | 1.99% | 0.80% | 1.99% |
| `peak_ws_mb` | 0.43% | 0.45% | 0.18% | 0.45% |

No `FLOOR` line read INCOMPLETE and none was repeated. Allocation counts
were identical on both sides of every run. The editor build has no
bullets floor (its rows read `NO-FLOOR`; the allocator rule judges
template_release only). `scene:instance:100000` and `scene:churn:100000`
have no floors by rule (D-05 of Phase 3.3): they are information only,
kept for the fork-against-official check.

# Allocation counts in the A/A run

| Workload | Counts | A/A |
| --- | --- | --- |
| `scene:*` (4), `script:*` (3) | `allocs`, `reallocs` | identical on both builds |
| `gdbench` | `allocs`, `reallocs` per case (270) | identical on both builds |
| `micro_engine` | `allocs` per case (298) | identical on both builds |
| `level` | `load_allocs`, `fly_allocs` | COUNT-NONDETERMINISTIC: load within 30 of 1.09-1.12M, fly within 8 of 0.69M |
| `level` | `fly_reallocs` | identical |
| `editor_startup` | none | |

Counts that vary between same-source runs are reported, never judged
(D-06).
