---
type: Mistake
title: Deleting the previous build's objects made the next build-only run rebuild it
description: After the PREV worktree's objects were deleted to free disk, bench.py compare --build-only (without --skip-build) rebuilt the unchanged previous build from scratch in all four kinds, about 30 minutes and 19 GB. Delete only the objects of binaries that will not be built again, or pass --skip-build for sides that are already built.
tags: [mistake, build, benchmark, disk]
status: stable
generated: { by: claude_code/claude-opus-5-5, at: 2026-11-26T06:05:00Z }
sources:
  - id: bench
    resource: ../../devtools/bench/bench.py
    title: run_series() builds every side for every kind unless --skip-build
---

# What happened

03.1-02 deleted the objects of the PREV worktree (`devtools/out/bench/wt/02ed552/bin/obj`,
19 GB) and kept its exes, so `--skip-build` still worked. 03.1-03 then ran
`compare --build-only --name tkh2 ...` to build the new candidate. That
command builds every side (previous, candidate, control) for every kind
(editor and template_release, plain and tests), and SCons found no objects
for the previous side, so it compiled the unchanged previous source four
times from scratch: about 30 minutes of the session and the 19 GB again.

# Why

`--build-only` does not skip sides that already have an exe: it runs SCons
for each, and SCons rebuilds whatever objects are missing. The exes alone
are enough to measure, not to build.

# Rule

- Deleting a side's objects is fine when it will only be measured
  (`--skip-build`), not when a later `--build-only` or a series without
  `--skip-build` will name it again.
- Before a `--build-only` run, check that the previous side's objects
  exist; if they were deleted, plan for the rebuild time and disk (about
  30 minutes and 19 GB on MSVC) or keep them until the phase's last build.
