---
type: Mistake
title: A core change on the GDExtension call path passed every gate
description: diginaat's validated calls for native properties (D-02) passed the MSVC editor build, 1612 unit tests and smoke, yet crashed GDExtension property access in release templates and handed Variant-typed GDExtension setters a raw value pointer; only the code review found it, after the push.
tags: [mistake, testing, gdextension, core, sync]
status: stable
generated: { by: claude_code/claude-opus-5-5, at: 2026-12-02T20:24:19Z }
---

# What happened

- The 4.8-rc1 sync took diginaat's scene and core perf group
  (`b06ed5360c`, D-02). Its `Object::get_native()` and `set_native()` call
  getters and exactly typed setters with `MethodBind::validated_call()`.
- Every gate of the sync passed (D-09: MSVC editor build, smoke, full
  `--test` 1612/1612, `*Fork*` in the tests and dev tests builds), and
  `dev` was pushed.
- The phase's code review then found two bugs on the GDExtension path:
  - `GDExtensionMethodBind` builds its argument type array only with
    `DEBUG_ENABLED` (`core/extension/gdextension.cpp`), so
    `get_argument_type()` reads null in `template_release`: any get or set
    of a GDExtension class property crashes an exported release game.
  - A setter with a `Variant` parameter counted as validated.
    `GDExtensionMethodBind::validated_call()` without a
    `validated_call_func` builds ptrcall arguments with
    `VariantInternal::get_opaque_pointer()`, so the setter got an
    `int64_t*`, a `String*` or null instead of a `Variant*`, in every
    build. GDScript refuses this case (`_is_exact_type()` in
    `modules/gdscript/gdscript_compiler.cpp`).
- No gate loads a GDExtension or runs a release template. The editor and
  `template_debug` have `DEBUG_ENABLED`, and no engine class takes the
  GDExtension `validated_call()` route, so the tests could not see either
  bug. The group was reverted (`780313e185`); see
  [the 2026-12 sync](/project/fork-sync-2026-12.md).

# Rule

- A core change on the method call path (`MethodBind`,
  `validated_call()`, `ptrcall()`, `Object::get()` and `set()`) gets a
  review against `GDExtensionMethodBind`: what it builds only under
  `DEBUG_ENABLED`, and how it turns a validated call into a ptrcall.
- Read how GDScript decides the same question (`_can_use_validate_call()`,
  `_is_exact_type()`) before taking a faster path of one's own.
- Its gate adds a `target=template_release` build (with `tests=yes` the
  suite runs there too) or a godot-cpp smoke that gets and sets a
  GDExtension class property of each kind, `Variant` included.
