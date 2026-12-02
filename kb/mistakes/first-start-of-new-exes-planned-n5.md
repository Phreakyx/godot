---
type: Mistake
title: The first start of never-run bench exes made a cheap workload costly
description: In the first Phase 3.1 tkh2 engine series the cold round's first scene:instance:10000 processes of the previous build and the candidate, never run since they were built, took 5.7 and 6.7 s instead of about 1.5 s. The planner reads the slowest cold process, so the workload went over the 3 s cheap limit, ran n = 5 instead of 11, and its four rows read RE-MEASURE-AA against the n = 11 floors. Start every new bench exe once before a series.
tags: [mistake, benchmark, windows]
status: stable
generated: { by: claude_code/claude-opus-5-5, at: 2026-11-26T05:25:00Z }
sources:
  - id: bench
    resource: ../../devtools/bench/bench.py
    title: the round plan, costly() and plan_rounds() with CHEAP_S = 3.0
  - id: series
    resource: ../../devtools/out/bench/p31-tkh2/raw.csv
    title: round 0 wall_s of scene:instance:10000 (gitignored)
---

# What happened

03.1-05 ran `compare --skip-build --name tkh2 ...` on binaries built in
03.1-03 and never started since. In the cold round (round 0, discarded)
the first `scene:instance:10000` editor process of the previous build took
5.75 s and the candidate's 6.67 s; the control, which had run before, took
1.54 s, and every later process about 1.4 s. `bench.py` plans each
workload's rounds from the slowest cold process (`cold_s` is the max), so
the workload read 6.67 s, over `CHEAP_S` (3 s), and ran n = 5. Its floors
are stored at n = 11, so its four rows read RE-MEASURE-AA and the series
has unjudged rows. The verdict still read FAIL from other rows, so the
outcome did not change. The repeat, with the same exes now started once,
planned 1.45 s and n = 11.

# Why

The first start of a new exe pays for things later starts do not: Windows
loads and checks the new image (the antivirus scan of a new file, the
image and its DLLs read from disk). The cold round exists to absorb that
for the measurements, but the round plan is made from the cold round
itself, so a slow first start still changes n.

# Rule

- Before a series on binaries that have not run since they were built,
  start each bench exe once (for example a `--version` run of every side's
  editor and template_release console exe), then run the check and the
  series.
- A `PLAN` line whose `s/process` is far above the same workload's earlier
  series is a first-start effect, not the workload: read the cold round's
  `wall_s` in `raw.csv` before trusting the plan.
- A `--version` start loads the image, not the project's files. In the
  smallr series (2026-12-02, the first series after the PC was off) every
  exe had been started that way and `scene:instance:10000` planned 1.45 s
  and n = 11, but the previous editor's first level run still took 17 s
  (load 2198 ms against about 520 ms). Level is costly at any of these
  values, so n did not change; a cheap workload that reads project files
  would need a warm-up run of the workload itself.
