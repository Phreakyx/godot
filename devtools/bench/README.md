# Benchmark runner

`bench.py` builds same-source benchmark binaries through `devtools/build/build.ps1 -Bench`
(on Linux `scons`, see below),
checks the machine (power plan, core parking, idle compilers, bench-CPU load, one runner at a
time), runs every workload pinned to P-cores 1-7 with one discarded cold round and alternating
reversed rounds, and judges each candidate against one shared same-source control with the A/A
and layout floors and a sign test. A series is one or more candidates plus that control; no other
commit is built. Outputs go to `devtools/out/bench/<series>/`: `raw.csv` and `meta.json` at the
root, `summary.csv` and `counts.csv` per candidate in `<series>/<name>/`.

The rules, the machine checks and what each run records are in
[the benchmark protocol](../../kb/tooling/benchmark-protocol.md). Read it before measuring.

```
python devtools/bench/bench.py check
python devtools/bench/bench.py fetch
python devtools/bench/bench.py aa --workloads scene:instance:10000 --builds editor,template_release --write-floors
python devtools/bench/bench.py compare --candidate x1=FORK_BACKEND_X=1 --candidate x2=FORK_BACKEND_X=2 \
    --target scene:churn:10000 --workloads scene:churn:10000,scene:instance:10000
python devtools/bench/bench.py micro --aa --write-floors
python devtools/bench/bench.py aa --layout 1 --workloads all --write-floors
python devtools/bench/bench.py micro --aa --layout 1 --write-floors
python devtools/bench/bench.py micro --candidate x1=FORK_BACKEND_X=1 --candidate x2=FORK_BACKEND_X=2
python devtools/bench/bench.py profile --workload scene:instance:10000 --build template_release
python devtools/bench/bench.py compare --build-only --candidate x1=FORK_BACKEND_X=1 \
    --target script:script --workloads all
python devtools/bench/bench.py compare --base-defines "FORK_BACKEND_A=1" --candidate x1=FORK_BACKEND_X=1 \
    --target script:script --workloads all
python devtools/bench/bench.py verdict --series devtools/out/bench/<series>/x1 --rows script:script@template_release
python devtools/bench/bench.py compare --reference 7c97c297793ce4711679491d34693a5719a79ebe     --candidate x1=FORK_BACKEND_X=1 --target script:script --workloads all
python devtools/bench/test_bench.py
```

- `--candidate NAME=DEFINES` (compare and micro, repeatable) adds a candidate: NAME (lowercase
  letters, digits and `_`, unique, not `control`, `aa`, `build`, `counters`, `editor_cache`,
  `editor_startup`, `editor_project`, `official`, `b<6 hex>`, or `layout1` to `layout3` except as
  `layoutK=FORK_LAYOUT_PAD=K`, the layout twin itself, which smoke runs use) is
  its label, its `build.ps1 -Variant` and binary `bench.<NAME>` (micro: its build directory); the
  space-separated macros after the first `=` are its defines (`upstream=FORK_BACKEND_ALLOCATOR=0`).
  Round 1 runs the candidates in the order given, then the control; even rounds run the reverse.
  Each candidate is judged against the control as if it ran alone and gets its own block
  (`CANDIDATE <name>: <defines>`), `summary.csv` and `counts.csv` in `<series>/<name>/`.
- `compare --reference <40-hex sha>` adds official Godot as the side `official`: `git worktree
  add` of that commit in `devtools/out/bench/wt/<sha7>` (`custom.py` copied in), built there with
  the same `build.ps1 -Bench` flags (`-SourceRoot`), run before the control in every round
  (`<candidates>, official, control`), and never judged: no floor, no verdict, its cold round never
  changes the round plan (its seconds count in the budget). `<series>/official/summary.csv` has
  rule `info`, verdict `INFO` and `ratio` (its median / the control's) per row. It has no tests
  build: `micro_engine` reads `n/a (official: no tests/fork)`; a workload whose official cold
  process fails is skipped on official for the rest of the series and reads `n/a (official:
  <reason>)` (`NA official <spec> <build>: <reason>`, `meta.json` `reference_na`). The official
  allocation counts read n/a (no `fork/alloc_count` monitor).
- `--pck LABEL=PATH` (aa and compare, repeatable) gives one side its own level `.pck`; the control
  editor exports one only for the sides without. `override.cfg` is written next to every `.pck`
  used; `meta.json` `level` records per label the path, sha256, size and `exported_by` (the
  editor exe, or `--pck`).
- `compare --build-only` builds what the series needs and prints one `BUILT <label> <binary>` line
  per binary, without measuring or the load and clock checks (the disk check stays).
  `--base-defines` (compare and micro) builds the control as variant `b<6 hex of the SHA-1 of the
  sorted macros>` with the baseline macros and every candidate with them plus its own; a macro the
  candidate also sets takes the candidate's value (`merge_defines`), so each side gets one define
  per macro.
  `aa --build-only` builds the control and the twin the same way.
  `verdict --series <series>/<name>` reads one candidate's `summary.csv` and `counts.csv`, in this order: no listed
  `<workload>@<build>` accept-rule row, or any row reading REGRESSION: FAIL (exit 1); the listed
  rows all judged and none ACCEPT: FAIL (exit 1); any row without a usable floor (INCOMPLETE,
  NO-FLOOR, RE-MEASURE-AA, NO-LAYOUT-FLOOR): `UNJUDGED` (exit 3); else PASS (exit 0); no
  `summary.csv`: exit 2. Then it prints the unjudged and increased-count rows. A `--rows` entry
  without `@` is refused. `verdict --rule allocator` reads the allocator rule (user decision
  2026-12-02, `kb/project/mimalloc-allocator.md`): only `template_release` rows of `scene`,
  `script`, `level` and `bullets` are judged (not `scene:instance:100000` or
  `scene:churn:100000`), the others are counted in one `INFO` line; an in-scope `peak_ws_mb` row
  fails (`MEMORY-CAP`) only above +15%.
- A measured process that times out leaves `<series>/stalls/<round>-<build>-<label>-<workload>.txt`:
  its last 200 output lines, then on Linux every thread's comm, state, wchan and syscall (from
  `/proc/<pid>/task`) and, when gdb is on PATH, `gdb -p <pid> -batch -ex "thread apply all bt"`
  (own 60 s timeout; a ptrace refusal is kept as text), read before the same kill as before. Windows
  keeps the output only. `raw.csv`'s reason reads `timeout (after BENCH): <dump>` or
  `timeout (before BENCH): <dump>`. There is no engine-side stall watchdog.
- Layout floors: `aa --layout K` (K = 1, 2 or 3) measures the control against layout twin K, the
  same source built with `FORK_LAYOUT_PAD=K` (variant `layoutK`, binary `bench.layoutK`), which
  links a never-called pad of 16*K bytes before the engine code (`core/os/memory.cpp`). `micro
  --aa --layout K` does the same for the harness (`FORK_LAYOUT_PAD_MICRO=K`, build directory
  `layoutK`). With `--write-floors` they write only `layout|<workload>|<case>|<metric>|<build>|<compiler>`
  keys (floor: the largest absolute paired difference; bias: the absolute median paired
  difference; variants: the twins merged so far). A second twin merges into the key by max when n
  and the machine fields match, else it replaces the entry. `compare` and `micro` judge every row
  against the larger of its A/A and layout floors; a missing layout floor reads `NO-LAYOUT-FLOOR`.
  `summary.csv` has `aa_floor`, `layout_floor` and `floor` (the one judged).
- The map check of a twin relinks with a map file: `build.ps1 -Bench -Target template_release
  -LinkFlags /MAP` (plus `-Variant layout1 -Defines "FORK_LAYOUT_PAD=1"` for the twin).

- Workloads (judged metrics, class and build types in the protocol's "Workloads"):
  `scene:<scenario>:<count>` (`workloads/scene.gd`), `script:<nodes|script|instance>`
  (`workloads/script.gd`), `gdbench` (`workloads/gdbench.gd`: the godot-benchmarks subset and
  `workloads/gdbench_dictionary.gd`, one item per case `gdbench/<file stem>.<method>`) and
  `editor_startup` (editor only, on a per-binary copy of `misc/large_world_test_project`, with a
  per-binary cache directory, `editor_cache/<label>` in the series directory, as `LOCALAPPDATA`
  or `XDG_CACHE_HOME`; a sample that rebuilt the doc cache fails as `doc cache regenerated`) and
  `level` (`workloads/real_level.gd` on the Godot TPS demo: load, instancing, main-thread and
  render-thread CPU per frame along a fixed camera path; windowed on Vulkan, so close GPU-heavy
  programs first) and `bullets` (`workloads/bullets.gd`: a bullet hell of about 4,850 Area2D bullets
  with a GDScript each, 85 instanced and freed per frame, windowed on Vulkan in
  `misc/scene_bench_project`; `frame_ms_p50` and `peak_ws_mb` judged, p99, max, render and physics
  CPU and `alive_min` information only; below 4,500 alive it fails).
- `level` and `bullets` also write `<series>/threads.csv` (BENCH-18, information only): per
  process the CPU ms of the groups `main`, `render`, `physics`, `WorkerThreadPool` and `other`
  over the driver's measured window, read from outside the engine (Windows: Toolhelp32 and
  `GetThreadTimes`; Linux: `/proc/<pid>/task`), so the official binary gets it too; `render` and
  `physics` are the driver's main-thread timers, parts of `main`. The end of the series prints one
  `INFO THREADS <spec> <build> <label>: ...` line each (median over the rounds); a process without
  a usable window prints `THREADS <spec> <label> r<n>: no window`. `level` adds `frame_ms_p50`,
  `frame_ms_p99`, `frame_ms_max`, `main_ms_p99` and `main_ms_max` as `INFO` metrics.
- `fetch` fetches the pinned third-party sources (`PINS` in `bench.py`: godot-benchmarks
  `ff8e67af1e`, MIT; tps-demo `a82f15448e`, MIT code and CC-BY 3.0 assets, 470 MB; the micro
  controls unordered_dense v5.3.3 MIT, gtl v1.3.1 Apache-2.0, emhash v1.3.0 MIT and the Boost
  1.92.0 archive BSL-1.0) into `devtools/out/bench/src/` and refuses a checkout whose HEAD is not
  the pin, or an archive whose size or sha256 is not the pin. A `gdbench` or
  `level` series fetches what it needs too.
- A `level` series first imports the fetched demo with the control editor bench build and exports
  `devtools/out/bench/<series>/tps-demo.pck` with `override.cfg` next to it (about 570 MB per
  series; delete old series directories). Every binary runs that `.pck` with `--main-pack`, except
  a side given its own with `--pck`.
- `micro` builds `micro/containers_bench.cpp` per side with MSVC from the tree (`--aa`: control
  and a second control build; else every `--candidate` with its defines, then the control) and runs the case matrix in one process per sample (about 12 s): HashMap,
  AHashMap, HashSet, RBMap, RBSet with `i64`, `ptr` and `str` keys and ops `insert`, `hit`,
  `miss`, `erase`, `churn`, `iterate`, `copy`; List, Vector and LocalVector; N = 0 to 1048576;
  plus `ctl_*` rows of eight third-party maps (unordered_dense, Boost flat and node, gtl flat and
  btree, emhash8, `std::map`, `std::unordered_map`), fetched by `fetch` into
  `devtools/out/bench/src/` and never tracked. Left out to keep one process under 15 s: `copy` at
  N = 1048576 for every container, and every RBMap and RBSet `str` case at N = 1048576; `hit` and
  `churn` at N = 0 do not apply (no key to find or erase). A comparison prints
  `LAYOUT-SENTINEL <name>: <k> of <n> control rows moved` per candidate (control rows beyond their
  floor) and every run prints `RATIO` to the fastest matching control. Micro rows never accept or reject a candidate alone.
- `micro_engine` (an `aa`/`compare` workload) runs the StringName, Variant and Dictionary cases
  the standalone harness can't link: the `[Bench]` doctest cases of
  `tests/fork/test_fork_bench_variant_keys.cpp`, skipped in every normal `--test` run, run with
  `--test --test-case=*Bench* --no-skip` on the bench tests builds (`build.ps1 -Tests -Bench`,
  binary `bin/godot.windows.<target>.x86_64.bench[.<variant>].tests.exe`), n = 11, one process
  of about 12 s per sample. Each case is the item `micro_engine/<case>` (`ns_per_op` judged,
  `allocs` counted); operations and checksum must repeat in every process. Runs on editor and template_release
  (`tests=yes` builds for both). `micro_engine:<name>` runs only the cases whose name holds
  `<name>` (`--test-case=*Bench*<name>*`).
- Since Phase 3.3 the control is allocator value 1 (mimalloc), and upstream's allocator is
  measured as `--candidate upstream=FORK_BACKEND_ALLOCATOR=0`.
- `--skip-build` reuses the binaries in `bin/`; `--rounds` fixes n; `--budget` is the minutes of measurement
  allowed (default 30); `--floors` is the floors file (default `devtools/bench/floors.json`).
- Linux (CachyOS, `bench_linux.py`): the same commands with `python3`, `--compiler gcc|clang`
  (default `gcc`; part of every floor key), builds with `scons` as in CUSTOM_BUILD.md "Build
  (Linux)" plus the bench options (Clang adds `use_llvm=yes linker=lld`; binaries
  `bin/godot.linuxbsd.<target>.x86_64[.llvm].bench[.<variant>][.tests]`). `check` also reads the
  governor, EPP, boost, sched_ext, the compiler hold and `perf_event_paranoid`, and prints the
  fix command for each wrong one (it never runs sudo). `aa` and `compare` take `--counters`: one
  `perf stat` pass per binary and workload after the timed rounds, printed and written to
  `summary.csv` next to the medians, never judged. `profile` records with `perf record` and
  converts with `devtools/profile/perf_to_tsv.py`. Needs `perf` (`sudo pacman -S --needed perf`).

  ```
  python3 devtools/bench/bench.py check --compiler gcc
  python3 devtools/bench/bench.py aa --workloads all --compiler gcc --write-floors --counters
  python3 devtools/bench/bench.py aa --workloads all --compiler clang --write-floors --counters
  python3 devtools/bench/bench.py micro --aa --compiler clang --write-floors
  python3 devtools/bench/bench.py profile --workload scene:instance:10000 --compiler gcc
  ```

  A CPU without the hybrid `cpu_core` PMU (the i5-4590 low-end profile) benches on the online
  CPUs minus the core holding the lowest CPU (CPUs 1-3 on 4 cores); see the protocol's "Low-end
  profile".
- `profile` samples one workload on the existing bench control exe (never builds) and writes its
  TSV, `analyze.py` summary and family shares to `devtools/out/bench/profile/<series>/`; see
  [profiling](../profile/README.md). `--variant NAME` profiles `bench.NAME` (`bench.NAME.tests`
  for a tests-build workload) instead and records it in `meta.json`.
