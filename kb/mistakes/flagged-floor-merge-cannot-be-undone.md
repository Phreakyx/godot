---
type: Mistake
title: A clock-flagged --write-floors run raised floors that a repeat could not lower
description: Layout floors merge by max over twins and runs, so a clock-flagged engine A/A that wrote its floors could not be undone by repeating it; the merge had to be reverted by hand. Copy floors.json before every --write-floors run. The clock flag itself is biased by the suite's round mix.
tags: [mistake, benchmark, floors, layout, msvc]
status: stable
generated: { by: claude_code/claude-opus-5-5, at: 2026-11-25T19:30:00Z }
sources:
  - id: floors
    resource: ../../devtools/bench/floors.json
    title: The floors as data
  - id: bench
    resource: ../../devtools/bench/bench.py
    title: clock_flags() and the layout floor merge
---

# What happened

- 03.1-02, layout twin K=2: `aa --skip-build --layout 2 --workloads all
  --write-floors` ran with 7 of 11 rounds clock-flagged (more than 5% off
  the median clock) and wrote its floors. The rule says such a run is
  repeated, but `bench.py` keeps the max of the stored and the new layout
  floor, so a clean repeat can only raise floors, never take back the
  flagged run's. The merge was undone by hand from the flagged file and
  the pre-run state.
- The repeat was flagged again (5 of 12 rounds; Windows idle maintenance
  started `defragsvc` as it ended) and was undone from a copy taken before
  it; the third run passed (rounds 0 and 1 flagged). K=3 also needed one
  repeat (8 of 12 flagged).

# Why

- **Max-merge.** Layout floors are the max over twins, so a run's
  contribution is not separable once written.
- **The clock flag compares unlike rounds.** `clock_flags()` takes one
  median over all rounds, but rounds 0-5 also run the n = 5 workloads
  (gdbench, level, editor_startup) and read 5-10% higher effective clocks
  than rounds 6-11. When the median falls between the two groups, rounds
  on both sides are flagged although nothing throttled: the flagged K=3 run
  had higher clocks in rounds 1-5 (4155-4254 MHz) than the run that
  passed (3950-4071 MHz), with the same clocks in rounds 6-11.

# Rule

- Before every `--write-floors` run, copy `devtools/bench/floors.json`
  (for example `devtools/out/bench/p31-floors-before-<run>.json`). A run to
  be repeated is undone by restoring that copy first, then the repeat runs.
- Check the flagged rounds against the round mix before blaming the
  machine: a split at round 6 is the workload mix, a slow decline is heat
  or background load (look for `defragsvc`, CompatTelRunner and other idle
  maintenance with `Get-Counter '\Process(*)\% Processor Time'`).
- A fix in `bench.py` (median per round mix) is deferred; until then the
  "more than a fifth of the rounds" rule applies as written.

# Seen again (03.1-02, purge sweep, 2026-11-26)

All ten `compare` runs of the purge sweep (S0 to S4, each run and its
repeat) were flagged on 5 to 12 of 12 rounds: with `gdbench` (n = 5) in
the workloads, rounds 0-5 read 3.4-3.7 GHz and rounds 6-11 (`script:script`
only) 4.1-4.3 GHz, the reverse of the layout runs above. No floor was
written, so nothing had to be undone; every repeat gave the same token on
every row the rule reads. A series that mixes n = 5 and n = 11 workloads
is flagged by this split nearly every time, so the repeat costs a series
and tells nothing new until `clock_flags()` takes a median per round mix.
