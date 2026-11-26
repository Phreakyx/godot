---
type: Finding
title: mimalloc under Memory:: (ALLOC-01 candidate)
description: mimalloc 3.7.0, vendored and compiled from one guarded C file, called directly by Memory::alloc_static, realloc_static, free_static and the aligned functions when FORK_BACKEND_ALLOCATOR is 1; nothing is overridden, the DEBUG_ENABLED accounting and the allocation counters are unchanged, and the mismatch audit passed before any measurement. On MSVC (ALLOC-02) it is 23% faster on script:script template_release but fails on hash-lookup and peak-memory regressions; GCC and Clang follow. Phase 3 final: rejected; code kept, off by default, revised in Phase 3.1. Phase 3.1 purge-delay sweep: only immediate purge (purge_delay 0) brings the gdbench peak back to the control's (-0.5%, -0.8%) and keeps the 23.7% script:script gain; CHOSEN for value 2, built as FORK_BACKEND_ALLOCATOR=2 (value 1 plus mi_option_set(mi_option_purge_delay, 0) at static initialization) with its rules frozen before measuring.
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
    title: FORK_BACKEND_ALLOCATOR (default 0)
  - id: upstream
    resource: https://github.com/microsoft/mimalloc/tree/v3.7.0
    title: mimalloc v3.7.0 (tag commit 1ed67b5156a763441d2ec3c20221a7b3cd866129)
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
