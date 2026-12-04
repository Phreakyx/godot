---
type: Finding
title: Build times (measured), for estimates
description: Measured wall times of full builds, with their conditions, so plans estimate from numbers. First entry, i9-14900K CachyOS, GCC 16.2.1 full LTO, -j32 - three template_release bench builds (control, alloc1, official 4.8-rc1) from scratch in 11 min 17 s, about 3-4 min each; the Phase 3.3 hand-off had guessed 1.5-3 h for the whole build step. Phase 3.3 extension: six more GCC trial builds in 21 min (2:40-3:51 each); MSVC (no LTO) bench variants 5-6 min for the editor and 4-4.5 min for template_release from scratch, 1-1.5 min with objects in place.
tags: [build, linux, gcc, msvc, lto, estimates, phase-3.3]
status: stable
generated: { by: claude_code/claude-opus-5-5, at: 2026-12-03T12:50:00Z }
sources:
  - id: bench-linux
    resource: ../../devtools/bench/bench_linux.py
    title: Linux bench build command (scons -j<cpu count>, the bench options)
  - id: linux-build
    resource: /project/linux-build.md
    title: Linux builds, tests and smoke on CachyOS (machine and setup)
---

# Rule

Estimate a build from a row below with the same machine, compiler, LTO
mode and target. With no matching row, say the estimate is unmeasured,
and add the row once the build has run. Read the time from SCons's own
`INFO: Time elapsed` line (one per build) and the start from the log, never
from when someone remembers starting it.

# Measurements

| Date | Machine | Compiler, LTO | Target and options | Jobs | Compiled | Time |
| --- | --- | --- | --- | --- | --- | --- |
| 2026-12-03 | i9-14900K, CachyOS (kernel 7.3.7-2-cachyos), ext4 | GCC 16.2.1 20261122, full LTO (`production=yes`) | `template_release`, bench options, fork at `259e8050e2`, `FORK_BACKEND_ALLOCATOR=1` (alloc1) | 32 | 2646 files | 4 min 06 s |
| 2026-12-03 | same | same | `template_release`, bench options, official 4.8-rc1 `7c97c29779` in its worktree | 32 | 2521 files | 3 min 04 s |
| 2026-12-03 | same | same | `template_release`, bench options, fork at `259e8050e2` (control) | 32 | 2646 files | 3 min 59 s |
| 2026-12-03 | same | same | `template_release`, bench options, one more variant (`FORK_BACKEND_ALLOCATOR=1 MI_DEFAULT_ARENA_EAGER_COMMIT=0`, own objects) | 32 | every file | 3 min 46 s |
| 2026-12-03 | same | same | `template_release` control, already up to date (SCons scan, no compile or link) | 32 | none | 8 s |
| 2026-12-03 | same | same | `template_release`, bench options, a fresh worktree (no objects), vendored allocator swapped for a local test | 32 | every file | 3 min 09 s |
| 2026-12-03 | same | same | `template_release`, the same worktree, one more variant (layout twin, own objects) | 32 | every file | 3 min 09 s |
| 2026-12-04 | same | same | `template_release`, bench options, fork at `a7f1062b6c`, control (objects from the last build, so an LTO relink) | 32 | 5 files | 2 min 40 s |
| 2026-12-04 | same | same | `template_release`, the same, A/A twin `aa` (own objects) | 32 | 2647 files | 3 min 49 s |
| 2026-12-04 | same | same | `template_release` control, already up to date | 32 | none | 8 s |
| 2026-12-04 | same | same | `template_release`, layout twin `layout1` (own objects) | 32 | 2647 files | 3 min 51 s |
| 2026-12-04 | same | same | `template_release`, `alloc1` (`FORK_BACKEND_ALLOCATOR=1 MI_DEFAULT_ARENA_EAGER_COMMIT=0`, own objects) | 32 | 2647 files | 3 min 47 s |
| 2026-12-04 | same | same | `template_release`, `mi2` (`FORK_BACKEND_ALLOCATOR=2 MI_DEFAULT_ARENA_EAGER_COMMIT=0`, own objects) | 32 | 2647 files | 3 min 13 s |
| 2026-12-04 | same | same | `template_release`, control variant `b589817` (`FORK_BACKEND_ALLOCATOR=0`, own objects) | 32 | 2647 files | 3 min 44 s |

Conditions:

* One `bench.py compare --build-only --compiler gcc --builds template_release`
  call (Phase 3.3, plan 09, Part A) built the three in turn; 11 min 17 s
  from its start to the last `BUILT` line, runner and worktree included.
* Bench options: `debug_symbols=yes disable_path_overrides=no
  extra_suffix=bench[.<variant>] cppdefines=FORK_ALLOC_COUNTERS=1[,...]`;
  `scons -j<os.cpu_count()>`, 32 on this CPU.[^bench-linux]
* Every file compiled: no ccache, no SCons cache (no "Retrieved" line),
  and the control's objects from the last Linux build were out of date.
  The official build compiles fewer files (no fork modules).
* The LTO link was not timed on its own: it is inside each row.
* Output size, for disk and transfer estimates: about 1 GB per binary
  with `debug_symbols=yes` (fork 1.06 GB, official 0.97 GB); the i5 run
  tarball with four binaries and the level `.pck` (569 MB) is 4.7 GB.
* The 2026-12-04 rows are the Phase 3.3 extension's Linux trial (plan
  03.3-14): its run script built the six in 21 min from its start
  (2:40-3:51 each, SCons's own lines, log
  `devtools/out/bench/p33t-linux/p33t-gcc-build.log`, gitignored). Other
  single builds of the same session took 3:09-4:02 and an up-to-date
  build 8-10 s; each variant is about 3-4 GB of objects and binary.
* Logs: the two worktree rows have their SCons logs with the Phase 3.3
  i9 GCC results (`devtools/out/bench/p33-i9gcc/spot/mi2-build.log` and
  `mi2-layout2-build.log`,
  gitignored); the other rows come from the build output on the CachyOS
  install, which was not copied to Windows.

# Measurements (MSVC)

Phase 3.3 extension trial (plan 03.3-13), i9-14900K, Windows build
26100.9974, MSVC toolset 14.51.36231 (Visual Studio 18.11.0), no LTO
(`production=yes`), bench options (`debug_symbols=yes
disable_path_overrides=no extra_suffix=bench.<variant>[.tests]`,
`cppdefines=FORK_ALLOC_COUNTERS=1 FORK_BACKEND_ALLOCATOR=<value>`), source
`a7f1062b6c`, built one after another by `bench.py compare --build-only`
through `build.ps1 -Bench` on 2026-12-03, 12 builds in 46 min
(17:32-18:18 UTC). Times from
`devtools/out/bench/p33t-state/build-times-msvc.txt` (gitignored):

| Variant | editor | editor tests | template_release | template_release tests |
| --- | --- | --- | --- | --- |
| `alloc1` (value 1; its objects from the 03.3-04 series in place) | 1 min 31 s | 1 min 07 s | 58 s | 54 s |
| `mi2` (value 2, a new variant: every file) | 5 min 12 s | 5 min 37 s | 3 min 49 s | 4 min 13 s |
| control `b589817` (value 0, a new variant: every file) | 5 min 14 s | 5 min 41 s | 4 min 14 s | 4 min 35 s |

So a new MSVC bench variant takes about 5-6 min for the editor and about
4-4.5 min for template_release on this machine; one whose objects exist
takes about 1-1.5 min. The push gate's plain editor build of 03.3-16
(objects of the previous plain build in place) took 1 min 30 s by
SCons's line.

# Not measured yet

Linux editor builds (GCC full LTO, Clang ThinLTO), the tests and dev
builds, MSVC builds of the plain (non-bench) variants from scratch, and
any build on the i5-4590 (4 cores, 4 threads).
Do not scale the i9 rows to other machines by core count; measure them.

# Why this page exists

The Phase 3.3 i5 hand-off guessed 1.5-3 h for its build step (the three
GCC full-LTO builds with the update, checkout and tarball) and 1-1.5 GB
for the tarball; the builds took 11 min and the tarball is 4.7 GB.
Plans that budget machine time should cite a row here.
