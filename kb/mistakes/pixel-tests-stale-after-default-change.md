---
type: Mistake
title: The forest pixel tests went stale when GPU occlusion became the default
description: Since 0.10.1 the "disabled" modes of forest.ps1 and forest_map.ps1 left the HZB on, so both failed their GPU stage-count checks; nobody ran them until the 4.8-rc1 sync, which had to fix the tests before their pixel gate meant anything.
tags: [mistake, testing, renderer, gpu-geometry]
status: stable
generated: { by: claude_code/claude-opus-5-5, at: 2026-12-02T19:51:24Z }
---

# What happened

- 0.10.1 (D034) turned the GPU geometry paths on by default. From then on
  `gpu_instances/occlusion` builds the same HZB under the "Mesh CLOD HZB"
  label, and MultiMesh HZB occlusion keeps fully visible instances in the
  cull.
- The "disabled" modes of `devtools/test/forest.ps1` and
  `forest_map.ps1` turned off only the settings they knew, so both scripts
  failed their GPU stage-count checks. Their pixel checks still passed.
- Nothing ran the two scripts until the 4.8-rc1 sync (Phase 3.2) used them
  for its before images, where they failed at the pre-intake tree. The
  fixes came with the intake (diginaat `67bf618001` for `forest_map`, a
  test fix in `forest.gd`); see
  [the 2026-12 sync](/project/fork-sync-2026-12.md).
- That `forest.gd` fix skipped the fully visible view's "MultiMesh still
  dispatched GPU culling" check unless MultiMesh occlusion was off, which
  it never is by default, so the check could not fail. `e4b3e325fd` pins
  `multimesh_gpu_culling/occlusion` off for that view instead.

# Rule

- A change that turns a feature on by default runs every pixel and stage
  test of that area once, and updates their "disabled" and "source" modes
  to turn the new feature off too.
- A test that fails before a change is fixed or recorded first; its
  failure is never read as the change's.
- A check that a new default breaks is fixed by pinning that setting in
  the test, never by skipping the check under the default.
