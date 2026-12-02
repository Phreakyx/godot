---
type: Finding
title: StringName and pointer table hashes (HASH-05 candidate)
description: hash_table_key() behind FORK_BACKEND_TABLE_KEY_HASH (default 0, HashMapHasherDefault's output) - with 1 and the default hasher a StringName key is hashed by its data pointer and a pointer key by one 64-bit multiply (Phase 3: high half; Phase 3.1: 128-bit product folded by xor, HASH-08). Table-internal only; HashMapHasherDefault and every public hash keep their outputs. MSVC (provisional): FAIL (engine), both targets faster but 38 REGRESSION rows; micro no evidence. Phase 3 final: rejected; code kept, off by default, revised in Phase 3.1. Phase 3.1 MSVC (tkh2): micro gate PASS, engine FAIL in the series and its repeat, rejected on MSVC. Phase 3.1 final: rejected, code deleted (last at 8129fdd89f).
tags: [core, containers, hashmap, hashset, hashing, phase-3]
status: stable
generated: { by: claude_code/claude-opus-5-5, at: 2026-11-22T00:00:00Z }
sources:
  - id: hashfuncs
    resource: ../../core/templates/hashfuncs.h
    title: hash_table_key(), the table-internal key hash of HashMap, AHashMap and HashSet (the candidate part removed in Phase 3.1, last at 8129fdd89f)
  - id: stringname
    resource: ../../core/string/string_name.h
    title: StringName::hash(), operator== and data_unique_pointer()
  - id: dictionary
    resource: ../../core/variant/dictionary.cpp
    title: Dictionary keys are Variant with StringLikeVariantComparator
  - id: switch
    resource: ../../core/templates/fork_backends.h
    title: FORK_BACKEND_TABLE_KEY_HASH (default 0) (the candidate part removed in Phase 3.1, last at 8129fdd89f)
  - id: pins
    resource: ../../tests/fork/test_fork_hash_outputs.cpp
    title: Golden public hash outputs
---

# Design

- **Switch:** `FORK_BACKEND_TABLE_KEY_HASH` in `core/templates/fork_backends.h`.
  0 keeps `HashMapHasherDefault`'s output as the table hash. 1 changes two
  key types in `hash_table_key()`, and only when the table uses
  `HashMapHasherDefault`; `HashMapHasherDefault` itself is not edited.
- **StringName keys:** hashed by `data_unique_pointer()` through the pointer
  hash below. StringName equality is `_data` identity (`operator==`
  compares the pointers), so equal keys get equal hashes. The cached hash
  (`_data->hash`) is a dependent load into the StringName data on every
  lookup; the pointer is in the key itself. An empty StringName has a null
  data pointer and hashes as pointer 0.
- **Pointer keys** (`std::is_pointer_v<T>`): `hash_table_pointer()`, the
  64x64 to 128-bit product of the pointer and `0x9E3779B97F4A7C15`, folded
  by xor of its two halves and truncated to 32 bits (`__umulh` on MSVC x64
  and ARM64, `unsigned __int128` on GCC and Clang, `hash_one_uint64()`
  elsewhere), as unordered_dense v5.3.3 hashes integers and pointers
  (HASH-08, Phase 3.1). Phase 3's formula took only the high half
  (`uint32_t((p * 0x9E3779B97F4A7C15ull) >> 32)`); AHashMap's power-of-two
  mask then read the poorly mixed middle bits of the product, and aligned
  pointers clustered (see Results). That formula is gone, not kept as a
  second value.
  `char *` and `const char *` keys keep `HashMapHasherDefault`'s djb2 of
  the text, so a table with a text comparator stays consistent.
- **What does not change:** `HashMapHasherDefault`, `StringName::hash()`,
  `String::hash()`, `Variant::hash()` (pinned in
  `tests/fork/test_fork_hash_outputs.cpp`), key equality, iteration order.
  `Dictionary` keys are `Variant` with `StringLikeVariantComparator`, not
  StringName, so the String and StringName key equivalence there is
  untouched. Tables with their own hasher keep it.
- **With `FORK_BACKEND_HASH_POW2`:** both key types still go through
  `hash_table_mix()` (only byte-hashed String and CharString keys skip it).
- **Risk:** a weak spread of aligned pointers would cluster probe runs. The
  micro `*_ptr_*` rows and AHashMap's DEV_ENABLED collision warning would
  show it. Hashes stay deterministic (no per-process seed; FEAT-03 is
  deferred).

# Tests

`tests/core/templates/test_hash_buffer.cpp` "[Hashing] Table keys" checks
the table hash of a pointer and a StringName against `hash_table_pointer()`
(and the pinned value `hash_table_pointer(0x12345670) == 0x6fc9680f`) with
1 and against `HashMapHasherDefault` with 0, and that `const char *` keys
keep djb2. With 1, "[Hashing] Table keys: aligned pointers spread under a
power-of-two mask" checks that 4096 pointers `0x10000000 + 64*i` masked
with 4095 land in at least 2400 slots (2871; a uniform hash fills about
2589), and that 65536 pointers at strides 8 and 64, linear-probed into
2^17 slots as AHashMap does, average under 0.75 probes per key (0.42 and
0.50; the Phase 3 formula reads 3.85 and 1.61 there, while its distinct
slot count, 3662, would pass). The `[Fork][HashMap]` and `[Fork][HashSet]`
pins with StringName and pointer keys (insert, find, erase half, iterate)
and the `[Fork][Hash]` outputs pins run in every build.

# Micro gate (03-10)

Rows to watch: `hashmap_ptr_*`, `ahashmap_ptr_*` and the `micro_engine`
`sname_keys` cases. Accept only with no time REGRESSION on the pointer rows
and `live_bytes` unchanged (the layout does not change).

# Rules stated before measuring (MSVC)

Written before the first 03-10 series and not changed after it starts.
BASE is the provisional MSVC baseline of ALLOC-02, which is empty (no macro,
[decision](/project/alloc-vs-pool.md)). The control is therefore the plain
`bench` variant of the same source, and the previous side is `71b2819fec`.
Each series has this one macro on top of BASE (D-08).

**Micro gate (D-10), run first:**

```
python devtools/bench/bench.py micro --base-defines "" --name tkh --defines "FORK_BACKEND_TABLE_KEY_HASH=1" \
    --prev 71b2819fec --out devtools/out/bench/hash-micro-tkh
```

- **Gate:** no `*_ptr_*` row reads REGRESSION against the same-source
  control. That covers every Godot case with `_ptr_` in its name: hashmap,
  ahashmap and hashset, their tiny rows, rbmap and rbset. The `ctl_*` rows
  are third-party code and serve as the layout sentinel. A REGRESSION is
  FAIL (gate). `live_bytes` and `allocs` are recorded where they change.
- **Layout sentinel:** the entry records the
  `LAYOUT-SENTINEL: <k> of <m> control rows moved` line. If k is above 0,
  the series is repeated once with the same command (`--out` with a `-2`
  suffix) and both lines are recorded. The gate is then read on the repeat.

**Engine series (D-09), only after the gate passes:**

```
python devtools/bench/bench.py compare --skip-build --base-defines "" --name tkh \
    --defines "FORK_BACKEND_TABLE_KEY_HASH=1" --prev 71b2819fec \
    --target scene:reparent:10000,scene:script:10000 --workloads all --out devtools/out/bench/hash-tkh
python devtools/bench/bench.py verdict --series devtools/out/bench/hash-tkh \
    --rows scene:reparent:10000@editor,scene:script:10000@template_release
```

- **Pass:** `verdict` prints PASS. That means one of the two target rows
  (`frame_ms_p50`, A/A floors 3.13% for `scene:reparent:10000@editor` and
  1.79% for `scene:script:10000@template_release`) reads ACCEPT, and no row
  of the series (time and `peak_ws_mb`, every workload, editor and
  template_release, the `micro_engine` `sname_keys` cases included) reads
  REGRESSION.
- **Counts:** every `ALLOC-INCREASE` or `INCREASE` count row is explained
  in this entry. The layout does not change, so none is expected.
- **Repeat:** a series that refuses, or that has more than a fifth of its
  rounds clock-flagged, is repeated.
- **Outcome:** PASS, FAIL (gate) or FAIL (engine), provisional until the
  GCC and Clang numbers (D-07). No default changes in `fork_backends.h`.

**Amendments before measuring (user, 2026-11-22).** Accepted before the
first series; the rules are frozen from here on.

- **Layout sentinel (B):** a micro gate is read only on a run whose
  `LAYOUT-SENTINEL` line reads 0 rows moved. If k is above 0, the series is
  repeated once (`--out` with a `-2` suffix). If the repeat also has k above
  0, the MSVC micro result is "no evidence (layout sentinel k1, k2)", neither
  PASS nor FAIL, and the micro gate is decided by GCC and Clang in 03-11.
  The engine series still runs and its verdict is recorded. Both sentinel
  lines are recorded here.
- **Stricter older gate (C):** where the "Micro gate (03-10)" section above
  is stricter, it applies: `live_bytes` must not change on any row, in
  addition to no REGRESSION on the `*_ptr_*` rows.

# Results (MSVC)

**Micro, `tkh` (`FORK_BACKEND_TABLE_KEY_HASH=1`):**
`LAYOUT-SENTINEL: 9 of 256 control rows moved`, repeat
`LAYOUT-SENTINEL: 7 of 256 control rows moved`: **micro: no evidence on
MSVC (layout sentinel 9, 7)**. `live_bytes` and `allocs` did not change on
any row (amendment C holds). For the record, 13 and 16 of the 246
`*_ptr_*` rows read REGRESSION; the same rows in both runs, 0 wins of 11:
`ahashmap_ptr_{insert,hit,churn,erase}_1048576` +125% to +250%
(`ahashmap_ptr_hit_1048576` 25.4 to 81.4 ns), `ahashmap_ptr_iterate_16`
+96% and `hashmap_ptr_hit_4096` +18%. The 1M AHashMap rows look like a
real effect, not layout: a pointer hash of one multiply leaves the bits
AHashMap's power-of-two mask reads poorly mixed for aligned pointers, so
probes cluster. 03-11 checks it on GCC and Clang. RBMap and RBSet rows
(not hashed) moved too (`rbset_ptr_copy_32768` +24%), the layout effect
the sentinel reports.

**Engine** (`devtools/out/bench/hash-tkh`): `verdict` prints
`FAIL devtools\out\bench\hash-tkh: REGRESSION in ...` (38 rows).
Targets: `scene:reparent:10000@editor` 0.066 to 0.061 ms (-7.5%, 11 wins
of 11, floor 3.1%, **ACCEPT**), `scene:script:10000@template_release`
1.169 to 1.125 ms (-3.8%, 10 of 11, floor 1.8%, **ACCEPT**);
`scene:script:10000@editor` ACCEPT too (-2.3%). REGRESSION rows:
`editor_startup` `peak_ws_mb` 687 to 730 MB (+6.0%; see below), `level`
`main_ms_p50` template_release 2.543 to 2.721 ms (+7.0%), the
`micro_engine` dict hits on editor (`dict_sname_hit_256` +7%,
`dict_i64_hit_16` +9%), `hashmap_variant_{hit,miss}_{1,16}` template
+11% to +32%, `ahashmap_sname_insert_16` +9%, gdbench Dictionary rows
(+1% to +4%) and `string_manipulation` rows (+6% to +13%). The
`editor_startup` peak reads 683-687 MB for the control in all four engine
series of 03-10 and 624-731 MB for the previous build and the
candidates, so the reading looks two-valued across binaries rather than
caused by this macro; under the frozen rule it still counts, and the
other rows fail the series on their own. **Counts:** no ALLOC-INCREASE or
INCREASE row, as expected.

**Conditions.** Source `f26a9de41f` (bench binaries built in 03-10
Task 1; the runner tree carried this plan's kb edits and the
`MICRO_HEADERS` line), previous `71b2819fec`, BASE empty, control the
plain `bench` build of the same source. MSVC toolset 14.51.36231 (micro
`cl` 19.51.36260), Visual Studio 18.11.0, i9-14900K, BIOS 1.K0, microcode
0x12b, Windows build 26100.9711, power plan
`fe1217fb-3f66-46bf-adc6-e48c27825f80` (core parking off), Game Mode on,
bench CPUs 0xfffc. 2026-11-22, 19:10-22:15 UTC, PC idle, Inventory and
Compatibility Appraisal service stopped. Default `--max-load`; bench CPUs
1.9-6.2% busy at the start of each series; no series refused. Effective
clocks 3594-4164 MHz (micro), 4114-4443 MHz (engine). Clock-flagged rounds:
only some warm-up rounds (round 0, discarded) of the micro series; no
measured round flagged in any series. Micro: 11 rounds after the warm-up
pair; engine: 11 rounds per workload, 54 workload rounds per series, none
flagged.

**Layout sentinel (amendment B).** 12 of the 14 MSVC micro series moved 4
to 16 of the 256 control rows; only `rapid` and the xxHash check read 0.
Every candidate except `rapid` therefore has no MSVC micro evidence, and
its micro gate is decided by GCC and Clang (03-11).

**Outcome: FAIL (engine)** (micro: no evidence on MSVC). Rejected on
MSVC, with the two targets faster: a later candidate that keeps the
StringName pointer hash and mixes pointer keys (or limits the multiply to
HashMap) is the variant worth measuring, named here, not built.

# Results (GCC, Clang)

Not measured (user decision 2026-11-23): acceptance needs every compiler,
so an MSVC rejection is final.

# Decision (final)

**Rejected**, tier: FAIL (engine): both targets faster, 38 REGRESSION rows; micro no evidence (layout sentinel).

Rejected on MSVC (Phase 3); code kept, off by default, revised in Phase 3.1 (ALLOC-03, HASH-08, HASH-09).

# Rules stated before measuring (Phase 3.1, MSVC)

Written before the first Phase 3.1 series of the revised hash (03.1-05) and
not changed after it starts. Candidate `tkh2`: `FORK_BACKEND_TABLE_KEY_HASH=1`
with `hash_table_pointer()` (HASH-08). The control is the plain `bench`
variant of the same source (every macro 0), the previous side
`02ed552e67`. Rows are judged against the effective floor, the larger of
the A/A and layout floors in `devtools/bench/floors.json`
([benchmark protocol](/tooling/benchmark-protocol.md), "Layout-noise
floor").

**Micro gate, run first:**

```
python devtools/bench/bench.py micro --name tkh2 --defines "FORK_BACKEND_TABLE_KEY_HASH=1"     --prev 02ed552e67 --out devtools/out/bench/p31-micro-tkh2
```

- **Gate:** no `*_ptr_*` row reads REGRESSION against the same-source
  control, the 1M `ahashmap_ptr_*` rows that read +125% to +250% in Phase 3
  included, and `live_bytes` unchanged on every row. A REGRESSION or a
  changed `live_bytes` is FAIL (gate).
- **Layout sentinel:** as the protocol says. With k above 0 the series is
  repeated once (`--out` with a `-2` suffix); if the repeat also reads k
  above 0, the MSVC micro result is "no evidence (layout sentinel k1, k2)",
  neither PASS nor FAIL, and the engine series still runs. Both sentinel
  lines are recorded here.

**Engine series, only after the gate passes (or reads no evidence):**

```
python devtools/bench/bench.py compare --skip-build --name tkh2 --defines "FORK_BACKEND_TABLE_KEY_HASH=1"     --prev 02ed552e67 --target scene:reparent:10000,scene:script:10000 --workloads all     --out devtools/out/bench/p31-tkh2
python devtools/bench/bench.py verdict --series devtools/out/bench/p31-tkh2     --rows scene:reparent:10000@editor,scene:script:10000@template_release
```

| Target row (`frame_ms_p50`) | A/A floor | Layout floor | Effective floor | Phase 3 reading |
| --- | --- | --- | --- | --- |
| `scene:reparent:10000@editor` | 3.13% | 6.06% | 6.06% | -7.5% |
| `scene:script:10000@template_release` | 1.79% | 10.53% | 10.53% | -3.8% |

- **Pass:** `verdict` prints PASS: one target row reads ACCEPT and no row
  of the series (time and `peak_ws_mb`, every workload, editor and
  template_release) reads REGRESSION or an unjudged token. Any
  `ALLOC-INCREASE` is a FAIL: the hash changes no allocation.
- **Repeat:** a series that refuses, or that has more than a fifth of its
  rounds clock-flagged, is repeated once; the repeat is the reading.
- **Outcomes:** PASS, FAIL (gate), FAIL (engine), or **rejected, within
  noise** when both targets read WITHIN-NOISE (the -3.8%
  `scene:script:10000` gain of Phase 3 is inside its 10.53% effective
  floor, so only the reparent row can carry a pass). No default changes in
  `fork_backends.h`.
- **Reading the explanations (03.1-05):** a lookup row or a `ctl_*` row is
  "layout" when its |median difference| is within the row's effective
  floor and "real" otherwise. The `ctl_*` controls-first diagnostic decides
  the C runtime heap hypothesis (third-party rows moving with heap state,
  not with the hash).

# Results (Phase 3.1, MSVC)

**Micro gate** (`devtools/out/bench/p31-micro-tkh2`, the frozen command):
`LAYOUT-SENTINEL: 0 of 256 control rows moved`, so no repeat was needed and
the micro rows are evidence. All 1065 rows read WITHIN-NOISE, the 246
`*_ptr_*` rows included; `live_bytes` and `allocs` read NO-INCREASE on every
row (unchanged). **Gate: PASS.** The 1M AHashMap pointer rows that read
+125% to +250% in Phase 3 are now faster than the control:
`ahashmap_ptr_hit_1048576` 26.9 to 21.0 ns (-22.7%, 11 wins of 11, floor
14.8%), `_miss_` -13.3%, `_erase_` -14.8%, `_insert_` -5.1%, `_churn_`
-7.6% (they get the regression rule only, so they read WITHIN-NOISE).

**Engine** (`devtools/out/bench/p31-tkh2`, the frozen command): `verdict`
prints

```
FAIL devtools\out\bench\p31-tkh2: REGRESSION in gdbench/gdbench_dictionary.benchmark_insert_int_100k time_ms editor, gdbench/gdbench_dictionary.benchmark_insert_int_1k time_ms editor, gdbench/gdbench_dictionary.benchmark_insert_string_1k time_ms editor, gdbench/gdbench_dictionary.benchmark_insert_vector2_1k time_ms editor, gdbench/gdbench_dictionary.benchmark_iterate_vector2_1k time_ms editor, scene:script:10000 frame_ms_p50 editor
UNJUDGED scene:instance:10000 frame_ms_p50 editor: RE-MEASURE-AA
UNJUDGED scene:instance:10000 peak_ws_mb editor: RE-MEASURE-AA
UNJUDGED scene:instance:10000 frame_ms_p50 template_release: RE-MEASURE-AA
UNJUDGED scene:instance:10000 peak_ws_mb template_release: RE-MEASURE-AA
```

| Target row (`frame_ms_p50`) | Control to candidate | Wins | Effective floor | Token |
| --- | --- | --- | --- | --- |
| `scene:reparent:10000@editor` | 0.066 to 0.063 ms, -4.55% | 10/11 | 6.06% | WITHIN-NOISE |
| `scene:script:10000@template_release` | 1.231 to 1.121 ms, -8.85% | 11/11 | 10.53% | WITHIN-NOISE |

For information: `scene:reparent:10000@template_release` -7.69% (11/11,
floor 11.11%), `scene:instance:10000@template_release` -4.49% (5/5,
unjudged, see below).

REGRESSION rows (6, all time, all editor; 0 wins each):

| Row | Control to candidate | Effective floor (A/A, layout) |
| --- | --- | --- |
| `scene:script:10000` `frame_ms_p50` editor | 1.440 to 1.542 ms, +7.14% (0/11) | 6.96% (1.16%, 6.96%) |
| gdbench `gdbench_dictionary.benchmark_insert_int_100k` | 8.496 to 8.948 ms, +6.84% (0/5) | 4.95% (4.95%, 4.84%) |
| gdbench `gdbench_dictionary.benchmark_insert_int_1k` | 6.680 to 7.149 ms, +7.41% (0/5) | 5.24% (2.60%, 5.24%) |
| gdbench `gdbench_dictionary.benchmark_insert_string_1k` | 8.937 to 9.377 ms, +5.19% (0/5) | 4.42% (0.97%, 4.42%) |
| gdbench `gdbench_dictionary.benchmark_insert_vector2_1k` | 7.196 to 7.617 ms, +5.79% (0/5) | 5.17% (0.87%, 5.17%) |
| gdbench `gdbench_dictionary.benchmark_iterate_vector2_1k` | 3.157 to 3.427 ms, +8.24% (0/5) | 8.10% (2.34%, 8.10%) |

The previous build reads within +1.01% of the control on each of these
rows, so they are not the layout move the previous build shows. The
Dictionary rows are Variant-keyed HashMaps whose keys are not pointers, so
the pointer hash cannot reach them directly; the series cannot tell why
they slowed. `scene:script:10000` editor is the same workload whose
template_release row is 8.85% faster.

- **Unjudged:** the four `scene:instance:10000` rows ran n = 5, not 11.
  The cold round's first editor processes of the previous build (5.75 s)
  and the candidate (6.67 s) took longer than the 3 s cheap limit
  (`CHEAP_S`), so the planner made the workload costly; the stored floors
  are n = 11, hence RE-MEASURE-AA. Both binaries had not run since they
  were built in 03.1-03 (the control, run before, took 1.54 s; Phase 3
  series took 1.2-1.8 s). The FAIL comes first in `verdict`'s order, so
  the outcome does not depend on these rows.
- **Peak memory:** no `peak_ws_mb` row reads REGRESSION; gdbench peaks
  +0.12% editor, -0.01% template_release (floors 1.25%, 0.29%).
- **Counts:** 1166 rows NO-INCREASE, no ALLOC-INCREASE; the four level
  rows are COUNT-NONDETERMINISTIC with ranges overlapping the control's
  (editor `fly_allocs` 693,194-693,200 against 693,185-693,198), as in
  every series. The hash changes no allocation, as the rule expects.

**Conditions.** Source `b4467f5bff` (binaries from 03.1-03, measured with
`--skip-build`), previous `02ed552e67` (worktree build), control the plain
`bench` variant of the same source. MSVC toolset 14.51.36231 (micro `cl`
19.51.36260), Visual Studio 18.11.0, i9-14900K, BIOS 1.K0, microcode
0x12b, Windows build 26100.9711, power plan
`fe1217fb-3f66-46bf-adc6-e48c27825f80` (core parking off), Game Mode on,
bench CPUs 0xfffc, default `--max-load`, no `MIMALLOC_*` variable set.
2026-11-26 UTC, PC idle: micro 04:08-04:15 (bench CPUs 6.4% busy at the
start; the first two start attempts refused at 11.7-15.2% while the disk
optimizer service `defragsvc` ran), engine 04:16-04:37 (3.2%). Engine
effective clocks 3968-4507 MHz; `CLOCK rounds [0, 1, 8]` flagged: the
discarded cold round and 2 of the 11 measured rounds (18%, not more than a
fifth). Counted over all 12 rounds, the cold round included, it is 3 of 12
(25%), the count 03.1-02 used, so the series was repeated once (below). The
micro runner records no clocks. Planned 26.9 minutes.

**Repeat** (`devtools/out/bench/p31-tkh2-2`, the same command, 05:17-05:38
UTC; its first start at 05:13 refused at 10.4% bench-CPU load, log
`p31-tkh2-2-refused.log`, nothing measured; 7.5% busy at the real start).
`verdict` prints

```
FAIL devtools\out\bench\p31-tkh2-2: REGRESSION in gdbench/array.benchmark_packed_float64_array time_ms editor, gdbench/gdbench_dictionary.benchmark_insert_int_1k time_ms editor, gdbench/gdbench_dictionary.benchmark_insert_string_1k time_ms editor, gdbench/gdbench_dictionary.benchmark_insert_vector2_1k time_ms editor, micro_engine/dict_sname_hit_4096 ns_per_op editor, scene:script:10000 frame_ms_p50 editor
```

No row is unjudged: `scene:instance:10000` planned 1.45 s and n = 11 (see
[the first-start mistake](/mistakes/first-start-of-new-exes-planned-n5.md)).
Targets: `scene:reparent:10000@editor` 0.066 to 0.064 ms (-3.03%, 11/11,
floor 6.06%, WITHIN-NOISE), `scene:script:10000@template_release` 1.233 to
1.127 ms (-8.64%, 11/11, floor 10.53%, WITHIN-NOISE). REGRESSION rows (6,
all editor time, 0 wins each): `scene:script:10000` +7.38% (6.96%),
`gdbench_dictionary.benchmark_insert_int_1k` +6.58% (5.24%),
`_insert_string_1k` +5.57% (4.42%), `_insert_vector2_1k` +6.60% (5.17%),
`array.benchmark_packed_float64_array` +9.43% (8.49%) and micro_engine
`dict_sname_hit_4096` +6.75% (6.65%). Four of the six are the first
series' rows again; its `insert_int_100k` (+1.05%) and
`iterate_vector2_1k` (+6.84%, floor 8.10%) read WITHIN-NOISE here. The
previous build reads within +0.9% of the control on every one. Peaks:
gdbench +0.04% and +0.02%, no `peak_ws_mb` REGRESSION. Counts: 1166
NO-INCREASE, the four level rows COUNT-NONDETERMINISTIC as before.
Effective clocks 4245-4584 MHz; `CLOCK rounds [9]`: 1 of 11 measured
rounds. Either count reads the same outcome.

**Outcome: FAIL (engine)**, in the first series and in the repeat.
Rejected on MSVC (final: acceptance needs every compiler). The micro gate
passed and the 1M AHashMap pointer rows are fixed; in the engine both
targets are within their effective floors (the template_release
`scene:script:10000` gain of 8.6-8.9% repeats in both series but is inside its
10.53% layout floor) and six editor rows regress, `scene:script:10000`
editor and the gdbench Dictionary inserts in both series.

# Decision (Phase 3.1)

**Rejected** on MSVC, tier: FAIL (engine) in the tkh2 series and its
repeat. An MSVC rejection is final, so GCC and Clang are not measured.
`hash_table_key()` keeps the byte hash of String and CharString keys;
StringName and pointer keys use `HashMapHasherDefault`'s output again, as
upstream does. The `[Hashing] Table keys` test keeps the former 0-branch
expectations, unconditional; the spread test pinned only the deleted mix
and went with it.

Code: last at `8129fdd89f`, deleted in Phase 3.1.
