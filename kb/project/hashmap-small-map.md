---
type: Finding
title: Small-map HashMap without an index (HASH-07 candidate)
description: HashMap behind FORK_BACKEND_HASHMAP_SMALL (default 0, every map with elements has its index; the value is the threshold, 1 to 16, first 8, alternative 4) - a map of at most threshold elements allocates no hash and element arrays and finds keys by walking its element list with the Comparator; the index is built from the list when an insert passes the threshold or reserve() asks for more, kept when erases take the map back below it, dropped by clear(). Nodes never move, so pointers and insertion order hold; sizeof(HashMap) unchanged. Built and pinned, alone and with every other Phase 3 candidate. MSVC (provisional): threshold 8, FAIL (engine), 68 REGRESSION rows; micro no evidence. Phase 3 final: rejected; code kept, off by default, revised in Phase 3.1. Phase 3.1 profile: reading OTHER, the insert_16 cost (+97% after the whole micro suite, +13% with the dict_i64 cases alone) follows the heap state, not the list scan or the index rebuild. Phase 3.1 design (user decision 2026-11-26): variant-out, Variant keys (Dictionary) never take the small path, the other key types keep it at threshold 8; pins follow the built threshold; candidate smallr built and contract-tested, rules frozen before its series. Phase 3.1 MSVC (smallr): micro gate PASS, engine FAIL (11 REGRESSION rows; dict_i64_insert_16 and dict_variant_insert_16 still +82% and +85% in template_release), rejected on MSVC; HASH-09 not met. Phase 3.1 final: rejected, code deleted (last at 8129fdd89f); the threshold pins stay, fixed at 8 elements of upstream growth.
tags: [core, containers, hashmap, small-map, phase-3]
status: stable
generated: { by: claude_code/claude-opus-5-5, at: 2026-11-22T00:00:00Z }
sources:
  - id: hashmap
    resource: ../../core/templates/hash_map.h
    title: _small_find, _small_append, _small_build_index and the small branches of the lookups, insert, erase, replace_key, reserve, clear and copy (the candidate part removed in Phase 3.1, last at 8129fdd89f)
  - id: switch
    resource: ../../core/templates/fork_backends.h
    title: FORK_BACKEND_HASHMAP_SMALL (default 0) (the candidate part removed in Phase 3.1, last at 8129fdd89f)
  - id: pins
    resource: ../../tests/fork/test_fork_hash_contracts.cpp
    title: The threshold pins (FORK_SMALL_THRESHOLD_FOR_TESTS, fixed at 8 since Phase 3.1; it followed FORK_BACKEND_HASHMAP_SMALL before)
---

# Design

- **Switch:** `FORK_BACKEND_HASHMAP_SMALL` in `core/templates/fork_backends.h`.
  0 is upstream: a map allocates its index (`_hashes` and `_elements`) on the
  first insert. A value from 1 to 16 is the threshold. 8 is the first value;
  4 is the alternative.
- **No index at or below the threshold.** `_elements == nullptr` means there
  is no index. `get`, `getptr`, `has`, `find`, `operator[]`, `insert`, `erase`
  and `replace_key` then walk the element list from `_head_element` and
  compare keys with the map's `Comparator`. They do not compute a hash. A
  pointer, integer or StringName key costs one compare per element. A String
  key costs a length check and then a memcmp.
- **The index is built from the list.** An insert that would make the map
  larger than the threshold allocates the arrays at `_capacity_idx`, grown
  until `size + 1` fits under `MAX_OCCUPANCY`. It then puts every list node
  in with `_insert_element(_hash(key), node)`, and the insert continues on
  the normal index path. No node is moved or reallocated, so element
  pointers and the insertion order do not change.
- **Hysteresis.** An erase on a map that has an index keeps the index
  (upstream's erase, unchanged). The map goes back to having no index only
  through `clear()`.
- **`reserve(n)`** with `n` above the threshold builds the index right away,
  sized by the reserved capacity. That includes `HashMap(n)` and the
  initializer-list constructor. Upstream defers that allocation to the first
  insert. With `n` at or below the threshold, only the capacity index is
  set.
- **`clear()`** frees the index and keeps `_capacity_idx`, so the next index
  is built at the old size, with no chain of resizes. Upstream keeps the
  arrays and clears them with `memset`.
- **Copies.** The copy constructor and copy assignment reserve
  `min(source capacity, threshold)` when the source has no index, so a copy
  of a small map is small too. The assignment's "nothing to copy" test reads
  `_size`, because a small map has elements and no index. A move takes the
  null arrays with the list.
- **`debug_get_hash()`, `debug_get_element()`** return 0 and an empty
  iterator for a map without an index.
- **Layout:** there are no new members, so `sizeof(HashMap)`, the Dictionary
  and GDExtension sizes and the C# layout asserts do not change. The pool
  (`FORK_BACKEND_HASHMAP_POOL`), power-of-two capacity
  (`FORK_BACKEND_HASH_POW2`) and the table-key hashes work unchanged on both
  sides of the threshold. `_small_build_index()` goes through
  `_capacity_of()` and `_hash()`. HASH-02 (`FORK_BACKEND_HASHMAP_SLOTS`) was
  never built, see the [slot array](/project/hashmap-slot-array.md).
- **HashMap only.** AHashMap and HashSet have no per-element node, so the
  pointer-stability question of HASH-07 does not apply to them. Their
  dense-array scan stays an optional sub-candidate that has not been built.

# Semantics to watch

Below the threshold a key matches on `Comparator` alone. Upstream matches on
the stored hash and then the comparator. The two agree whenever the hasher
and comparator agree, which a hash table already requires:
`HashMapComparatorDefault` and `HashMapHasherDefault` normalize the same
float cases (NaN, -0.0). `StringLikeVariantComparator` (Dictionary) checks
the Variant type first, and String and StringName hash alike. A custom
comparator that is true for keys with different hashes would find more keys
below the threshold than above it. There is no such pair in the tree.

Expensive comparators (Variant keys that hold Arrays or Dictionaries, long
String keys with a shared prefix) cost up to threshold full compares on a
miss, where upstream usually rejects on the 32-bit hash. That is what the
`str` rows of the micro measure.

# How 03-10 decides the value

- Compare `small8` (`FORK_BACKEND_HASHMAP_SMALL=8`) with its same-source
  control on the `hashmap_tiny_*` rows and the `hashmap_*_{hit,miss,insert,churn,copy}`
  rows up to N = 16, for `live_bytes` and `allocs` as well as time.
- If `hashmap_tiny_ptr_hit_8` reads REGRESSION and the 1, 2 and 3 rows do
  not, measure 4 (`small4`).
- If the `str` rows (`hashmap_str_hit_16` and below) read REGRESSION and the
  pointer and integer rows win, leave String keys out of the small path
  (`std::is_same_v` on the key type) and record that. Do not lower the
  threshold for every key type.

# Tests

The pins in `tests/fork/test_fork_hash_contracts.cpp` cross
`FORK_SMALL_THRESHOLD_FOR_TESTS` (8), so they cross 8 and 4 in every build,
the control included:

- Growth past the threshold one insert at a time, with int, int64 and String
  keys. After every insert each earlier `getptr()` pointer is unchanged, the
  iteration order and the iterated value addresses match, and the next key
  is absent.
- Erasing back down to 2 elements, then inserting again, with a front
  insert. A copy of a small map and a copy of a large one keep the order.
- `reserve(threshold + 10)` on an empty map, `HashMap(n)`, and the
  initializer list.
- Erase of the head, the tail and a not-yet-visited element during
  iteration below the threshold, then `replace_key()` and `remove(it)`.
- `clear()` past the threshold, then inserts below and past it again.

The node-memory pin reads `cleared == empty` with the macro set: a
one-element map has no index. A scratch model check, not committed, ran
random insert, front insert, `operator[]`, erase, `replace_key`, `remove`
during iteration, `clear`, `reserve`, copy, assignment and move against a
`std::vector` model, with the default hasher, a constant hasher and a
four-value hasher. It checked every pointer after every step, for the
values 0, 1, 4, 8 and 16, with the pool, with every Phase 3 macro on, and
with `DEV_ENABLED`. A planted relink bug failed it.

Test results (MSVC 2026-11-22). `--test` passed on the control, `small8` and
`allhash`, which has every Phase 3 macro on (1595, 1595 and 1597 cases).
The Fork cases passed in the dev `small8` and dev `allhash` builds, and the
public hash outputs pin and the layout cases passed in all of them. The
first `small8` build stopped at an MSVC internal compiler error (C1001,
access violation) in `modules/enet/enet_multiplayer_peer.cpp`. The same
object compiled cleanly on the next run with no source change, and so did
`allhash`, which compiles the same code with more macros on. A repeat gets
a retry before anything is changed in the code.

# Rules stated before measuring (MSVC)

Written before the first 03-10 series and not changed after it starts.
BASE is the provisional MSVC baseline of ALLOC-02, which is empty (no macro,
[decision](/project/alloc-vs-pool.md)). The control is therefore the plain
`bench` variant of the same source, and the previous side is `71b2819fec`.
Each series has one threshold on top of BASE and nothing else (D-08).

**Micro gate (D-10), run first, for both thresholds:**

```
python devtools/bench/bench.py micro --base-defines "" --name small8 --defines "FORK_BACKEND_HASHMAP_SMALL=8" \
    --prev 71b2819fec --out devtools/out/bench/hash-micro-small8
python devtools/bench/bench.py micro --base-defines "" --name small4 --defines "FORK_BACKEND_HASHMAP_SMALL=4" \
    --prev 71b2819fec --out devtools/out/bench/hash-micro-small4
```

- **Threshold:** 8, unless `hashmap_tiny_ptr_hit_8` of `small8` reads
  REGRESSION while `hashmap_tiny_ptr_hit_1`, `_2` and `_3` do not. Then it
  is 4.
- **Gate, on the chosen threshold's series:** no `hashmap_tiny_*` row and
  no HashMap N 1 row (`hashmap_{i64,ptr,str}_<op>_1`) reads REGRESSION
  against the same-source control. A REGRESSION is FAIL (gate).
  `live_bytes` and `allocs` are recorded where they change. Small maps
  should drop both, because they have no index allocation. The `str` rows
  up to N 16 are recorded for the String-key question above.
- **Layout sentinel:** the entry records the
  `LAYOUT-SENTINEL: <k> of <m> control rows moved` line of each series. If
  k is above 0, the series is repeated once with the same command (`--out`
  with a `-2` suffix) and both lines are recorded. The threshold and the
  gate are then read on the repeat.

**Engine series (D-09), only for the chosen threshold, after its gate.**
`small4` is built for the engine (`compare --build-only`, then its Fork
cases) only if the threshold rule picks it.

```
python devtools/bench/bench.py compare --skip-build --base-defines "" --name <small8 or small4> \
    --defines "FORK_BACKEND_HASHMAP_SMALL=<8 or 4>" --prev 71b2819fec \
    --target scene:reparent:10000,scene:script:10000 --workloads all --out devtools/out/bench/hash-<name>
python devtools/bench/bench.py verdict --series devtools/out/bench/hash-<name> \
    --rows scene:reparent:10000@editor,scene:script:10000@template_release
```

- **Pass:** `verdict` prints PASS. That means one of the two target rows
  (`frame_ms_p50`, A/A floors 3.13% for `scene:reparent:10000@editor` and
  1.79% for `scene:script:10000@template_release`) reads ACCEPT, and no row
  of the series (time and `peak_ws_mb`, every workload, editor and
  template_release) reads REGRESSION.
- **Counts:** every `ALLOC-INCREASE` or `INCREASE` count row is explained
  in this entry, for example a `reserve()` past the threshold that
  allocates the index at once, or a `clear()` that frees the index and
  builds it again on the next insert past the threshold.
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
  PASS nor FAIL, and the micro gate is decided by GCC and Clang in 03-11. The
  threshold then falls back to its default, 8.
  The engine series still runs and its verdict is recorded. Both sentinel
  lines are recorded here.
- **String keys (C):** the "leave String keys out" option of "How 03-10
  decides the value" is not built in this window. If the `str` rows regress
  while the ptr and i64 rows win, that is recorded, and a String-key-excluded
  small map is named as a later candidate.

# Results (MSVC)

**Micro, `small8` (`FORK_BACKEND_HASHMAP_SMALL=8`):**
`LAYOUT-SENTINEL: 7 of 256 control rows moved`, repeat
`LAYOUT-SENTINEL: 5 of 256 control rows moved`: **micro: no evidence on
MSVC (layout sentinel 7, 5)**. For the record, the gated rows
(`hashmap_tiny_*` and HashMap N 1) read no REGRESSION in either run; the
tiny hits are 56% to 79% faster (`hashmap_tiny_ptr_hit_1` -77% to -79%,
`_8` -56% to -58%), but rows outside `--target` can only read REGRESSION or
WITHIN-NOISE. Counts, the same in both runs: N 1 `live_bytes` 308 to 32
and `allocs` 24576 to 8192 (`hashmap_i64_insert_1`), `hashmap_tiny_ptr_*`
`live_bytes` 3080000 to 320000 at 1 element. REGRESSION outside the gate
in both runs: `hashmap_{i64,ptr}_hit_4096` +50% to +54% and
`hashmap_{ptr,str}_miss_0` +22% to +29%.

**Micro, `small4` (`FORK_BACKEND_HASHMAP_SMALL=4`):**
`LAYOUT-SENTINEL: 12 of 256 control rows moved`, repeat
`LAYOUT-SENTINEL: 12 of 256 control rows moved`: **no evidence (12, 12)**.
No gated REGRESSION in the repeat (one in the first run); the same
`live_bytes` and `allocs` drops at 1 to 3 elements.

**Threshold:** with no readable gate the threshold falls back to its
default (amendment B): **8**. (`hashmap_tiny_ptr_hit_8` of `small8` read
faster in both runs, so the stated rule would also have kept 8.) `small4`
was not built for the engine.

**String keys (amendment C):** of the `str` rows up to N 16, only
`hashmap_str_miss_0` reads REGRESSION, and `hashmap_ptr_miss_0` does too,
so the loss is not String-specific; a String-key-excluded small map is
not indicated by these numbers.

**Engine, `small8`** (`devtools/out/bench/hash-small8`): `verdict`
prints `FAIL devtools\out\bench\hash-small8: REGRESSION in ...` (68
rows). Targets: `scene:reparent:10000@editor` 0.066 to 0.067 ms
(WITHIN-NOISE), `scene:script:10000@template_release` 1.185 to 1.114 ms
(-5.2%, floor 1.8%, **ACCEPT**); `scene:script:10000@editor` ACCEPT too
(-4.4%). REGRESSION rows: crossing the threshold, `micro_engine`
`dict_i64_insert_16` and `dict_variant_insert_16` template +144% and
+133% (45.8 to 111.3 ns), `dict_str_insert_16` editor +21%;
`hashmap_sname_copy_0` +44% (both builds), `hashmap_sname_hit_4096` +34%,
`dict_*_erase_0` and `_miss_0` +6% to +8%, `sname_from_cstr_1` +19%;
`script:script` `frame_ms_p50` editor +5.3%; gdbench Dictionary lookups
and misses (+3% to +13%), array rows on template_release (+3% to +8%) and
`string_manipulation` rows (+6% to +33%). Peak memory: WITHIN-NOISE on
every workload. **Counts:** no ALLOC-INCREASE or INCREASE row.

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
MSVC. The insert at 16 builds the index from the list once the map passes
8 elements, which is where the engine pays for the small path.

# Results (GCC, Clang)

Not measured (user decision 2026-11-23): acceptance needs every compiler,
so an MSVC rejection is final.

# Decision (final)

**Rejected**, tier: FAIL (engine) at threshold 8: scene:script ACCEPT, 68 REGRESSION rows; micro no evidence (layout sentinel).

Rejected on MSVC (Phase 3); code kept, off by default, revised in Phase 3.1 (ALLOC-03, HASH-08, HASH-09).

# Phase 3.1: where the threshold cost goes (plan)

HASH-09 asks for a small map without the threshold-crossing cost. Code
reading does not explain the Phase 3 numbers: at threshold 8 the insert of
16 does the same allocations and the same 16 hashes as upstream (capacity
23 already fits 16; the index is built once, at insert 9). The extra work
is the list scan, 0 + 1 + ... + 8 = 36 `StringLikeVariantComparator`
compares per Dictionary, each a non-inline `Variant::hash_compare`. Yet
`dict_i64_insert_16` and `dict_variant_insert_16` read +144% and +133% on
template_release and only +10% on editor, with the same code. So the cost
is located before any design is chosen
([fix before locating the cost](/mistakes/fix-before-locating-the-cost.md)).

- **Two profiles** (template_release tests builds, `bench.py profile`, the
  same pinned sampler):

  ```
  python devtools/bench/bench.py profile --workload micro_engine:dict_i64 --build template_release \
      --out devtools/out/bench/profile/p31-control
  python devtools/bench/bench.py profile --workload micro_engine:dict_i64 --build template_release \
      --variant small8 --out devtools/out/bench/profile/p31-small8
  ```

  `small8` is `FORK_BACKEND_HASHMAP_SMALL=8`, the Phase 3 threshold.
- **Functions read** (samples, control against small8): `_small_find`,
  `_small_build_index`, `_small_append`,
  `StringLikeVariantComparator::compare`, `Variant::hash_compare`, the
  HashMap insert and lookup functions (`insert`, `_insert_element`,
  `_lookup_pos`, `_resize_and_rehash`), `Memory::alloc_static` and
  `free_static`.
- **Layout reading:** the effective floors (A/A and layout,
  [benchmark protocol](/tooling/benchmark-protocol.md)) of the
  `micro_engine` `dict_*_insert_16` rows, both builds, against the Phase 3
  small8 median differences.
- **Readings, decided in this order:**
  - **LAYOUT:** the Phase 3 template_release `dict_i64_insert_16` and
    `dict_variant_insert_16` differences are within their new effective
    floors: Phase 3's data then does not show a threshold cost beyond
    layout.
  - **SCAN:** most of small8's extra samples are in `_small_find` and the
    comparator (`compare`, `hash_compare`). Design direction: no small path
    for Variant keys (Dictionary out), or a lower threshold.
  - **REBUILD:** most of the extra samples are in `_small_build_index`, the
    index inserts and the allocator. Design direction: build the index in
    one step at the threshold, or at its final capacity.
  - **OTHER:** neither holds; the profile names where the samples went.
- **The user chooses one design** from the reading (03.1-04); this step
  builds none.

# Phase 3.1: where the threshold cost goes (results)

Run 2026-11-26 on an idle PC, `bench.small8` (template_release tests,
`FORK_BACKEND_HASHMAP_SMALL=8`) and the control, both from `62b4bad7c0`.

**The two planned profiles** (`micro_engine:dict_i64`, the `dict_i64_*`
cases alone, 1 ms interval; busiest-thread samples, inclusive):

| Function | Control | small8 |
| --- | --- | --- |
| all samples | 401 | 377 |
| `_small_find` | 0 | 0 |
| `_small_build_index` | 0 | 5 |
| `_small_append` | 0 | 0 |
| `StringLikeVariantComparator::compare` | 24 | 19 |
| `Variant::hash_compare` | 24 | 19 |
| `HashMap::_insert_element` | 25 | 20 |
| `HashMap::_lookup_idx_unchecked` | 69 | 63 |
| `HashMap::_resize_and_rehash` | 17 | 13 |
| `Memory::alloc_static` | 111 | 91 |

small8 has fewer samples than the control, and the run's own
`dict_i64_insert_16` reads 67.4 ns against 89.4 ns. The cost did not show,
so two more readings were added (not in the plan):

- **Pinned series, n = 11, template_release** (`compare --skip-build --name
  small8`, effective floors). With the whole `micro_engine` suite, as
  Phase 3 ran it: `dict_i64_insert_16` 49.19 to 116.75 ns, +97.46%
  REGRESSION (floor 21.28%), `dict_variant_insert_16` +93.07% REGRESSION
  (22.70%), `dict_sname_insert_16` +63.72% REGRESSION (48.97%),
  `dict_str_insert_16` +27.97% WITHIN-NOISE (91.28%), allocation counts
  equal. With the `dict_i64` cases alone (the profile's command):
  `dict_i64_insert_16` 58.97 to 66.72 ns, +13.30%, within its floor;
  `dict_i64_insert_1` -35.25%.
- **Full-suite profiles** (`--workload micro_engine`, 100 us interval,
  about 70,000 samples each): small8 has 2,247 more samples. The scan
  (`_small_find` 109 inclusive, `Variant::hash_compare` +188) is about 13%
  of them. `_small_build_index` has 165 inclusive, but
  `_resize_and_rehash` is 617 below the control, so the rebuild path costs
  less in all. The heap calls take about 40% (`RtlAllocateHeap` +401,
  `RtlFreeHeap` +496 self) at equal allocation counts.

**Layout reading.** The Phase 3 template_release differences
(`dict_i64_insert_16` +143.7%, `dict_variant_insert_16` +133.3%) are 5.9 and
6.8 times their effective floors (21.28%, 22.70%), this run's 4.1 and 4.6
times; the
editor differences (+10.3%, +9.5%) are within theirs (22.95%, 21.21%). Not
layout.

**READING: OTHER.** Not LAYOUT (beyond the effective floors), not SCAN (the
scan is about 13% of the extra samples), not REBUILD (the rebuild path
costs less than upstream's resizes). The threshold cost depends on what
ran before: +13% when the `dict_i64` cases run alone, +97% after the rest
of the Bench suite, at the same allocation counts, with the extra samples
in the Windows heap. The likely cause is the heap state the earlier cases
leave behind for the small path's nodes and index, not the extra work;
these runs show the dependence on case order, not its mechanism. What 03.1-04 has to answer before a design:
whether a small map's cost follows the heap state (allocation sizes and
order of the element list and of the index built at insert 9), for
example by repeating the full-suite series with `FORK_BACKEND_ALLOCATOR=1`
under the small map. The user chooses the design from this (03.1-04).

# Phase 3.1 design (user decision 2026-11-26)

**Chosen: variant-out.** Variant keys never take the small path. Dictionary
and every `HashMap<Variant, ...>` keep upstream's index from the first
insert, so they never cross the threshold. Every other key type (pointer,
integer, StringName, String) keeps the Phase 3 small path at threshold 8.
The user chose it from the four options of 03.1-04 after the profile read
OTHER: "sure it seems fair to test it".

- **Why this option.** None of the four options matched the OTHER reading
  directly; variant-out was offered for SCAN. The rows that fail are all
  Dictionary rows, so all Variant-keyed. After the whole `micro_engine`
  suite they read: `dict_i64_insert_16` +97.46% and `dict_variant_insert_16`
  +93.07% (template_release, effective floors 21.28% and 22.70%), and
  `dict_sname_insert_16` +63.72% (floor 48.97%); Phase 3 read +143.7% and
  +133.3%. The rows that won are pointer keys: `hashmap_tiny_ptr_hit_1` to
  `_8`, -56% to -79% in Phase 3. They keep the small path.
- **The profile numbers it rests on.** Of small8's 2,247 extra samples in
  the full-suite profile, the list scan is about 13% (`_small_find` 109
  inclusive, `Variant::hash_compare` +188), and the Windows heap about 40%
  (`RtlAllocateHeap` +401, `RtlFreeHeap` +496 self) at equal allocation
  counts. The cost depends on what ran before: +13.30% with the `dict_i64`
  cases alone. Variant-out removes the scan and the build from the list for
  Dictionary maps. Whether the heap share goes with them is not known: the
  pointer, integer and String small maps that run before the `dict_*` cases
  still allocate their nodes without an index. The heap-state question of
  the results section was not measured in 03.1-04 (no series ran); the
  03.1-05 series reads the outcome.
- **Code** (`core/templates/hash_map.h`): `_SMALL_PATH` is
  `!std::is_same_v<TKey, Variant>`. Every small branch (the lookups,
  `insert()`, `operator[]`, `erase()`, `replace_key()`, `reserve()`,
  `_copy_capacity()`) sits inside `if constexpr (_SMALL_PATH)`, so a
  Variant-keyed map compiles to upstream's code. `clear()` frees the index
  only on the small path; a Variant-keyed map keeps its index and clears it
  with `memset`, as upstream does. `fork_backends.h` says that Variant keys
  never take the small path. Defaults are unchanged (every macro 0).
- **What it does not change.** The other key types still cross the
  threshold at full cost. The Phase 3 REGRESSION rows outside the gate
  (`hashmap_{i64,ptr}_hit_4096` +50% to +54%, `hashmap_{ptr,str}_miss_0`
  +22% to +29%) are not Variant keys; this design does not address them,
  and the micro gate below reads them.
- **HASH-09 reading:** variant-out avoids the crossing for Variant keys
  rather than making it cheaper. Dictionary and every `HashMap<Variant, ...>`
  never take the small path; the other key types still cross at full cost.
  The user's decision, 2026-11-26: "sure it seems fair to test it". Whether
  HASH-09 counts as met is judged by the 03.1-05 series.
- **IN-04 (03-REVIEW).** In small-map mode, `reserve(n)` and `HashMap(n)`
  with `n` above the threshold build the index at once, at the reserved
  capacity. Upstream allocates the same arrays on the first insert. Once a
  map holds an element, its memory reads as upstream's.

**Pins** (`tests/fork/test_fork_hash_contracts.cpp`, 03-REVIEW WR-02):
`FORK_SMALL_THRESHOLD_FOR_TESTS` is `FORK_BACKEND_HASHMAP_SMALL`, or 8 when
the macro is 0, so the pins follow the built threshold and pin upstream's
growth in the control. New cases:

- Maps of T-1, T, T+1 and T+3 elements (int, String and Variant keys,
  filled with `insert()` and `operator[]`) keep the order and every address
  recorded at insertion. Re-inserting the first, the middle and the last
  key with `insert()`, a front insert and `operator[]` keeps the size, the
  position and the address.
- A Dictionary holds `"a"` and `&"a"` as one key, keeping the first key's
  type, at every size from 1 to T+3.
- `check_small_growth<Variant>()`.
- In the node-memory pin (debug builds), a one-element `HashMap<Variant, int>`
  keeps its index through `clear()` in every build.

The `clear()` pin past the threshold now computes its expected keys from
the threshold instead of a fixed list.

Test results (MSVC 2026-11-26, candidate `smallr`,
`FORK_BACKEND_HASHMAP_SMALL=8` with Variant keys out). `[Fork][Backends]`
prints `FORK_BACKEND_HASHMAP_SMALL=8`. `*Fork*` passes in the editor bench
tests build (100 cases, 7532 assertions), the template_release bench tests
build (94, 7443) and the dev (`DEV_ASSERT`) tests build (100, 7532). Full
`--test` on the editor bench tests build: 1597 passed, 0 failed, 9
skipped. The default tests build (macro 0) passes the same 100 `*Fork*`
cases and 1597 in all, so the new pins also pin upstream's growth at 8.
Every default in `fork_backends.h` is still 0. The pins were written with
the design and run first in the default build, where the design compiles
away; they were not run against the Phase 3 small path at 8, where the
Variant node-memory pin would fail by design.

# Rules stated before measuring (Phase 3.1, MSVC)

Written before the first Phase 3.1 series of the revised small map
(03.1-05) and not changed after it starts. Candidate `smallr`:
`FORK_BACKEND_HASHMAP_SMALL=8` with the variant-out design (HASH-09). The
control is the plain `bench` variant of the same source (every macro 0),
the previous side `02ed552e67`. Rows are judged against the effective
floor, the larger of the A/A and layout floors in
`devtools/bench/floors.json` ([benchmark protocol](/tooling/benchmark-protocol.md),
"Layout-noise floor"). Start every new `smallr`, control and previous exe
once before the first series, so the round planner does not read a cold
first start.

**Micro gate, run first:**

```
python devtools/bench/bench.py micro --name smallr --defines "FORK_BACKEND_HASHMAP_SMALL=8" \
    --prev 02ed552e67 \
    --target micro/hashmap_tiny_ptr_hit_1,micro/hashmap_tiny_ptr_hit_2,micro/hashmap_tiny_ptr_hit_3,micro/hashmap_tiny_ptr_hit_8 \
    --out devtools/out/bench/p31-micro-smallr
```

| Target row (`ns_per_op`) | A/A floor | Layout floor | Effective floor | Phase 3 reading |
| --- | --- | --- | --- | --- |
| `micro/hashmap_tiny_ptr_hit_1` | 7.23% | 15.16% | 15.16% | -77% to -79% |
| `micro/hashmap_tiny_ptr_hit_2` | 12.61% | 13.09% | 13.09% | faster |
| `micro/hashmap_tiny_ptr_hit_3` | 7.19% | 12.46% | 12.46% | faster |
| `micro/hashmap_tiny_ptr_hit_8` | 6.44% | 13.14% | 13.14% | -56% to -58% |

- **Gate:** no `hashmap_*` row (the `hashmap_tiny_*` rows included) reads
  REGRESSION against the same-source control, and the four tiny hit rows
  read ACCEPT (the small-map wins kept). A REGRESSION, or a tiny hit row
  that does not read ACCEPT, is FAIL (gate). `live_bytes` and `allocs` are
  recorded where they change; small maps should drop both.
- **Layout sentinel:** as the protocol says. With k above 0 the series is
  repeated once (`--out` with a `-2` suffix). If the repeat also reads k
  above 0, the MSVC micro result is "no evidence (layout sentinel k1, k2)",
  neither PASS nor FAIL, and the engine series still runs. Both sentinel
  lines are recorded here.

**Engine series, only after the gate passes (or reads no evidence):**

```
python devtools/bench/bench.py compare --skip-build --name smallr --defines "FORK_BACKEND_HASHMAP_SMALL=8" \
    --prev 02ed552e67 --target scene:reparent:10000,scene:script:10000 --workloads all \
    --out devtools/out/bench/p31-smallr
python devtools/bench/bench.py verdict --series devtools/out/bench/p31-smallr \
    --rows scene:reparent:10000@editor,scene:script:10000@template_release
```

| Row | A/A floor | Layout floor | Effective floor | Phase 3 reading |
| --- | --- | --- | --- | --- |
| `scene:reparent:10000@editor` (`frame_ms_p50`, target) | 3.13% | 6.06% | 6.06% | 0.066 to 0.067 ms, within noise |
| `scene:script:10000@template_release` (`frame_ms_p50`, target) | 1.79% | 10.53% | 10.53% | -5.2% |
| `micro_engine` `dict_i64_insert_16@template_release` | 19.38% | 21.28% | 21.28% | +143.7% |
| `micro_engine` `dict_i64_insert_16@editor` | 18.08% | 22.95% | 22.95% | +10.3% |
| `micro_engine` `dict_variant_insert_16@template_release` | 21.55% | 22.70% | 22.70% | +133.3% |
| `micro_engine` `dict_variant_insert_16@editor` | 17.08% | 21.21% | 21.21% | +9.5% |
| `micro_engine` `dict_sname_insert_16@template_release` | 16.70% | 48.97% | 48.97% | +63.7% (03.1-02 series) |
| `micro_engine` `dict_sname_insert_16@editor` | 14.34% | 180.11% | 180.11% | not recorded |
| `micro_engine` `dict_str_insert_16@template_release` | 90.97% | 91.28% | 91.28% | +28.0% (03.1-02 series) |
| `micro_engine` `dict_str_insert_16@editor` | 17.27% | 17.37% | 17.37% | +21% |

- **Pass:** `verdict` prints PASS: one target row reads ACCEPT and no row
  of the series (time and `peak_ws_mb`, every workload, editor and
  template_release) reads REGRESSION or an unjudged token. That includes
  the threshold-crossing cost: no `micro_engine` `dict_*_insert_16` row
  and no `micro_engine` `hashmap_variant_*` row of either build reads
  REGRESSION.
- **Counts:** every `ALLOC-INCREASE` or `INCREASE` count row is explained
  in this entry (for example a `reserve()` past the threshold that builds
  the index at once, or a `clear()` that frees the index and builds it
  again past the threshold), or it is a FAIL.
- **Repeat:** a series that refuses, or that has more than a fifth of its
  rounds clock-flagged, is repeated once; the repeat is the reading. The
  fifth is counted over the measured rounds and again over every round
  with the cold one; either count above a fifth calls for the repeat.
- **Outcomes:** PASS, FAIL (gate), FAIL (engine), or **rejected, within
  noise** when both targets read WITHIN-NOISE (Phase 3's -5.2% on
  `scene:script:10000@template_release` is within its 10.53% effective
  floor now). No default changes in `fork_backends.h`.

# Results (Phase 3.1, MSVC)

**Micro gate** (`devtools/out/bench/p31-micro-smallr`, the frozen command):
`LAYOUT-SENTINEL: 0 of 256 control rows moved`, so no repeat was needed
and the micro rows are evidence. The four tiny hit rows read ACCEPT, 11
wins of 11 each:

| Target row (`ns_per_op`) | Control to candidate | Effective floor | Token |
| --- | --- | --- | --- |
| `micro/hashmap_tiny_ptr_hit_1` | 5.32 to 1.08 ns, -79.69% | 15.16% | ACCEPT |
| `micro/hashmap_tiny_ptr_hit_2` | 4.48 to 1.13 ns, -75.00% | 13.09% | ACCEPT |
| `micro/hashmap_tiny_ptr_hit_3` | 4.25 to 1.27 ns, -70.06% | 12.46% | ACCEPT |
| `micro/hashmap_tiny_ptr_hit_8` | 5.30 to 2.23 ns, -56.89% | 13.14% | ACCEPT |

No `hashmap_*` row reads REGRESSION; the tiny build rows are 28.6% to
66.8% faster (regression rule, so WITHIN-NOISE). **Gate: PASS.** Of the
1065 rows, 1060 read WITHIN-NOISE, 4 ACCEPT and 1 REGRESSION, outside the
gate's family: `micro/ahashmap_i64_copy_256` 0.713 to 0.880 ns, +23.77%
(0 wins of 11, floor 19.73%). AHashMap is `a_hash_map.h`, which the
candidate does not touch (`FORK_BACKEND_HASHMAP_SMALL` is read only in
`hash_map.h`). The candidate's 0.880 ns matches the control of the tkh2
micro series (0.856 ns); this series' control (0.713) and previous build
(0.648, -8.81%; 0.858 in the tkh2 series, same source) are the ones that
moved, so the row reads as a code-layout state of this build, not the
small map. Counts: every `live_bytes` and `allocs` row reads NO-INCREASE;
43 rows drop, all small maps: one-element maps 308 to 32 live bytes and
24,576 to 8,192 allocations for the copies and inserts, the tiny pointer
rows 3,080,000 to 320,000 bytes (`_1`) and 5,320,000 to 2,560,000 (`_8`).

**Engine** (`devtools/out/bench/p31-smallr`, the frozen command):
`verdict` prints

```
FAIL devtools\out\bench\p31-smallr: REGRESSION in gdbench/signal.benchmark_emission_params_10 time_ms template_release, micro_engine/dict_i64_insert_16 ns_per_op template_release, micro_engine/dict_sname_insert_1 ns_per_op template_release, micro_engine/dict_str_miss_1 ns_per_op template_release, micro_engine/dict_str_miss_256 ns_per_op template_release, micro_engine/dict_variant_hit_256 ns_per_op template_release, micro_engine/dict_variant_insert_1 ns_per_op template_release, micro_engine/dict_variant_insert_16 ns_per_op template_release, micro_engine/dict_variant_miss_16 ns_per_op template_release, micro_engine/dict_variant_miss_256 ns_per_op template_release, micro_engine/hashmap_sname_copy_0 ns_per_op template_release
```

No row is unjudged (`scene:instance:10000` planned 1.45 s and n = 11).

| Row | Control to candidate | Wins | Effective floor | Token |
| --- | --- | --- | --- | --- |
| `scene:reparent:10000@editor` (target) | 0.065 to 0.065 ms, +0.00% | 4/11 | 6.06% | WITHIN-NOISE |
| `scene:script:10000@template_release` (target) | 1.237 to 1.097 ms, -10.93% | 11/11 | 10.53% | ACCEPT |
| `dict_i64_insert_16@template_release` | 49.9 to 105.4 ns, +82.18% | 1/11 | 21.28% | REGRESSION |
| `dict_i64_insert_16@editor` | 52.4 to 54.1 ns, +3.52% | 3/11 | 22.95% | WITHIN-NOISE |
| `dict_variant_insert_16@template_release` | 51.8 to 110.0 ns, +85.41% | 1/11 | 22.70% | REGRESSION |
| `dict_variant_insert_16@editor` | 58.8 to 57.5 ns, -2.61% | 6/11 | 21.21% | WITHIN-NOISE |
| `dict_sname_insert_16@template_release` | 70.2 to 120.6 ns, +68.56% | 3/11 | 48.97% | WITHIN-NOISE (8 losses, k = 9) |
| `dict_sname_insert_16@editor` | 67.7 to 66.9 ns, -0.10% | 6/11 | 180.11% | WITHIN-NOISE |
| `dict_str_insert_16@template_release` | 68.8 to 66.7 ns, -0.44% | 7/11 | 91.28% | WITHIN-NOISE |
| `dict_str_insert_16@editor` | 71.3 to 71.6 ns, +4.67% | 4/11 | 17.37% | WITHIN-NOISE |

For information: `scene:reparent:10000@template_release` -3.92% (9/11,
floor 11.11%), `scene:script:10000@editor` +0.00% (5/11).

REGRESSION rows (11, all template_release time; the previous build's
reading against the same control in the last column):

| Row | Control to candidate | Losses | Effective floor | Previous |
| --- | --- | --- | --- | --- |
| `micro_engine` `dict_i64_insert_16` | 49.9 to 105.4 ns, +82.18% | 10/11 | 21.28% | +0.95% |
| `micro_engine` `dict_variant_insert_16` | 51.8 to 110.0 ns, +85.41% | 10/11 | 22.70% | +3.51% |
| `micro_engine` `dict_variant_insert_1` | 268.9 to 1042.1 ns, +275.73% | 10/11 | 125.39% | -1.36% |
| `micro_engine` `dict_sname_insert_1` | 146.1 to 1009.9 ns, +618.97% | 9/11 | 85.98% | +0.70% |
| `micro_engine` `hashmap_sname_copy_0` | 1.54 to 2.11 ns, +33.09% | 10/11 | 3.27% | -0.05% |
| gdbench `signal.benchmark_emission_params_10` | 170.7 to 192.8 ms, +11.41% | 5/5 | 5.96% | +2.65% |
| `micro_engine` `dict_str_miss_1` | 9.05 to 10.79 ns, +19.76% | 11/11 | 12.84% | +20.59% |
| `micro_engine` `dict_str_miss_256` | 11.75 to 12.86 ns, +9.57% | 10/11 | 3.92% | +11.68% |
| `micro_engine` `dict_variant_hit_256` | 15.50 to 16.68 ns, +6.38% | 10/11 | 4.45% | +14.11% |
| `micro_engine` `dict_variant_miss_16` | 7.23 to 8.86 ns, +21.13% | 11/11 | 15.92% | +26.56% |
| `micro_engine` `dict_variant_miss_256` | 6.78 to 8.50 ns, +27.51% | 11/11 | 16.58% | +36.30% |

- **The Dictionary inserts still slow down, with Variant keys out.** Every
  Dictionary and `HashMap<Variant, ...>` in the candidate compiles to
  upstream's code, yet `dict_i64_insert_16` and `dict_variant_insert_16`
  read +82% and +85% (Phase 3: +144% and +133%), and the one-element
  inserts `dict_variant_insert_1` and `dict_sname_insert_1` read +276% and
  +619%. The previous build reads within 3.5% of the control on these
  four rows, so they are not the layout move the previous build shows. The
  editor rows of the same cases are within noise. The cost is no longer in
  the Dictionary's own code; it fits the Windows heap share the 03.1-02
  profile found (about 40% of the extra samples, at equal allocation
  counts) after the other key types' small maps ran, but this series does
  not measure that and cannot tell it from layout.
- **Five rows are the control's.** On `dict_str_miss_1`, `_miss_256`,
  `dict_variant_hit_256`, `_miss_16` and `_miss_256` the previous build
  reads +11.7% to +36.3% against the same control, as slow as or slower
  than the candidate: the control is the fast one there. By the rule they
  are REGRESSION all the same.
- **`hashmap_sname_copy_0`** (+33.09%, previous -0.05%) copies an empty
  `HashMap<StringName, ...>`, which goes through the small path's
  `_copy_capacity()`; it is the candidate's code.
- **No `hashmap_variant_*` row** of either build reads REGRESSION (the
  largest is `hashmap_variant_miss_1@template_release` +10.70%, floor
  34.09%).
- **Peak memory:** no `peak_ws_mb` row reads REGRESSION. `editor_startup`
  reads 683.4 to 598.8 MB (-12.42%, 5 wins of 5) and its `wall_ms` -5.73%
  (within its 6.58% floor); gdbench -0.17% and +0.05%, level -0.46% and
  -0.01%.
- **Counts:** 1166 rows NO-INCREASE, no ALLOC-INCREASE, so the count rule
  needs no explanation. The four level rows are COUNT-NONDETERMINISTIC as
  in every series, with the candidate's ranges below the control's: editor
  `load_allocs` 1,102,002-1,102,028 against 1,124,455-1,124,482 (-2.0%),
  template_release 1,066,794-1,066,820 against 1,089,222-1,089,236.

**Conditions.** Source `087cbaae20` (binaries built from it before the
commit, so they print `b4467f5bf`; measured with `--skip-build`), previous
`02ed552e67` (worktree build), control the plain `bench` variant of the
same source. MSVC toolset 14.51.36231 (micro `cl` 19.51.36260), Visual
Studio 18.11.0, i9-14900K, BIOS 1.K0, microcode 0x12b, Windows build
26100.9974 (the floors and the earlier 03.1-05 series: 26100.9711; only
the monthly update revision changed, which the protocol and `_major_os()`
do not count, so no floor is re-measured), power plan
`fe1217fb-3f66-46bf-adc6-e48c27825f80` (core parking off), Game Mode on,
bench CPUs 0xfffc, default `--max-load`, no `MIMALLOC_*` variable set.
2026-12-02 UTC, PC idle: micro 12:33-12:40 (bench CPUs 7.1% busy at the
start), engine 12:40-13:01 (5.7%). Every side's editor and
template_release console exe was started once with `--version` before the
series. Engine effective clocks 3622-3942 MHz over the measured rounds
(4320 MHz in the cold round), 7-15% below the earlier 03.1-05 series;
`CLOCK rounds [0, 6]` flagged: 1 of 11 measured rounds (9%), 2 of 12 with
the cold round (17%), neither above a fifth, so no repeat. Planned 24.7
minutes; the level plan read 16.96 s per process because the previous
editor's first level run took 17 s (load 2198 ms) in the cold round, the
first level start after the PC was off; level is costly at either value,
so n did not change.

**Outcome: FAIL (engine).** Rejected on MSVC (final: acceptance needs
every compiler). The micro gate passed and
`scene:script:10000@template_release` reads ACCEPT, but 11 rows regress,
among them the threshold-crossing rows the pass rule names
(`dict_i64_insert_16` and `dict_variant_insert_16`, template_release).
**HASH-09 on MSVC: not met.** Variant-out took the Dictionary maps off
the small path, and the `dict_*_insert_16` rows still regress by +82% and
+85% in template_release.

# Decision (Phase 3.1)

**Rejected** on MSVC, tier: FAIL (engine) in the smallr series; HASH-09
is not met. An MSVC rejection is final, so GCC and Clang are not measured.

Kept as a finding: with variant-out every Dictionary and
`HashMap<Variant, ...>` compiles to upstream's code, yet
`dict_i64_insert_16` and `dict_variant_insert_16` still read +82% and
+85% in template_release. This fits the heap-state reading of the 03.1-02
profile: the small path in the other maps changes the Windows heap state
that Dictionary then allocates in. A future small-map design has to be
judged on the allocation pattern it leaves behind, not only on its own
lookups.

`hash_map.h` is upstream's text again apart from the byte hash of String
keys (`hash_table_key()` in `_hash()`). The threshold pins in
`tests/fork/test_fork_hash_contracts.cpp` stay with
`FORK_SMALL_THRESHOLD_FOR_TESTS` fixed at 8: they pin element pointers,
order, erase, copy, `reserve()` and `clear()` across 8 elements of
upstream's growth. The node-memory case checks upstream's behavior alone
(a cleared map keeps its index), for int and Variant keys.

Code: last at `8129fdd89f`, deleted in Phase 3.1.
