---
type: Finding
title: mimalloc under Memory:: (ALLOC-01 candidate)
description: mimalloc 3.7.0, vendored and compiled from one guarded C file, called directly by Memory::alloc_static, realloc_static, free_static and the aligned functions when FORK_BACKEND_ALLOCATOR is 1; nothing is overridden, the DEBUG_ENABLED accounting and the allocation counters are unchanged, and the mismatch audit passed before any measurement. On MSVC (ALLOC-02) it is 23% faster on script:script template_release but fails on hash-lookup and peak-memory regressions; GCC and Clang follow. Phase 3 final: rejected; code kept, off by default, revised in Phase 3.1. Phase 3.1 purge-delay sweep: only immediate purge (purge_delay 0) brings the gdbench peak back to the control's (-0.5%, -0.8%) and keeps the 23.7% script:script gain; CHOSEN for value 2, built as FORK_BACKEND_ALLOCATOR=2 (value 1 plus mi_option_set(mi_option_purge_delay, 0) at static initialization) with its rules frozen before measuring. Phase 3.1 MSVC (alloc2, purge delay 0): engine FAIL (30 REGRESSION rows), rejected on MSVC; lookup rows and ctl_* inserts explained. Phase 3.3: value 1 re-judged under the revised rule (stated before measuring). Phase 3.3 MSVC (value 1, revised rule): PASS, script:script template_release -24.88%, largest judged peak +4.51% under the +15% cap; ctl_* rows 8 layout and 1 not reproduced, D-09 not needed; 03.3-07 makes value 1 the default. Decision (Phase 3.3): accepted; FORK_BACKEND_ALLOCATOR defaults to 1 on Windows (MSVC ABI) and Linux, 0 elsewhere; values 2 and 3 deleted (code last at 259e8050e2); D015. Phase 3.3 extension: mimalloc 2.5.5 vendored as value 2 and judged against the C runtime together with 3.7.0 under a rule frozen before measuring (option A tie-break, Bonferroni on the target); Linux decided on CachyOS GCC for this trial only. Results (Phase 3.3 extension): MSVC both pass (script:script alloc1 -24.72%, mi2 -25.30%, 11/11), tie-break A keeps 3.7.0 (mi2's largest judged peak bullets +5.50% against +4.57%; mi2 lower on 6 of 9 judged peak rows), the rule reads windows=1; GCC neither passes (3.7.0 slower on scene:churn:10000 +11.97%, 2.5.5 over the +15% cap on six small rows, +17.50% to +19.45%), the rule reads linux=0; GCC map check FAIL, A/A-only floors. Decision (Phase 3.3 extension): by user decisions after the results, against the frozen rule (which gave Windows 1 and Linux 0), FORK_BACKEND_ALLOCATOR defaults to 2, mimalloc 2.5.5 (moved into thirdparty/mimalloc), on Windows (MSVC ABI) and Linux, 0 elsewhere, arena eager commit off on Linux; 3.7.0 deleted (code last at a7f1062b6c); D016.
tags: [core, memory, allocator, mimalloc, phase-3]
status: stable
generated: { by: claude_code/claude-opus-5-5, at: 2026-11-21T00:00:00Z }
sources:
  - id: readme
    resource: ../../thirdparty/README.md
    title: mimalloc section (version, commit, license, files)
  - id: wrapper
    resource: ../../core/os/fork_mimalloc.c
    title: The guarded translation unit and its pinned switches
  - id: memory
    resource: ../../core/os/memory.cpp
    title: The _fork_sys_* helpers
  - id: switch
    resource: ../../core/templates/fork_backends.h
    title: FORK_BACKEND_ALLOCATOR (default 2, mimalloc 2.5.5, on Windows, MSVC ABI, and Linux since the Phase 3.3 extension)
  - id: upstream
    resource: https://github.com/microsoft/mimalloc/tree/v3.7.0
    title: mimalloc v3.7.0 (tag commit 1ed67b5156a763441d2ec3c20221a7b3cd866129), the Phase 3.3 default, deleted after the 2.5.5 trial
  - id: upstream-2
    resource: https://github.com/microsoft/mimalloc/tree/v2.5.5
    title: mimalloc v2.5.5 (commit 20b6189728baa066d555ab39982275c861b27994), the default since the Phase 3.3 extension
---

# What it is

- **Version:** mimalloc v3.7.0, commit `1ed67b5156a763441d2ec3c20221a7b3cd866129`
  (the `^{}` of the annotated tag), MIT, in `thirdparty/mimalloc/` (only
  `include/`, `src/` and `LICENSE`; no local patch).
- **Why v3, not v2:** the project recommends v3 and calls v2 "stable, legacy";
  v3 still has the single-file build (`src/static.c`). v2.5.3 shipped the same
  fixes the same day and is the fallback, after v3.6.1.
- **Direct calls, no override (D-01):** with `FORK_BACKEND_ALLOCATOR=1`
  (`core/templates/fork_backends.h`, default 0), `core/os/memory.cpp` calls
  `mi_malloc`, `mi_calloc`, `mi_realloc` and `mi_free` in four `_fork_sys_*`
  helpers. `malloc`, `free`, `operator new` and `operator delete` stay the C
  runtime's; `fork_mimalloc.c` refuses `MI_MALLOC_OVERRIDE`. Aligned
  allocations keep Godot's own offset header on top of `mi_malloc`, so
  `realloc_aligned_static` and its `p_prev_bytes` copy are unchanged.
- **The wrapper and why:** `core/os/fork_mimalloc.c` includes `src/static.c`
  only when the macro is 1 and is empty otherwise, so the control binary links
  no mimalloc code. Once linked, mimalloc's Windows TLS callbacks run on every
  thread attach and detach, which would change the control. SCons compiles the
  file unconditionally (`core/SCsub`, its own `env_mimalloc` with the include
  path), so the default can later change in the header alone.
- **Pinned switches (Pitfall 2):** without `NDEBUG`, which every `dev_build`
  lacks, mimalloc compiles `MI_DEBUG 2`, statistics and guarded sampling. The
  wrapper pins `MI_DEBUG`, `MI_SECURE`, `MI_STATS`, `MI_PROFILE` and
  `MI_GUARDED` to 0 unless a `-Defines` value sets them, so dev and production
  builds get the same allocator. The audit variant sets `MI_DEBUG=1`.
- **0-byte realloc (Pitfall 1):** `mi_realloc(p, 0)` returns a live zero-size
  block, while the C runtime frees and returns `nullptr`, which
  `realloc_static` relies on in release. `_fork_sys_realloc` frees and returns
  `nullptr` for 0; `[Fork][Memory]` pins it (`tests/fork/test_fork_memory.cpp`).
- **Accounting unchanged (D-03):** the prepad header, `get_mem_usage()`, the
  maximum-usage tracking, the `FORK_ALLOC_COUNTERS` calls and the
  `GodotProfileAlloc`/`Free` calls are byte for byte upstream's, so allocation
  counts mean the same on both sides of a compare.
- **Purge delay and transparent huge pages (Pitfall 8):** left at mimalloc's
  defaults (`purge_delay` 1000 ms in v3; `allow_thp` full on Linux). Peak
  memory is judged on `peak_ws_mb`; if it regresses, a tuned option is a second
  candidate value of the same macro, not a hidden setting.
- **Safety:** the [mismatch audit](/project/allocator-audit.md) found no block
  crossing the `Memory::` boundary to another allocator; with `MI_DEBUG=1` the
  full unit tests and the smoke test pass in production, template_release and
  dev builds. It found and fixed a double free and an uninitialized read
  that are bugs under any allocator (the emoji and bracket stacks in
  `modules/text_server_adv/script_iterator.cpp`).

# Results (MSVC)

ALLOC-02 on 2026-11-22, value 1 against the same-source control, every
suite workload on editor and template_release, then the micro tier
(conditions and every row in [alloc-vs-pool](/project/alloc-vs-pool.md)).

- **Target** `script:script@template_release`: 2.315 to 1.772 ms, -23.1%,
  11 of 11 rounds faster, ACCEPT (floor 6.94%). Editor -12.1%.
  `scene:instance:10000` template_release -38.5% and level `load_ms`
  -12.8% (regression rule only on those rows).
- **Verdict: FAIL**, 47 REGRESSION rows. 30 are time rows on hash lookups
  that allocate nothing in their timed loop (`hashmap_sname_miss`,
  `dict_*_hit` and `_miss`, `sname_from_string`, +2.8 to +28.8%, mostly
  editor) and three gdbench cases (`gdbench_dictionary` string iterate and
  lookup on editor +26.6%/+18.1%, `signal.benchmark_emission_params_10`
  +16.0%). The other 17 are `peak_ws_mb`: gdbench +71.6%/+55.5%, the level
  +2.7-2.9%, scene and script workloads +1.2 to +4.9%. Freed memory that
  mimalloc keeps for its purge delay is the likely share of the gdbench
  peak (Pitfall 8).
- **Counts** identical to the control on every deterministic workload
  (D-03 holds); the level's nondeterministic counts overlap the control's.
- **Both series** (with the pool): target -23.9%, also FAIL (62 rows).
- **Micro:** tiny HashMap builds 46-47% faster, tiny-map bytes unchanged;
  third-party `ctl_*_insert` rows, which allocate through the C runtime
  and not through mimalloc, read slower (+7.9 to +161%) and 16 of 256
  control rows moved. Not explained yet.
- **Step 5 not taken:** the purge-delay value 2 is for a failure through
  peak memory alone; this one also fails on time rows.

Not in the provisional MSVC baseline (empty).

# Results (GCC, Clang)

Not measured (user decision 2026-11-23): acceptance needs every compiler,
so an MSVC rejection is final.

# Decision (final)

**Rejected**, tier: FAIL (engine) in ALLOC-02: ACCEPT on its target, 47 REGRESSION rows (hash lookups, gdbench, peak memory).

Rejected on MSVC (Phase 3); code kept, off by default, revised in Phase 3.1 (ALLOC-03, HASH-08, HASH-09).

# Phase 3.1: purge-delay sweep (rule stated before running)

ALLOC-03 asks whether a shorter purge delay brings value 1's gdbench peak
back to the control's without losing its time gain. The sweep tests that
premise before value 2 is built: freed memory that mimalloc holds for its
purge delay is only the likely cause; fragmentation or realloc growth
would raise the peak too, and no delay fixes those.

- **Binary:** the value-1 build `bench.alloc` (`FORK_BACKEND_ALLOCATOR=1`),
  rebuilt from the Phase 3.1 tree; no new code.
- **Settings** (mimalloc 3.7.0 `src/util/options.c`: `purge_delay` 1000 ms,
  `arena_purge_mult` 4; the arena delay is their product, 0 purges at once):

  | Setting | Environment | Arena purge delay |
  | --- | --- | --- |
  | S0 | none (default) | 4000 ms |
  | S1 | `MIMALLOC_PURGE_DELAY=100` | 400 ms |
  | S2 | `MIMALLOC_PURGE_DELAY=10` | 40 ms |
  | S3 | `MIMALLOC_PURGE_DELAY=0` | 0 (immediate) |
  | S4 | `MIMALLOC_ARENA_PURGE_MULT=1` | 1000 ms |

- **Command per setting** (S0 adds `editor_startup` to `--workloads`):

  ```
  python devtools/bench/bench.py compare --skip-build --name alloc --defines "FORK_BACKEND_ALLOCATOR=1" \
      --prev 02ed552e67 --target script:script --workloads gdbench,script:script \
      --out devtools/out/bench/p31-sweep-S<i>
  ```

  The variable is set inline on that one command (`VAR=value python ...`),
  never exported, so no other series runs with it. The control and the
  previous build link no mimalloc and ignore it.
- **Proof the setting reaches the process:** before S1 to S4, the alloc
  `template_release` console binary runs once with `MIMALLOC_VERBOSE=1` and
  the setting inline, and must print the option at its value. mimalloc
  ignores `MIMALLOC_*` in an elevated process; if the value does not print,
  the sweep stops.
- **Rule, frozen now.** A setting qualifies when both gdbench `peak_ws_mb`
  rows (editor, template_release) read neither `REGRESSION` nor an unjudged
  token, and `script:script` `frame_ms_p50` template_release reads
  `ACCEPT`, all against the effective floor (A/A and layout,
  [benchmark protocol](/tooling/benchmark-protocol.md)). **CHOSEN** is the
  qualifying setting with the largest arena delay (order S4, S1, S2, S3);
  it becomes value 2 (value 1 plus that setting, compiled in with
  `mi_option_set`). If none qualifies: **NONE**, ALLOC-03 is rejected with
  the sweep numbers and no value 2 is built. S0 is the reference (the
  Phase 3 failure) and cannot be chosen.
- **A diagnostic, not a verdict:** value 2 is measured in its own series
  with its own frozen rules (03.1-05).

# Phase 3.1: purge-delay sweep (results)

Run 2026-11-26 on an idle PC under the rule above: `bench.alloc` from
`62b4bad7c0`, PREV `02ed552e67`, effective floors (A/A and layout), each
variable inline on its one command. `MIMALLOC_VERBOSE=1` printed
`purge_delay` 100, 10 and 0 for S1 to S3 and `arena_purge_mult` 1 for S4.
Candidate against the same-source control (n = 5 for gdbench, 11 for
`script:script`):

| Setting | Arena delay | gdbench peak editor | gdbench peak template_release | `script:script` template_release | Result |
| --- | --- | --- | --- | --- | --- |
| S0 default | 4000 ms | 581.5 MB, +71.62% REGRESSION | 497.1 MB, +55.46% REGRESSION | -23.50% ACCEPT | reference |
| S1 `MIMALLOC_PURGE_DELAY=100` | 400 ms | +7.37% REGRESSION | +20.73% REGRESSION | -24.33% ACCEPT | fails |
| S2 `MIMALLOC_PURGE_DELAY=10` | 40 ms | +6.95% REGRESSION | +6.26% REGRESSION | -23.54% ACCEPT | fails |
| S3 `MIMALLOC_PURGE_DELAY=0` | 0 | 337.0 MB, -0.53% WITHIN-NOISE | 317.0 MB, -0.84% WITHIN-NOISE | -23.65% ACCEPT | qualifies |
| S4 `MIMALLOC_ARENA_PURGE_MULT=1` | 1000 ms | +62.90% REGRESSION | +20.54% REGRESSION | -23.60% ACCEPT | fails |

Floors: gdbench peak 1.25% (editor) and 0.29% (template_release),
`script:script` template_release 6.94%. The control read 338.8 MB and
319.7 MB.

**CHOSEN: S3, `purge_delay=0`, `arena_purge_mult=4`** (immediate purge),
the only qualifying setting. Value 2 is value 1 plus
`mi_option_set(mi_option_purge_delay, 0)`, measured in its own series
(03.1-05).

What it shows:

- **The premise holds.** Freed memory held for the purge delay is the
  whole gdbench peak excess: with immediate purge the peak is at or below
  the control's, and every non-zero delay leaves an excess. The excess
  shrinks with the delay but not in proportion: 400 ms keeps +20.7% on
  template_release, 40 ms still +6%. gdbench frees and reallocates within
  milliseconds, so any delay keeps a working set's worth of pages.
- **The time gain does not depend on the delay.** `script:script`
  template_release is -23.5% to -24.3% at every setting, as in Phase 3
  (-23.12%); editor -18.85% with S3.
- **S1's editor peak moved between runs** (+23.04%, then +7.37%), the only
  reading that changed by more than 0.2 points between a run and its
  repeat; every token stayed the same.

Every series was clock-flagged on more than a fifth of its rounds and was
repeated once (flagged rounds of 12, first run then repeat: S0 5 and 5, S1
12 and 9, S2 7 and 6, S3 8 and 9, S4 9 and 9). The flag is the workload-mix
split recorded in
[flagged floor merges](/mistakes/flagged-floor-merge-cannot-be-undone.md):
rounds 0-5 run gdbench at about 3.4-3.7 GHz and rounds 6-11 only
`script:script` at about 4.1-4.3 GHz, so one median over both groups flags
one group or both. The repeat gave the same token on every row of the rule,
so the result does not depend on the flag. The rows above are the repeats.

# Phase 3.1: value 2 (ALLOC-03)

- **Code:** `FORK_BACKEND_ALLOCATOR=2` is value 1 (direct mimalloc calls
  from `core/os/memory.cpp`, nothing overridden) plus one namespace-scope
  static initializer in `core/os/memory.cpp` that calls
  `mi_option_set(mi_option_purge_delay, 0)`. `mi_option_set`, not
  `mi_option_set_default`: an explicitly set option is marked initialized,
  and mimalloc's environment scan skips initialized options, so
  `MIMALLOC_PURGE_DELAY` cannot change a shipped build. `arena_purge_mult`
  stays at its default 4; the arena delay is the product, 0. No change to
  `thirdparty/mimalloc`.
- **Early allocations:** C++ static initializers of other translation units
  can allocate through `Memory::` before this one runs; their frees are
  purged with the default delay. That touches only the first allocations
  of the process.
- **Pin:** `[Fork][Backends] Allocator scope` checks with 2 that a C
  runtime `malloc` block is outside mimalloc's heap (as with 1) and that
  `mi_option_get(mi_option_purge_delay) == 0`.

# Rules stated before measuring (Phase 3.1, MSVC)

Written before the first value-2 series (03.1-05) and not changed after it
starts. Candidate `alloc2`: `FORK_BACKEND_ALLOCATOR=2`. The control is the
plain `bench` variant of the same source (every macro 0), the previous side
`02ed552e67`. Rows are judged against the effective floor, the larger of
the A/A and layout floors in `devtools/bench/floors.json`
([benchmark protocol](/tooling/benchmark-protocol.md), "Layout-noise
floor").

**Engine series:**

```
python devtools/bench/bench.py compare --skip-build --name alloc2 --defines "FORK_BACKEND_ALLOCATOR=2"     --prev 02ed552e67 --target script:script,scene:instance:10000 --workloads all     --out devtools/out/bench/p31-alloc2
python devtools/bench/bench.py verdict --series devtools/out/bench/p31-alloc2     --rows script:script@template_release
```

| Row | A/A floor | Layout floor | Effective floor | Phase 3 (value 1) |
| --- | --- | --- | --- | --- |
| `script:script` `frame_ms_p50` template_release (target) | 6.94% | 5.55% | 6.94% | -23.1% |
| `scene:instance:10000` `frame_ms_p50` template_release | 10.80% | 12.07% | 12.07% | -38.5% |
| level `load_ms` template_release | 1.35% | 1.76% | 1.76% | -12.8% |
| gdbench `peak_ws_mb` editor | 0.17% | 1.25% | 1.25% | +71.6% |
| gdbench `peak_ws_mb` template_release | 0.10% | 0.29% | 0.29% | +55.5% |

- **Pass, all of:**
  - `verdict` prints PASS: the target reads ACCEPT and no row of the
    series reads REGRESSION (time and `peak_ws_mb`, every workload, editor
    and template_release, both gdbench peaks included) or an unjudged
    token.
  - In the series' `summary.csv`, `scene:instance:10000` `frame_ms_p50`
    template_release reads ACCEPT, and level `load_ms` template_release has
    a median difference below -1.76% (the Phase 3 wins of -23%, -38% and
    -13% kept beyond noise).
  - Allocation counts identical to the control on every deterministic
    workload: `Memory::` calls do not change, so any difference is a bug to
    fix, not a result.
- **Micro, information only:**
  `python devtools/bench/bench.py micro --name alloc2 --defines "FORK_BACKEND_ALLOCATOR=2" --prev 02ed552e67 --out devtools/out/bench/p31-micro-alloc2`.
- **Repeat:** a series that refuses, or that has more than a fifth of its
  rounds clock-flagged, is repeated once; the repeat is the reading.
- **Outcomes:** PASS or FAIL (engine), provisional until Linux. No default
  changes in `fork_backends.h`.
- **Linux (CachyOS session):** target
  `scene:instance:10000@template_release` on GCC and on Clang.
- **Reading the explanations (03.1-05):** a lookup row or a `ctl_*` row is
  "layout" when its |median difference| is within the row's effective
  floor and "real" otherwise. The `ctl_*` controls-first diagnostic decides
  the C runtime heap hypothesis (third-party `ctl_*_insert` rows, which
  allocate through the C runtime, slower because mimalloc changed the C
  runtime heap's state, not their code).

# Results (Phase 3.1, MSVC)

**Engine** (`devtools/out/bench/p31-alloc2`, the frozen command): `verdict`
prints

```
FAIL devtools\out\bench\p31-alloc2: REGRESSION in gdbench/array.benchmark_packed_float32_array time_ms template_release, gdbench/array.benchmark_typed_float_array time_ms template_release, gdbench/array.benchmark_typed_vector3_array time_ms template_release, gdbench/array.benchmark_untyped_float_array time_ms template_release, gdbench/array.benchmark_untyped_int_array time_ms template_release, gdbench/array.benchmark_untyped_vector2_array time_ms template_release, gdbench/gdbench_dictionary.benchmark_insert_int_100k time_ms editor, level load_ms editor, level peak_ws_mb editor, level load_ms template_release, level peak_ws_mb template_release, micro_engine/ahashmap_sname_copy_32768 ns_per_op editor, micro_engine/ahashmap_sname_copy_32768 ns_per_op template_release, micro_engine/ahashmap_sname_copy_4096 ns_per_op editor, micro_engine/ahashmap_sname_insert_32768 ns_per_op editor, micro_engine/ahashmap_sname_insert_32768 ns_per_op template_release, micro_engine/ahashmap_sname_insert_4096 ns_per_op editor, micro_engine/dict_i64_hit_32768 ns_per_op template_release, micro_engine/dict_sname_hit_32768 ns_per_op editor, micro_engine/hashmap_variant_hit_32768 ns_per_op template_release, scene:churn:10000 peak_ws_mb editor, scene:churn:10000 peak_ws_mb template_release, scene:instance:10000 peak_ws_mb editor, scene:instance:10000 peak_ws_mb template_release, scene:reparent:10000 peak_ws_mb editor, scene:reparent:10000 peak_ws_mb template_release, scene:script:10000 peak_ws_mb editor, scene:script:10000 peak_ws_mb template_release, script:nodes peak_ws_mb editor, script:nodes peak_ws_mb template_release
```

No row is unjudged.

| Row | Control to candidate | Wins | Effective floor | Token | Rule needs | Phase 3 (value 1) |
| --- | --- | --- | --- | --- | --- | --- |
| `script:script` `frame_ms_p50` template_release (target) | 2.374 to 1.820 ms, -23.62% | 11/11 | 6.94% | ACCEPT | ACCEPT | -23.1% |
| `scene:instance:10000` `frame_ms_p50` template_release | 7.918 to 7.053 ms, -10.92% | 11/11 | 12.07% | WITHIN-NOISE | ACCEPT: **not met** | -38.5% |
| level `load_ms` template_release | 505.9 to 514.3 ms, +1.85% | 0/5 | 1.76% | REGRESSION | below -1.76%: **not met** | -12.8% |
| gdbench `peak_ws_mb` editor | 339.0 to 337.0 MB, -0.58% | 5/5 | 1.25% | WITHIN-NOISE | no REGRESSION: met | +71.6% |
| gdbench `peak_ws_mb` template_release | 319.8 to 317.1 MB, -0.80% | 5/5 | 0.29% | WITHIN-NOISE | no REGRESSION: met | +55.5% |

For information: `script:script` editor -19.25% (ACCEPT),
`scene:instance:10000` editor -0.92%, `editor_startup` `wall_ms` -12.11%
(5/5, floor 6.59%, WITHIN-NOISE by the regression rule) and its peak
-0.89%.

REGRESSION rows (30: 18 time, 12 `peak_ws_mb`; every one 0 or 1 wins):

- **Time (18):** six gdbench `array.*` rows on template_release
  (`packed_float32_array` +14.94%, `typed_float_array` +12.88%,
  `untyped_int_array` +9.21%, `untyped_float_array` +7.76%,
  `typed_vector3_array` +7.47%, `untyped_vector2_array` +7.46%; floors 6.55
  to 8.88%); `gdbench_dictionary.benchmark_insert_int_100k` editor +6.14%
  (4.95%); level `load_ms` editor +1.52% (1.13%) and template_release
  +1.85% (1.76%); micro_engine `ahashmap_sname_copy_4096` editor +49.71%,
  `_copy_32768` +38.70% editor and +37.95% template_release,
  `ahashmap_sname_insert_32768` +27.16% editor and +31.17%
  template_release, `_insert_4096` editor +19.75%, and three 32768-element
  hits (`dict_i64_hit` template_release +6.37%, `dict_sname_hit` editor
  +7.64%, `hashmap_variant_hit` template_release +7.58%), floors 6.21 to
  22.06%.
- **`peak_ws_mb` (12):** `scene:churn`, `scene:instance`,
  `scene:reparent`, `scene:script` (all `:10000`) +1.73 to +3.35% on both
  builds, `script:nodes` +0.77% editor and +1.56% template_release, level
  +0.93% editor and +0.76% template_release (floors 0.51 to 0.99%).

The previous build reads within ±2.6% of the control on every one of these
rows, far less than the candidate's differences on the time rows and within
±0.3% on the peak rows, so they are not the layout move the previous build
shows. Immediate purge brought the gdbench peak back to the control's and
kept the `script:script` gain, as the sweep found; it lost most of the
`scene:instance:10000` gain and all of the level load gain, and the rows
that grow a heap in the timed region (AHashMap inserts and copies, gdbench
array fills, level load) now pay for returning memory to the OS and
committing it again.

**Counts:** identical to the control: 1166 rows NO-INCREASE, no
ALLOC-INCREASE; the four level rows are COUNT-NONDETERMINISTIC with ranges
overlapping the control's (template_release `fly_allocs` 695,581-695,585
against 695,581-695,584), as in the A/A run. The rule holds.

**Micro, information only** (`devtools/out/bench/p31-micro-alloc2`, the
frozen command): `LAYOUT-SENTINEL: 13 of 256 control rows moved`, so the
Godot rows are not evidence on their own. 46 rows read REGRESSION (37
Godot, 9 `ctl_*`), every Godot one with 0 wins of 11, and they are the rows
that free and allocate blocks of tens to hundreds of KB in the timed loop:
copies of AHashMap, HashSet, Vector and LocalVector at 4096 and 32768
elements (+12% to +905%, `ahashmap_i64_copy_4096` +905%,
`vector_i64_copy_32768` +847%), their inserts and pushes at 4096 to 1M
(+13% to +385%) and the HashSet tiny-map builds (+45% to +116%).
`live_bytes` and `allocs` read NO-INCREASE on every row. Phase 3's value 1
had 11 micro REGRESSION rows and none of these. This is the mechanism the
engine rows show at a smaller scale: with `purge_delay` 0 mimalloc returns
a freed block's pages to the OS at once, so the next allocation of that
size faults them in again.

## Lookup rows of Phase 3 (layout or real)

The 30 time rows of the Phase 3 `alloc` series (value 1,
`devtools/out/bench/alloc02-alloc`) that read REGRESSION, each with its
Phase 3 median difference against today's effective floor for that row
(`floors.json`, max of the A/A and layout floors, the frozen reading rule),
and the same row in the value-2 series `p31-alloc2`:

| Row | Build | Phase 3 diff | Effective floor | Label | p31-alloc2 |
| --- | --- | --- | --- | --- | --- |
| `gdbench/gdbench_dictionary.benchmark_iterate_string_1k` | editor | +26.6% | 3.6% | real | +2.4% WITHIN-NOISE |
| `gdbench/gdbench_dictionary.benchmark_lookup_hit_string_1k` | editor | +18.1% | 9.3% | real | +4.0% WITHIN-NOISE |
| `gdbench/signal.benchmark_emission_params_10` | template_release | +16.0% | 6.0% | real | +2.2% WITHIN-NOISE |
| `micro_engine/ahashmap_sname_miss_16` | editor | +20.1% | 19.1% | real | -12.1% WITHIN-NOISE |
| `micro_engine/ahashmap_sname_miss_256` | editor | +13.7% | 17.1% | layout | -11.3% WITHIN-NOISE |
| `micro_engine/ahashmap_sname_miss_4096` | template_release | +11.9% | 20.8% | layout | +6.6% WITHIN-NOISE |
| `micro_engine/dict_i64_hit_16` | editor | +8.2% | 18.1% | layout | +6.3% WITHIN-NOISE |
| `micro_engine/dict_i64_hit_256` | editor | +6.1% | 19.2% | layout | +4.7% WITHIN-NOISE |
| `micro_engine/dict_i64_hit_32768` | editor | +6.4% | 9.3% | layout | +8.1% WITHIN-NOISE |
| `micro_engine/dict_i64_miss_4096` | template_release | +8.3% | 19.4% | layout | -13.6% WITHIN-NOISE |
| `micro_engine/dict_sname_hit_16` | editor | +7.8% | 11.9% | layout | +1.5% WITHIN-NOISE |
| `micro_engine/dict_sname_hit_256` | editor | +5.3% | 11.3% | layout | +4.6% WITHIN-NOISE |
| `micro_engine/dict_sname_hit_4096` | editor | +4.0% | 6.7% | layout | +2.3% WITHIN-NOISE |
| `micro_engine/dict_sname_miss_256` | editor | +2.8% | 18.4% | layout | +7.0% WITHIN-NOISE |
| `micro_engine/dict_sname_miss_4096` | template_release | +10.9% | 19.5% | layout | -10.7% WITHIN-NOISE |
| `micro_engine/dict_str_hit_16` | editor | +7.9% | 9.3% | layout | +1.1% WITHIN-NOISE |
| `micro_engine/dict_str_miss_4096` | template_release | +5.1% | 10.4% | layout | -5.8% WITHIN-NOISE |
| `micro_engine/dict_variant_hit_256` | editor | +4.6% | 7.5% | layout | -0.9% WITHIN-NOISE |
| `micro_engine/dict_variant_miss_4096` | template_release | +7.0% | 16.1% | layout | -10.9% WITHIN-NOISE |
| `micro_engine/hashmap_sname_hit_4096` | editor | +28.8% | 25.7% | real | -21.0% WITHIN-NOISE |
| `micro_engine/hashmap_sname_miss_1` | editor | +7.7% | 23.7% | layout | -7.0% WITHIN-NOISE |
| `micro_engine/hashmap_sname_miss_1048576` | editor | +8.8% | 14.8% | layout | -11.5% WITHIN-NOISE |
| `micro_engine/hashmap_sname_miss_16` | editor | +23.9% | 29.8% | layout | -12.6% WITHIN-NOISE |
| `micro_engine/hashmap_sname_miss_256` | editor | +21.7% | 27.9% | layout | -14.3% WITHIN-NOISE |
| `micro_engine/hashmap_sname_miss_32768` | editor | +8.3% | 8.6% | layout | -5.4% WITHIN-NOISE |
| `micro_engine/hashmap_sname_miss_4096` | template_release | +22.0% | 18.7% | real | -19.0% WITHIN-NOISE |
| `micro_engine/hashmap_variant_miss_4096` | editor | +12.8% | 15.0% | layout | -8.0% WITHIN-NOISE |
| `micro_engine/hashmap_variant_miss_4096` | template_release | +11.5% | 25.9% | layout | +12.7% WITHIN-NOISE |
| `micro_engine/sname_from_string_1` | template_release | +20.3% | 58.7% | layout | -0.5% WITHIN-NOISE |
| `micro_engine/sname_from_string_16` | template_release | +9.7% | 16.0% | layout | +1.5% WITHIN-NOISE |

24 rows are **layout** (within today's effective floor). 6 are **real**
(beyond it): the three gdbench rows (`gdbench_dictionary.benchmark_iterate_string_1k`
+26.6% against 3.6%, `benchmark_lookup_hit_string_1k` +18.1% against 9.3%,
`signal.benchmark_emission_params_10` +16.0% against 6.0%) and three
micro_engine rows just beyond their floors (`ahashmap_sname_miss_16`
+20.1% against 19.1%, `hashmap_sname_hit_4096` editor +28.8% against
25.7%, `hashmap_sname_miss_4096` template_release +22.0% against 18.7%).
With value 2 none of the 30 rows reads REGRESSION, the six real ones
included (gdbench +2.2% to +4.0%, the micro_engine three -12% to -21%),
so the Phase 3 lookup slowdowns did not come back with immediate purge;
the series cannot tell whether value 1 would still show them today.

## Third-party `ctl_*` insert rows (controls-first diagnostic)

A local edit of `devtools/bench/micro/containers_bench.cpp` moved the
eight `bench_control` calls before the first Godot case (right after the
key arrays are built), then
`python devtools/bench/bench.py micro --name alloc2 --defines "FORK_BACKEND_ALLOCATOR=2" --prev 02ed552e67 --out devtools/out/bench/p31-micro-ctlfirst`
ran on every side (`LAYOUT-SENTINEL: 12 of 256`), and
`git checkout -- devtools/bench/micro/containers_bench.cpp` reverted the
edit. Every `ctl_*_insert` row that slowed with mimalloc linked (beyond its
effective floor in normal order today or REGRESSION in Phase 3), candidate
against control, effective floor in brackets:

| Row | Normal order, value 2 (`p31-micro-alloc2`) | Controls first, value 2 (`p31-micro-ctlfirst`) | Phase 3, value 1 (`alloc02-micro-alloc`) | Label |
| --- | --- | --- | --- | --- |
| `ctl_unordered_dense_i64_insert_4096` | +151.0% (7.5%) | +151.4% | +161.1% | unexplained |
| `ctl_unordered_dense_i64_insert_32768` | +77.6% (10.1%) | +75.5% | +77.4% | unexplained |
| `ctl_unordered_dense_str_insert_4096` | +10.1% (6.8%) | +23.5% | +19.0% | unexplained |
| `ctl_unordered_dense_str_insert_32768` | +16.1% (6.9%) | +15.1% | +19.9% | unexplained |
| `ctl_boost_flat_i64_insert_4096` | +12.8% (7.4%) | +29.3% | +17.6% | unexplained |
| `ctl_boost_flat_i64_insert_32768` | +0.9% (12.6%) | +11.5% | +10.3% | layout |
| `ctl_boost_node_i64_insert_4096` | +9.0% (7.1%) | +16.2% | +8.9% | unexplained |
| `ctl_boost_node_i64_insert_32768` | +22.0% (9.8%) | +21.6% | +16.8% | unexplained |
| `ctl_boost_node_str_insert_32768` | +9.8% (7.8%) | +9.0% | +7.9% | unexplained |
| `ctl_std_umap_i64_insert_32768` | +8.0% (7.7%) | +19.1% | +2.7% | unexplained |

Two rows slowed only with the controls first: `ctl_unordered_dense_i64_insert_256`
+29.6% (15.8%; normal order +3.7%) and `ctl_boost_node_str_insert_4096`
+5.8% (5.4%; +2.0%).

**Reading:** one row is layout, nine are **unexplained**, and none is
"real" in the sense the frozen rule tests. The C runtime heap hypothesis
is refuted: the slowdowns are as large, or larger, when the controls run
before any Godot case, so they are not the C runtime heap's state after
the Godot cases. The controls allocate through the C runtime, which
neither value hands to mimalloc. What is left, untested: a code-layout move
of the control code larger than the 16-48 byte twins measure (mimalloc
adds a whole library to the link), or something mimalloc's process
initialization changes for the C runtime's allocations. The rows the
`unordered_dense` and Boost tables slow are the 4096 and 32768 sizes,
where their tables reallocate tens to hundreds of KB.

## Conditions and outcome

**Conditions.** Source `b4467f5bff` (binaries from 03.1-03, measured with
`--skip-build`), previous `02ed552e67` (worktree build), control the plain
`bench` variant of the same source. MSVC toolset 14.51.36231, Visual
Studio 18.11.0, i9-14900K, BIOS 1.K0, microcode 0x12b, Windows build
26100.9711, power plan `fe1217fb-3f66-46bf-adc6-e48c27825f80` (core
parking off), Game Mode on, bench CPUs 0xfffc, default `--max-load`, no
`MIMALLOC_*` variable set (`env | grep -c "^MIMALLOC_"` read 0). 2026-11-26
04:38-04:58 UTC, PC idle, bench CPUs 2.9% busy at the start. Effective
clocks 4329-4627 MHz, no round clock-flagged, no failed process, no
refusal; planned 19.1 minutes. No repeat (the rule did not call for one).
Micro 04:58-05:05 UTC (7.7% busy at the start), controls-first diagnostic
05:05-05:12 UTC (3.8%); micro `cl` 19.51.36260; the micro runner records no
clocks. Both micro `meta.json` files read `dirty: true`: the uncommitted
kb drafts of this plan and, for the diagnostic only, its harness edit.

**Outcome: FAIL (engine).** Two of the frozen extra reads fail
(`scene:instance:10000` template_release is WITHIN-NOISE, level `load_ms`
template_release regresses) and 30 rows regress. Rejected on MSVC (final:
acceptance needs every compiler). Value 2 fixes the peak value 1 had but
costs the wins that made value 1 worth keeping.

# Phase 3.3: rules stated before measuring (value 1, MSVC)

Written and committed before any Phase 3.3 number exists. Later plans
read this section and never edit it.

**Why the rule changed.** The user, 2026-12-02, on the Phase 3 and 3.1
results, verbatim:

> "only the purposely built synthetic test is actually bad and its bad still in terms of 100-200 mb but actual performance increases are significant up to 38% ... can help low powered systems like the steam deck or phones and vr ... The synthetic test is just not a real world use case"

Real workloads decide; synthetic ones inform.

**The rule (value 1, `FORK_BACKEND_ALLOCATOR=1`, default purge settings).**

- Judged on `template_release` only.
- The target `script:script` must read `ACCEPT`.
- No time `REGRESSION` beyond the effective floor on `scene:*`,
  `script:*`, `level` and `bullets` (the bullet hell).
- `peak_ws_mb` grows by at most **+15%** on those rows (the user raised it
  from +5%). Inclusive: a median paired difference of +15.00% passes,
  anything above fails (`MEMORY-CAP`), whatever the row's floor token.
- `gdbench`, `micro_engine` and every editor row are information only.
- `scene:instance:100000` and `scene:churn:100000` are information only and
  get no floors; they are kept for the fork-against-official check (D-05).
  Instancing and churn stay judged at 10k, where floors exist.
- `bullets` is judged on `frame_ms_p50` and the cap; `frame_ms_p99` and the
  spike metrics are information only (D-06).
- Value 1 only. 03.1-REVIEW WR-03 (the false-PASS rate with several
  candidates against one control) does not apply: one candidate, and the
  official Godot side gets no verdict.

**The reading.** `bench.py verdict` reads the rule mechanically:

```
python devtools/bench/bench.py verdict --series devtools/out/bench/p33-series/alloc1 --rows script:script@template_release --rule allocator
```

Exit 0 PASS, 1 FAIL, 3 UNJUDGED. The series is repeated once when it
refuses, has more than a fifth of its rounds clock-flagged, or reads
UNJUDGED; the repeat's reading stands, and a repeat still UNJUDGED keeps
the default 0. PASS with no D-09 block (below): 03.3-07 makes value 1 the
default. Anything else: the default stays 0.

**The `ctl_*` label rule (D-08).** The nine unexplained rows of the table
above run in one micro series with three sides besides the control:

- `alloc1`: value 1.
- `ctl1`: mimalloc linked and started, `Memory::` still on the C runtime
  (`FORK_MIMALLOC_LINK_ONLY=1`, through a harness-only edit of
  `core/os/fork_mimalloc.c` that is never committed).
- `ctl2`: linked, not started (ctl1 plus mimalloc's DllMain init mode),
  only if it builds and its start check shows no start.

Per row, against its effective floor:

1. `alloc1` within its floor: **not reproduced**.
2. Else `ctl1` within its floor, or beyond it with the opposite sign:
   **layout**.
3. Else `ctl2` beyond its floor: **layout**; `ctl2` within its floor:
   **startup**.
4. No usable `ctl2`: **link-or-startup**.

A "startup" or "link-or-startup" label triggers D-09. "layout" and "not
reproduced" have no effect on the verdict.

**The D-09 rule.** One real workload that allocates through the C
runtime decides: the PhysX example (`ROOT.parent / "godot-physx-example"`,
the CPU scene `demo/cpu/physx_ballpit.tscn`; PhysX allocates through
`PxDefaultAllocator`, so the C runtime), exported once by the control
editor, run on `template_release`, `physics_ms_p50` judged. One A/A pair
(control against `bench.aa`) gives the noise floor, then control against
`alloc1` in paired rounds. The default is blocked only when `alloc1`'s
median paired difference is above the A/A floor with losses >= k (the
regression rule with the A/A floor alone). Otherwise the startup label is
recorded and the verdict stands.

**The window's commands (03.3-04).**

1. Bullets floors, frozen before the series:
   `python devtools/bench/bench.py aa --skip-build --workloads bullets --builds template_release --write-floors`,
   then the same with `--layout K` for K = 1, 2, 3.
2. The series:
   `python devtools/bench/bench.py compare --skip-build --reference 7c97c297793ce4711679491d34693a5719a79ebe --candidate alloc1=FORK_BACKEND_ALLOCATOR=1 --target script:script --workloads <the suite plus scene:instance:100000 and scene:churn:100000> --builds editor,template_release --budget <from the dry run>`.
3. The `ctl_*` micro series (alloc1, ctl1, ctl2 and the control).

# Results (Phase 3.3, MSVC)

Value 1 (`FORK_BACKEND_ALLOCATOR=1`, default purge settings) under the
rule above, read in 03.3-04. Series `devtools/out/bench/p33-series`
(sides `alloc1`, `official` and the control; numbers from
`alloc1/summary.csv`, `alloc1/counts.csv`, `meta.json` and the series
log). `bench.py verdict --series devtools/out/bench/p33-series/alloc1 --rows script:script@template_release --rule allocator`
exited 0 and printed (`devtools/out/bench/p33-state/verdict.txt`):

```
PASS devtools\out\bench\p33-series\alloc1
INFO 903 rows outside the allocator rule (information only)
```

**Reading: PASS.** One series, no repeat: it did not refuse, 0 of 12
rounds were clock-flagged, and it did not read UNJUDGED.

**Target** `script:script` `frame_ms_p50` template_release: control
2.326 ms, alloc1 1.761 ms, median difference -24.88%, 11 wins of 11,
effective floor 6.94% (A/A 6.94%, layout 5.55%): ACCEPT.

**Every in-scope row** (template_release; `scene:*:10000`, `script:*`,
`level`, `bullets`; the 100k rows are information only). Time rows are
judged against the effective floor; an in-scope `peak_ws_mb` row is judged
by the +15% cap alone and its floor token is ignored:

| Workload | Metric | Control | alloc1 | Median diff | Wins of n | Effective floor | Rule reads |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `script:script` | `frame_ms_p50` | 2.326 | 1.761 | -24.88% | 11/11 | 6.94% | ACCEPT |
| `script:script` | `peak_ws_mb` | 94.043 | 93.844 | -0.20% | 9/11 | 0.91% | within +15% |
| `script:nodes` | `frame_ms_p50` | 1.259 | 1.147 | -7.83% | 11/11 | 6.24% | WITHIN-NOISE |
| `script:nodes` | `peak_ws_mb` | 118.039 | 120.492 | +2.02% | 0/11 | 0.71% | within +15% |
| `script:instance` | `frame_ms_p50` | 3.330 | 2.725 | -20.07% | 11/11 | 18.79% | WITHIN-NOISE |
| `script:instance` | `peak_ws_mb` | 88.820 | 89.730 | +1.12% | 0/11 | 1.33% | within +15% |
| `scene:instance:10000` | `frame_ms_p50` | 7.576 | 4.108 | -44.40% | 11/11 | 12.07% | WITHIN-NOISE |
| `scene:instance:10000` | `peak_ws_mb` | 93.012 | 96.293 | +3.55% | 0/11 | 0.99% | within +15% |
| `scene:churn:10000` | `frame_ms_p50` | 0.200 | 0.184 | -8.00% | 11/11 | 9.90% | WITHIN-NOISE |
| `scene:churn:10000` | `peak_ws_mb` | 94.160 | 98.418 | +4.51% | 0/11 | 0.54% | within +15% |
| `scene:reparent:10000` | `frame_ms_p50` | 0.050 | 0.047 | -6.25% | 10/11 | 11.11% | WITHIN-NOISE |
| `scene:reparent:10000` | `peak_ws_mb` | 93.074 | 96.875 | +4.12% | 0/11 | 0.65% | within +15% |
| `scene:script:10000` | `frame_ms_p50` | 1.249 | 1.015 | -18.80% | 11/11 | 10.53% | WITHIN-NOISE |
| `scene:script:10000` | `peak_ws_mb` | 94.414 | 97.676 | +3.45% | 0/11 | 0.67% | within +15% |
| `level` | `load_ms` | 503.715 | 431.040 | -14.67% | 5/5 | 1.76% | WITHIN-NOISE |
| `level` | `instance_ms` | 70.005 | 57.240 | -18.63% | 5/5 | 3.02% | WITHIN-NOISE |
| `level` | `main_ms_p50` | 2.713 | 2.670 | -1.59% | 5/5 | 10.49% | WITHIN-NOISE |
| `level` | `render_cpu_ms_p50` | 1.362 | 1.334 | -1.69% | 5/5 | 2.52% | WITHIN-NOISE |
| `level` | `peak_ws_mb` | 1397.621 | 1432.820 | +2.50% | 0/5 | 0.57% | within +15% |
| `bullets` | `frame_ms_p50` | 4.642 | 3.838 | -17.22% | 5/5 | 1.99% | WITHIN-NOISE |
| `bullets` | `peak_ws_mb` | 450.320 | 465.824 | +3.57% | 0/5 | 0.45% | within +15% |

- **No in-scope time row reads REGRESSION**, and **no row reads
  MEMORY-CAP**: the largest in-scope peak growth is `scene:churn:10000`
  +4.51%, under a third of the cap. Seven of the nine in-scope peak rows
  read REGRESSION in `summary.csv` (against floors of 0.45-0.99%); under
  the rule only the cap counts. WITHIN-NOISE on a faster non-target row is
  the regression rule's token: those rows are checked for slowdowns only.
- **Out of scope, information only (REGRESSION in `summary.csv`):**
  gdbench `peak_ws_mb` editor 339.562 to 582.660 MB (+71.52%, floor
  1.25%) and template_release 320.371 to 497.961 MB (+55.43%, 0.29%);
  `gdbench/array.benchmark_fill_loop` template_release +12.54% (10.17%);
  `gdbench/string_manipulation.benchmark_is_valid_filename` editor
  +19.76% (15.51%); `micro_engine/hashmap_sname_miss_4096`
  template_release +22.40% (18.67%) and `hashmap_variant_miss_256`
  template_release +22.59% (22.17%); the editor `peak_ws_mb` rows of
  `scene:churn:10000` +3.68%, `scene:instance:10000` +3.17%,
  `scene:reparent:10000` +3.18%, `scene:script:10000` +3.03%,
  `script:instance` +1.73%, `script:nodes` +1.83%, `script:script`
  +1.09% and the level +2.79%. Every one 0 wins.
- **The 100k rows (no floors, information only):** `scene:instance:100000`
  template_release frame 81.113 to 45.686 ms (-43.78%), peak 209.879 to
  246.582 MB (+17.48%); editor -42.82% and +14.19%.
  `scene:churn:100000` template_release frame -17.08%, peak +0.34%;
  editor -16.07% and -4.45%.
- **Editor, information only:** `script:script` -20.68% (ACCEPT, floor
  5.69%), `scene:instance:10000` -35.13%, level `load_ms` -14.58%,
  `editor_startup` `wall_ms` 1643.494 to 1434.798 ms (-12.70%,
  WITHIN-NOISE against 6.59%) and its peak -0.53%.
- **Counts:** 1178 rows NO-INCREASE (identical to the control: value 1
  does not change the `Memory::` calls) and 4 COUNT-NONDETERMINISTIC, the
  level's `load_allocs` and `fly_allocs` on both builds, whose ranges
  overlap the control's (template_release `fly_allocs` 703,946-703,948
  against 703,945-703,946), as in the A/A run. No ALLOC-INCREASE.

## Conditions

Source S `259e8050e2` (binaries from 03.3-04, measured with
`--skip-build`); control the plain `bench` variant of S; official Godot
4.8-rc1 `7c97c29779` as an unjudged side. MSVC toolset 14.51.36231,
Visual Studio 18.11.0, i9-14900K, BIOS 1.K0, microcode 0x12b, Windows
build 26100.9974, power plan `fe1217fb-3f66-46bf-adc6-e48c27825f80`
(core parking off), Game Mode on, bench CPUs 0xfffc, `--max-load` 10, no
`MIMALLOC_*` variable set. Window 2026-12-03 10:13-11:02 UTC, PC idle:
bullets floors 10:13-10:18, series 10:18:41-10:52:44 (bench CPUs 2.2%
busy at the start), `ctl_*` micro 10:53:51-11:02:02 (7.4%). Series
clocks 3712-4016 MHz, 0 of 12 rounds clock-flagged, no FAILED process,
no refusal, `WORKERS` 14 on every side. Planned 31.1 minutes of
measurement (budget 120; the dry run planned 33.4), actual 34 minutes.
`meta.json` reads `dirty: true`: the four bullets keys in `floors.json`,
committed with this record.

## Third-party `ctl_*` insert rows (Phase 3.3 labels)

Micro series `devtools/out/bench/p33-micro-ctl`: sides `alloc1`, `ctl1`
(`FORK_MIMALLOC_LINK_ONLY=1`) and `ctl2` against one control, n = 11,
the harness edit of `core/os/fork_mimalloc.c` applied for the run and
reverted in the same command. `prep.txt`: `start_check=usable` (alloc1
and ctl1 start mimalloc) and `ctl2=usable` (built, not started; defines
`FORK_MIMALLOC_LINK_ONLY=1 MI_WIN_INIT_USE_TLS_DLLMAIN=1 MI_SHARED_LIB=1 MI_SHARED_LIB_EXPORT=1 MI_WIN_NOREDIRECT=1`).
`LAYOUT-SENTINEL`: 19 of 256 control rows moved for alloc1, 2 of 256 for
ctl1 and ctl2. Micro `cl` 19.51.36260; the micro runner's clocks read
3160-3769 MHz.

Median difference against the control and the row's effective floor,
per side, and the label the frozen rule gave
(`devtools/out/bench/p33-state/labels.txt`, applied by script):

| Row | alloc1 | ctl1 | ctl2 | Effective floor | Label |
| --- | --- | --- | --- | --- | --- |
| `ctl_unordered_dense_i64_insert_4096` | +161.60% | -1.42% | -1.86% | 7.49% | layout |
| `ctl_unordered_dense_i64_insert_32768` | +75.51% | +1.36% | -0.72% | 10.10% | layout |
| `ctl_unordered_dense_str_insert_4096` | +16.50% | -0.27% | +0.71% | 6.81% | layout |
| `ctl_unordered_dense_str_insert_32768` | +19.23% | -0.36% | -0.25% | 6.93% | layout |
| `ctl_boost_flat_i64_insert_4096` | +18.31% | +1.82% | +1.97% | 7.39% | layout |
| `ctl_boost_node_i64_insert_4096` | +11.07% | +1.41% | +1.24% | 7.15% | layout |
| `ctl_boost_node_i64_insert_32768` | +23.49% | +1.51% | +0.63% | 9.82% | layout |
| `ctl_boost_node_str_insert_32768` | +9.76% | -1.72% | -0.85% | 7.78% | layout |
| `ctl_std_umap_i64_insert_32768` | +4.76% | +0.36% | +0.89% | 7.71% | not reproduced |

As the tool printed it:

```
ctl_unordered_dense_i64_insert_4096: layout (alloc1 +161.60% / 7.49%, ctl1 -1.42% / 7.49%, ctl2 -1.86% / 7.49%)
ctl_unordered_dense_i64_insert_32768: layout (alloc1 +75.51% / 10.10%, ctl1 +1.36% / 10.10%, ctl2 -0.72% / 10.10%)
ctl_unordered_dense_str_insert_4096: layout (alloc1 +16.50% / 6.81%, ctl1 -0.27% / 6.81%, ctl2 +0.71% / 6.81%)
ctl_unordered_dense_str_insert_32768: layout (alloc1 +19.23% / 6.93%, ctl1 -0.36% / 6.93%, ctl2 -0.25% / 6.93%)
ctl_boost_flat_i64_insert_4096: layout (alloc1 +18.31% / 7.39%, ctl1 +1.82% / 7.39%, ctl2 +1.97% / 7.39%)
ctl_boost_node_i64_insert_4096: layout (alloc1 +11.07% / 7.15%, ctl1 +1.41% / 7.15%, ctl2 +1.24% / 7.15%)
ctl_boost_node_i64_insert_32768: layout (alloc1 +23.49% / 9.82%, ctl1 +1.51% / 9.82%, ctl2 +0.63% / 9.82%)
ctl_boost_node_str_insert_32768: layout (alloc1 +9.76% / 7.78%, ctl1 -1.72% / 7.78%, ctl2 -0.85% / 7.78%)
ctl_std_umap_i64_insert_32768: not reproduced (alloc1 +4.76% / 7.71%, ctl1 +0.36% / 7.71%, ctl2 +0.89% / 7.71%)
D09=not-needed
```

Eight rows read **layout** and one **not reproduced**; no row reads
startup or link-or-startup, so **D-09 is not triggered** and the PhysX
check is not run. Every row has n = 11; none is INCOMPLETE.

**Note (observation, not a label):** the rule says "layout" because
`ctl1`, with mimalloc linked and started, does not reproduce the
slowdowns (every ctl1 and ctl2 difference is within 2%). So neither
linking mimalloc nor starting it slows these rows; as measured, they slow
only when `Memory::` itself goes to mimalloc. The label stands as
printed; which mechanism of that routing slows C runtime code that does
not call it is not tested.

## Outcome

**PASS** (ALLOC-03 done): value 1 passes the revised rule on MSVC, and
D-09 does not block it. 03.3-07 makes value 1 the default.

# Decision (Phase 3.3)

**Accepted as the default** (ALLOC-05, D015 in
[decisions](../../docs/core-modernization/decisions.md)): value 1 passed
the revised allocator rule on MSVC and D-09 did not block it
(`decision.txt` FLIP, from `verdict=PASS` and `D09=not-triggered`).

- **Condition.** `FORK_BACKEND_ALLOCATOR` defaults to 1 when
  `(_WIN32 && _MSC_VER) || (__linux__ && !__ANDROID__)`, and to 0 on every
  other platform (Android, macOS, iOS, the Web, MinGW) until a build is
  checked there. `-Defines FORK_BACKEND_ALLOCATOR=0` still builds
  upstream's C runtime calls, which stay under 0. Only 0 and 1 are
  accepted; only `Memory::` calls mimalloc, nothing is overridden.
- **Deleted.** Value 2 (the `purge_delay` 0 static setting and its test)
  and value 3 (the Linux process-wide override: the `MI_MALLOC_OVERRIDE`
  branch, its realloc branch, its Linux-only `#error`, its test and the
  micro runner's refusal). Their code is last at `259e8050e2`.
- **Linux.** The GCC and Clang build of value 1 is first compiled at
  Phase 6's Linux check; no Linux series is run (user decision 2026-12-02).
- **Exported games** get the allocator only with new export templates;
  the release notes say "new export templates required".
- **Benchmarks.** The control (`bench`) is now value 1; upstream's
  allocator is measured as `--candidate upstream=FORK_BACKEND_ALLOCATOR=0`
  ([protocol](/tooling/benchmark-protocol.md)).

# Phase 3.3 extension: rules stated before measuring (mimalloc 2.5.5)

Written and committed before any trial number exists. Later plans read
this section and never edit it.

Approved by the user on 2026-12-03: approve-A (tie-break option A,
Bonferroni on the target, the Linux A/A-only fallback on).

**Why.** The user's trial (D-15): mimalloc 2.5.5 may keep 3.7.0's gains
at less memory. Both versions are candidates; 2.5.5 is vendored next to
3.7.0 as `thirdparty/mimalloc2/` and compiled by `core/os/fork_mimalloc2.c`
when `FORK_BACKEND_ALLOCATOR` is 2.

**Sides.** One series per platform, one control, two candidates:

- control: the C runtime (Windows) or glibc (Linux),
  `--base-defines FORK_BACKEND_ALLOCATOR=0`;
- `alloc1`: value 1 (3.7.0);
- `mi2`: value 2 (2.5.5).

On Linux both candidates also carry `MI_DEFAULT_ARENA_EAGER_COMMIT=0`
(`alloc1="FORK_BACKEND_ALLOCATOR=1 MI_DEFAULT_ARENA_EAGER_COMMIT=0"`, the
same for `mi2`), as the spot runs used. Windows does not overcommit, so
arena eager commit is already off there in both versions; no setting.

**Per candidate.** The Phase 3.3 allocator rule above, unchanged
(`RULES["allocator"]`), read by

```
python devtools/bench/bench.py verdict --series <series>/<candidate> --rows script:script@template_release --rule allocator
```

**WR-03 (two candidates, one control): Bonferroni on the target only.**
`script:script` needs wins of at least `bench.wins_needed(n, 0.025)`,
10 of 11 at n 11, read from the `wins` column of `summary.csv`. The
regression checks keep the per-candidate level, which is the stricter
side for a candidate. A candidate passes only with exit 0 and the
target's wins.

**Repeat rule.** 03.3-04's: a refused series, more than a fifth of its
rounds clock-flagged in `raw.csv`, or a candidate reading UNJUDGED
repeats the series once, and the repeat stands. A candidate still
UNJUDGED after the repeat makes the platform undecided: it keeps its
current default (Windows 1 by D015, Linux 1 by D-18).

**Platform value.**

- One candidate passes: its value.
- Neither passes: 0 (the C runtime or glibc) on that platform.
- Both pass, **option A** (2.5.5 must dominate; the incumbent keeps
  ties). With Δ = `median_diff(mi2) - median_diff(alloc1)` and floor =
  the row's effective floor (`summary.csv` `floor`), over the judged
  `template_release` rows (the allocator rule's scope), `mi2` wins only
  if all three hold, otherwise `alloc1`:
  1. no judged time row has Δ above +floor (the target included);
  2. `mi2`'s largest judged `peak_ws_mb` `median_diff` is at most
     `alloc1`'s;
  3. at least one judged row (time or peak) has Δ below -floor.
- The alternative, **option B** (memory first, time within noise): the
  candidate with the smaller largest judged peak wins if its target
  median is within the target's floor of the other's; otherwise the
  faster target wins; ties go to `alloc1`. Not chosen at the approval.

**Floors.**

- Windows: the stored MSVC floors. All were measured with the allocator
  at 0, which is this series' base, so the protocol's base-floor limit is
  met. If the toolset, BIOS, microcode or major OS build differs from the
  stored keys, the window does not run.
- Linux (D-17): fresh GCC A/A floors measured on the Linux default
  control (value 1; the base-floor limit is waived for this trial), then
  the layout twins (K 1, 2) after the protocol's `nm -n` map check.
  **Fallback** (approved): if the map check fails,
  the effective floor is the A/A floor alone, applied through a floors
  file for that series only whose GCC layout keys copy the A/A entries,
  never merged into `floors.json`. (Without it, a failed map check would
  have left Linux undecided, keeping value 1, D-18.)

**Deletion and numbering.** A version is deleted when no platform's
default uses it. A split (Windows one version, Linux the other) keeps
both copies, each the default of its own platform. If neither version is
used anywhere, 2.5.5 is deleted and 3.7.0 stays under value 1, off by
default. 2.5.5 keeps value 2 if it wins, so recorded `-Defines` keep
their meaning.

**Linux eager commit.** A mimalloc that wins Linux gets
`MI_DEFAULT_ARENA_EAGER_COMMIT 0` pinned in its wrapper under
`__linux__` only (what was measured; Windows unchanged).

**Information only, never a verdict:** the CachyOS GCC reference run
(`p33-i9gcc`), the Linux spot runs and the i5 run.

**The reading.** The two verdict commands, then

```
python devtools/out/bench/p33t-state/choose.py <platform> <series>/alloc1 <series>/mi2 --tie <A|B>
```

which prints `<platform>=<0|1|2|undecided>` first and writes
`devtools/out/bench/p33t-state/decision-<platform>.txt`. The script is
local and never committed; it reads only the two `summary.csv` files
through bench.py's own functions (`series_verdict`, `wins_needed`,
`RULES["allocator"]`) and prints each candidate's exit, target wins and
need, and, when both pass, every judged row's Δ and floor and each
tie-break condition. A dry reading of 03.3-04's series (`alloc1` as both
candidates) reads `dry=1` with either option: both pass 11 of 11 against
a need of 10, Δ is 0 on every row, and the incumbent keeps the tie.

## Linux before the trial (information only)

CachyOS on the i9, GCC full LTO, against glibc. None of these is a
verdict; none had GCC floors.

- **3.7.0 as shipped** (`p33-i9gcc`, n 11, A/A noise at most 1.1%):
  `script:script` -10.7%, `scene:instance:10000` -17.1%, `bullets`
  -29.0%, but `scene:churn:10000` +11.1% and `scene:churn:100000` +15.9%
  with 0 of 11 wins. Peaks +17.3% to +28.3% on the scene and script rows,
  +14.7% on `bullets`, +7.5% on `level`. Under the +15% cap this would
  not pass on Linux.
- **Spot runs** (`spot_alloc.py`, n 7, no floors), 2.5.5 built in with
  arena eager commit off: churn -1.6% / -3.4% (10k / 100k), instancing
  about -18%, `bullets` -26%, `script:script` -5% built in against -11%
  preloaded into the control binary. The allocator is the same in both,
  so the gap is the binary's code layout.
- **Peaks against glibc** computed from the same spot batch, both versions
  with arena eager commit off as the trial builds them:

  | Build | `scene:churn:10000` peak | `scene:instance:10000` peak | `scene:churn:10000` time |
  | --- | --- | --- | --- |
  | 2.5.5 e0 | +17.3% | +16.5% | -1.6% |
  | 3.7.0 e0 | +4.5% | +3.2% | +10.3% (0 of 7 wins) |
  | 3.7.0 as shipped (eager on) | +21.8% | +21.6% | +7.9% (0 of 7 wins) |

  2.5.5 e0 would be over the +15% cap on two judged 10k rows, and 3.7.0
  e0 loses churn by about the MSVC churn floor (9.9%). "Neither" (glibc)
  is a real Linux outcome. The earlier note "2.5.5 cost less extra memory
  than 3.7.0" compared 2.5.5 e0 with 3.7.0 eager on; with both at e0,
  3.7.0 uses less.
- **GCC layout twin.** Under full LTO the `FORK_LAYOUT_PAD` twin moves
  only code next to `memory.cpp` (`Memory::alloc_static` by -16 bytes);
  `GDScriptFunction::call`, `StringName::unref`, `Variant::operator=` and
  `mi_free` keep their addresses. The map check is therefore likely to
  fail, and GCC layout floors from this twin would understate layout
  noise (`script:script` is layout sensitive: MSVC floor 6.94%).
- **Windows has no 2.5.5 number.** On MSVC 3.7.0 already won churn (-8%,
  -17%) with every judged peak at most +4.5%; Linux spot numbers do not
  predict Windows.

# Results (Phase 3.3 extension, MSVC)

The frozen trial rule above, read in 03.3-13. Series
`devtools/out/bench/p33-trial` (sides `alloc1` = 3.7.0, `mi2` = 2.5.5,
control the C runtime; numbers from `alloc1/summary.csv` and
`mi2/summary.csv`). Both verdict commands exited 0
(`devtools/out/bench/p33t-state/verdict-windows-*.txt`):

```
PASS devtools\out\bench\p33-trial\alloc1
INFO 903 rows outside the allocator rule (information only)
PASS devtools\out\bench\p33-trial\mi2
INFO 903 rows outside the allocator rule (information only)
```

**Target** `script:script` `frame_ms_p50` template_release: control
2.281 ms, `alloc1` 1.705 ms (-24.72%), `mi2` 1.708 ms (-25.30%), 11 wins
of 11 each against the Bonferroni need of 10, effective floor 6.94%:
ACCEPT for both. No repeat: the series was not refused, 2 of 12 rounds
were clock-flagged (rounds 0 and 8, under a fifth) and no candidate read
UNJUDGED.

**Every judged row** (template_release). Time rows against the effective
floor; a peak row by the +15% cap alone:

| Workload | Metric | Control | alloc1 | Diff | Wins | mi2 | Diff | Wins | Floor | alloc1 reads | mi2 reads |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `script:script` | `frame_ms_p50` | 2.281 | 1.705 | -24.72% | 11/11 | 1.708 | -25.30% | 11/11 | 6.94% | ACCEPT | ACCEPT |
| `script:script` | `peak_ws_mb` | 93.547 | 93.223 | -0.22% | 10/11 | 91.844 | -1.79% | 11/11 | 0.91% | within +15% | within +15% |
| `script:nodes` | `frame_ms_p50` | 1.246 | 1.167 | -9.34% | 11/11 | 1.173 | -7.27% | 11/11 | 6.24% | WITHIN-NOISE | WITHIN-NOISE |
| `script:nodes` | `peak_ws_mb` | 117.430 | 120.027 | +2.18% | 0/11 | 123.488 | +5.14% | 0/11 | 0.71% | within +15% | within +15% |
| `script:instance` | `frame_ms_p50` | 3.353 | 2.642 | -18.94% | 11/11 | 2.586 | -21.98% | 11/11 | 18.79% | WITHIN-NOISE | WITHIN-NOISE |
| `script:instance` | `peak_ws_mb` | 88.039 | 89.250 | +1.43% | 0/11 | 89.195 | +1.13% | 0/11 | 1.33% | within +15% | within +15% |
| `scene:instance:10000` | `frame_ms_p50` | 6.915 | 4.064 | -40.98% | 11/11 | 3.964 | -42.59% | 11/11 | 12.07% | WITHIN-NOISE | WITHIN-NOISE |
| `scene:instance:10000` | `peak_ws_mb` | 92.516 | 95.711 | +3.47% | 0/11 | 94.355 | +2.00% | 0/11 | 0.99% | within +15% | within +15% |
| `scene:churn:10000` | `frame_ms_p50` | 0.195 | 0.176 | -7.50% | 11/11 | 0.171 | -12.31% | 11/11 | 9.90% | WITHIN-NOISE | WITHIN-NOISE |
| `scene:churn:10000` | `peak_ws_mb` | 93.594 | 97.871 | +4.57% | 0/11 | 96.191 | +2.76% | 0/11 | 0.54% | within +15% | within +15% |
| `scene:reparent:10000` | `frame_ms_p50` | 0.049 | 0.047 | -6.00% | 11/11 | 0.047 | -6.00% | 11/11 | 11.11% | WITHIN-NOISE | WITHIN-NOISE |
| `scene:reparent:10000` | `peak_ws_mb` | 92.305 | 96.309 | +4.32% | 0/11 | 95.059 | +2.97% | 0/11 | 0.65% | within +15% | within +15% |
| `scene:script:10000` | `frame_ms_p50` | 1.195 | 0.969 | -18.57% | 11/11 | 1.031 | -14.93% | 11/11 | 10.53% | WITHIN-NOISE | WITHIN-NOISE |
| `scene:script:10000` | `peak_ws_mb` | 93.727 | 97.070 | +3.59% | 0/11 | 95.898 | +2.23% | 0/11 | 0.67% | within +15% | within +15% |
| `level` | `load_ms` | 491.118 | 424.628 | -13.61% | 5/5 | 428.614 | -12.71% | 5/5 | 1.76% | WITHIN-NOISE | WITHIN-NOISE |
| `level` | `instance_ms` | 69.525 | 58.311 | -16.81% | 5/5 | 55.867 | -19.64% | 5/5 | 3.02% | WITHIN-NOISE | WITHIN-NOISE |
| `level` | `main_ms_p50` | 2.733 | 2.696 | -1.32% | 5/5 | 2.692 | -1.36% | 5/5 | 10.49% | WITHIN-NOISE | WITHIN-NOISE |
| `level` | `render_cpu_ms_p50` | 1.365 | 1.350 | -1.55% | 5/5 | 1.337 | -2.46% | 5/5 | 2.52% | WITHIN-NOISE | WITHIN-NOISE |
| `level` | `peak_ws_mb` | 1449.926 | 1489.793 | +2.67% | 0/5 | 1490.832 | +2.73% | 0/5 | 0.57% | within +15% | within +15% |
| `bullets` | `frame_ms_p50` | 4.508 | 3.719 | -17.70% | 5/5 | 3.730 | -17.14% | 5/5 | 1.99% | WITHIN-NOISE | WITHIN-NOISE |
| `bullets` | `peak_ws_mb` | 502.734 | 521.402 | +3.66% | 0/5 | 530.965 | +5.50% | 0/5 | 0.45% | within +15% | within +15% |

**Tie-break (option A)**, as `choose.py` printed it
(`devtools/out/bench/p33t-state/decision-windows.txt`, `windows=1`):

```
largest judged peak: alloc1 0.04570116861435726, mi2 0.054969206992692
A1 no judged time row slower beyond floor: yes
A2 mi2 largest peak <= alloc1's: no
A3 at least one row better beyond floor: yes [('scene:churn:10000', 'peak_ws_mb'), ('scene:instance:10000', 'peak_ws_mb'), ('scene:reparent:10000', 'peak_ws_mb'), ('scene:script:10000', 'peak_ws_mb'), ('script:script', 'peak_ws_mb')]
```

Every judged time Δ (`mi2` minus `alloc1`) is inside its floor, the
largest +3.65% on `scene:script:10000` (floor 10.53%). `mi2` has the
lower peak on 6 of the 9 judged peak rows, 5 of them beyond their
floors (the A3 list); it is higher on `script:nodes` (+2.96 points),
`bullets` (+1.83) and `level` (+0.06).

**Information only** (template_release unless named):

| Row | Control | alloc1 | mi2 |
| --- | --- | --- | --- |
| `scene:instance:100000` frame (no floor) | 79.001 ms | -42.81% | -43.40% |
| `scene:instance:100000` peak (no floor) | 209.3 MB | +17.60% | +6.47% |
| `scene:churn:100000` frame (no floor) | 2.970 ms | -15.89% | -23.68% |
| `scene:churn:100000` peak (no floor) | 243.8 MB | +0.42% | -1.34% |
| gdbench peak | 319.8 MB | +55.53% | +20.10% |
| gdbench peak, editor | 339.1 MB | +71.68% | +22.41% |
| `script:script` frame, editor | 2.695 ms | -23.13% (ACCEPT) | -23.58% (ACCEPT) |
| `level` `load_ms`, editor | 510.3 ms | -13.48% | -12.72% |
| `editor_startup` `wall_ms` | 1642.1 ms | -12.64% | -10.91% |
| `editor_startup` peak | 684.8 MB | -0.38% | +3.78% |

Out of scope, `summary.csv` reads REGRESSION on 22 rows for `alloc1`
and 28 for `mi2` (gdbench, micro and editor rows and the in-scope peak
rows, whose floor token the rule ignores); none enters the rule.

**Conditions.** Source `a7f1062b6c` (clean tree), control variant
`b589817` (`--base-defines FORK_BACKEND_ALLOCATOR=0`), one allocator
define per side. MSVC toolset 14.51.36231, Visual Studio 18.11.0,
i9-14900K, BIOS 1.K0, microcode 0x12b, Windows build 26100.9974, the
same power plan with core parking off, Game Mode on, bench CPUs 0xfffc
(2.3% busy at the start), PC idle. Series from 2026-12-03 18:23 UTC,
22.6 minutes (plan 23.4, budget 120), 12 rounds, clocks 3758-4145 MHz
after the cold round, no FAILED process, no timeout, no refusal.

# Results (Phase 3.3 extension, GCC)

The same rule on the i9's CachyOS, read in 03.3-14. GCC 16.2.1 20261122,
full LTO, kernel 7.3.7-2-cachyos, BIOS 1.K0, microcode 0x137; governor
and EPP `performance`, turbo on, `sched_ext` disabled, the compilers
held, bench CPUs 0xfffc (0.4% busy). Both candidates carry
`MI_DEFAULT_ARENA_EAGER_COMMIT=0`; the control is glibc
(`FORK_BACKEND_ALLOCATOR=0`); the PROVENANCE check passed on all three.

**Floors.** Fresh GCC A/A floors on the Linux default control (value 1,
the base-floor limit waived for this trial), from the third A/A run
`p33t-gcc-aa-3` (0 of 12 rounds clock-flagged). The first two were
INCOMPLETE on `level` (n 4, then n 3: `level` runs timed out before
their BENCH line while no display output was on; 4 and 3 of 12 rounds
were also clock-flagged). Those 157 GCC A/A keys are in `floors.json`
(10 new, 147 replacing the 2026-11-21 entries); no 100k row has one.
**Map check FAIL** (`MAPCHECK FAIL K=1 moved=0/5`): under GCC full LTO
the layout pad moves no hot function (see the
[protocol](/tooling/benchmark-protocol.md), "Linux"). **Fallback used**:
the series read a floors file whose GCC layout keys copy the A/A
entries, for this series only and never merged, so every effective
floor below is the A/A floor.

**Series** `devtools/out/bench/p33t-linux/p33t-gcc-2`, the repeat, which
stands: the first compare (`p33t-gcc`) was refused (two `level` runs
timed out before BENCH with no display output, then the runner's
peak-RSS refusal) and wrote no `summary.csv`; the repeat ran with the
display on, 0 of 12 rounds clock-flagged. Both verdicts exited 1
(`verdict-linux-*.txt`):

```
FAIL devtools\out\bench\p33t-linux\p33t-gcc-2\alloc1: REGRESSION in scene:churn:10000 frame_ms_p50 template_release, scene:script:10000 frame_ms_p50 template_release
FAIL devtools\out\bench\p33t-linux\p33t-gcc-2\mi2: MEMORY-CAP in scene:churn:10000 peak_ws_mb template_release, scene:instance:10000 peak_ws_mb template_release, scene:reparent:10000 peak_ws_mb template_release, scene:script:10000 peak_ws_mb template_release, script:instance peak_ws_mb template_release, script:nodes peak_ws_mb template_release
```

`choose.py` (`decision-linux.txt`): `linux=0`, neither passes (both 11
of 11 on the target, need 10); no tie-break is read.

| Workload | Metric | Control | alloc1 | Diff | Wins | mi2 | Diff | Wins | Floor | alloc1 reads | mi2 reads |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `script:script` | `frame_ms_p50` | 1.384 | 1.257 | -9.14% | 11/11 | 1.317 | -4.98% | 11/11 | 1.53% | ACCEPT | ACCEPT |
| `script:script` | `peak_ws_mb` | 127.684 | 127.770 | +0.28% | 4/11 | 145.750 | +13.96% | 0/11 | 1.22% | within +15% | within +15% |
| `script:nodes` | `frame_ms_p50` | 1.020 | 0.919 | -10.38% | 11/11 | 0.910 | -10.43% | 11/11 | 4.31% | WITHIN-NOISE | WITHIN-NOISE |
| `script:nodes` | `peak_ws_mb` | 149.293 | 154.551 | +3.55% | 0/11 | 178.180 | +19.45% | 0/11 | 1.23% | within +15% | MEMORY-CAP |
| `script:instance` | `frame_ms_p50` | 2.550 | 2.047 | -19.71% | 11/11 | 2.005 | -21.27% | 11/11 | 5.67% | WITHIN-NOISE | WITHIN-NOISE |
| `script:instance` | `peak_ws_mb` | 120.719 | 124.426 | +2.95% | 0/11 | 141.789 | +17.50% | 0/11 | 1.16% | within +15% | MEMORY-CAP |
| `scene:instance:10000` | `frame_ms_p50` | 3.566 | 2.979 | -16.60% | 11/11 | 2.934 | -17.61% | 11/11 | 7.23% | WITHIN-NOISE | WITHIN-NOISE |
| `scene:instance:10000` | `peak_ws_mb` | 124.246 | 130.027 | +4.57% | 0/11 | 147.645 | +18.86% | 0/11 | 1.48% | within +15% | MEMORY-CAP |
| `scene:churn:10000` | `frame_ms_p50` | 0.118 | 0.131 | +11.97% | 0/11 | 0.117 | -0.85% | 7/11 | 8.73% | REGRESSION | WITHIN-NOISE |
| `scene:churn:10000` | `peak_ws_mb` | 126.047 | 132.555 | +5.03% | 0/11 | 149.527 | +18.99% | 0/11 | 2.89% | within +15% | MEMORY-CAP |
| `scene:reparent:10000` | `frame_ms_p50` | 0.033 | 0.034 | +3.03% | 1/11 | 0.031 | -3.13% | 7/11 | 6.45% | WITHIN-NOISE | WITHIN-NOISE |
| `scene:reparent:10000` | `peak_ws_mb` | 125.141 | 131.008 | +4.73% | 0/11 | 149.172 | +19.31% | 0/11 | 1.17% | within +15% | MEMORY-CAP |
| `scene:script:10000` | `frame_ms_p50` | 0.594 | 0.602 | +1.68% | 2/11 | 0.561 | -5.56% | 10/11 | 0.50% | REGRESSION | WITHIN-NOISE |
| `scene:script:10000` | `peak_ws_mb` | 126.645 | 131.895 | +4.31% | 0/11 | 149.258 | +17.84% | 0/11 | 1.33% | within +15% | MEMORY-CAP |
| `level` | `load_ms` | 419.414 | 408.314 | -3.28% | 5/5 | 402.284 | -4.08% | 5/5 | 0.73% | WITHIN-NOISE | WITHIN-NOISE |
| `level` | `instance_ms` | 48.409 | 40.125 | -16.89% | 5/5 | 39.692 | -17.90% | 5/5 | 4.70% | WITHIN-NOISE | WITHIN-NOISE |
| `level` | `main_ms_p50` | 1.674 | 1.654 | -1.19% | 5/5 | 1.637 | -2.15% | 5/5 | 0.71% | WITHIN-NOISE | WITHIN-NOISE |
| `level` | `render_cpu_ms_p50` | 1.181 | 1.118 | -5.57% | 5/5 | 1.098 | -7.37% | 5/5 | 1.24% | WITHIN-NOISE | WITHIN-NOISE |
| `level` | `peak_ws_mb` | 1903.195 | 2002.863 | +5.26% | 0/5 | 1972.695 | +3.60% | 0/5 | 0.55% | within +15% | within +15% |
| `bullets` | `frame_ms_p50` | 3.764 | 2.748 | -26.84% | 5/5 | 2.736 | -25.33% | 5/5 | 5.37% | WITHIN-NOISE | WITHIN-NOISE |
| `bullets` | `peak_ws_mb` | 698.016 | 715.719 | +2.63% | 0/5 | 748.051 | +7.28% | 0/5 | 0.81% | within +15% | within +15% |

`alloc1` fails on time (`scene:churn:10000` +11.97% with 0 wins,
`scene:script:10000` +1.68% against a 0.50% floor). `mi2` has no judged
time row slower than glibc and fails only the cap, on six small rows
(+17.50% to +19.45%, 21.1 to 28.9 MB on 120 to 150 MB).

**Information only** (template_release; Linux runs no editor rows):

| Row | Control | alloc1 | mi2 |
| --- | --- | --- | --- |
| `scene:instance:100000` frame (no floor) | 40.543 ms | -17.63% | -19.61% |
| `scene:instance:100000` peak (no floor) | 234.3 MB | +19.82% | +18.72% |
| `scene:churn:100000` frame (no floor) | 1.643 ms | +14.59% | -3.71% |
| `scene:churn:100000` peak (no floor) | 250.8 MB | +10.17% | +17.20% |
| gdbench peak | 513.1 MB | +3.70% | -14.95% (-76.6 MB) |

The series started 2026-12-04 07:54 UTC; its `meta.json` reads
`dirty: true`: the clone's `devtools/bench/floors.json` held the fresh
A/A floors, the one tracked change the session's run script allows; every
binary printed `4.8.rc.custom_build.a7f1062b6`.

# Decision (Phase 3.3 extension)

**mimalloc 2.5.5 on Windows and Linux, by user decisions against the
frozen rule** (ALLOC-05, D016 in
[decisions](../../docs/core-modernization/decisions.md)). The rule above
gave `windows=1` and `linux=0` (`decision-windows.txt`,
`decision-linux.txt`, kept as the rule's record). The user saw both
results and overrode both, for one library on both platforms, in the
way the 4.8-rc1 merge exception was recorded (`CUSTOM_BUILD.md` "Sync
policy"): the rule stays as it was frozen, and the override is written
down with its numbers. The results of both series are in the "Results
(Phase 3.3 extension, ...)" sections before this one.

- **Windows (D-21).** Both candidates passed (`script:script`
  template_release `alloc1` -24.7%, `mi2` -25.3%, 11/11 each against a
  need of 10). Tie-break A kept `alloc1`: condition 2 failed, `mi2`'s
  largest judged peak (`bullets` +5.50%) is above `alloc1`'s
  (`scene:churn:10000` +4.57%). The user chose 2.5.5: no judged time row
  is slower beyond its floor (condition 1 yes), speed is a tie (every gap
  inside its floor), `mi2` has the lower peak on 6 of the 9 judged peak
  rows (5 of them beyond their floors), `scene:instance:100000` peak
  +6.5% against +17.6% (no floor, so the rule did not judge it; 3.7.0 is
  over the +15% allowance there), gdbench peak +20.1% against +55.5%
  (information), and one library across platforms costs less to keep
  (one vendored copy, one wrapper, one SCons env).
- **Linux (D-22).** The rule gave glibc: `mi2` failed the 15% memory cap
  (verdict exit 1) on six small scene and script rows, +17.5% to +19.4%
  (about +21 to +29 MB on 120 to 150 MB), with `script:script` peak
  +14.0%; its target was -5.0% 11/11 and no judged time row was slower
  than glibc. `alloc1` failed on time (`scene:churn:10000` +12.0%,
  `scene:script:10000` +1.7%). The user accepted the extra memory for
  one library: `level` peak +3.6%, `bullets` +7.3%, gdbench -14.9%
  (-76.6 MB). CachyOS runs transparent huge pages `always`; a
  distribution with `madvise` likely sees less extra memory. Series
  `p33t-gcc-2` (the repeat, which stands), A/A-only floors after the
  map check failed.

What changed in code:

- **Default.** `FORK_BACKEND_ALLOCATOR` defaults to 2 when
  `(_WIN32 && _MSC_VER) || (__linux__ && !__ANDROID__)`, one branch for
  both, and to 0 on every other platform (Android, macOS, iOS, the Web,
  MinGW) until a build is checked there. Only 0 and 2 are accepted.
  Value 2 now means mimalloc 2.5.5, not Phase 3.1's purge setting.
- **Deleted.** Value 1, mimalloc 3.7.0 (`thirdparty/mimalloc` 3.7.0,
  the value-1 wrapper code, the second wrapper `fork_mimalloc2.c` and
  its `env_mimalloc2`); code last at `a7f1062b6c`. 2.5.5 moved from
  `thirdparty/mimalloc2/` into `thirdparty/mimalloc/` unchanged, and
  `core/os/fork_mimalloc.c` compiles it with the same pins (`MI_STAT`
  added, the 2.x statistics switch).
- **Linux pin.** `core/os/fork_mimalloc.c` sets
  `MI_DEFAULT_ARENA_EAGER_COMMIT` 0 under `__linux__` (a `-Defines`
  value still wins), the configuration the Linux series measured;
  2.5.5's default commits arenas eagerly where the OS overcommits.
  Windows does not overcommit, so it builds as before. The Linux build
  of this tree is first compiled at Phase 6's Linux check.
- **Tests.** `[Fork][Backends]` prints `FORK_BACKEND_ALLOCATOR=2` and
  `MI_MALLOC_VERSION=20505`; the allocator scope test uses
  `mi_is_in_heap_region()` (2.5.5 has no `mi_any_heap_contains()`).
- **Exported games** get 2.5.5 only with new export templates; the
  release notes say "new export templates required".
