---
type: Mistake
title: Git Bash turned -LinkFlags "/MAP" into a path and the relink deleted the exe
description: Called from Git Bash, powershell.exe build.ps1 -LinkFlags "/MAP" received a Windows path (MSYS path conversion), the linker stopped at LNK1181 and SCons deleted the half-linked exe. Set MSYS_NO_PATHCONV=1 for any argument that starts with a slash.
tags: [mistake, build, msvc, git-bash, benchmark]
status: stable
generated: { by: claude_code/claude-opus-5-5, at: 2026-11-25T19:30:00Z }
sources:
  - id: build-ps1
    resource: ../../devtools/build/build.ps1
    title: The -LinkFlags parameter (passed to SCons as linkflags=)
---

# What happened

03.1-02, map check of layout twin K=1: the template_release twin was
relinked with `/MAP` from Git Bash
(`powershell.exe -File devtools/build/build.ps1 -Bench -Target
template_release -Variant layout1 -Defines "FORK_LAYOUT_PAD=1" -LinkFlags
"/MAP"`). MSYS rewrote `/MAP` into a Windows path
before PowerShell saw it, `link.exe` read it as an input file and stopped
at LNK1181 (cannot open input file), and the failed link removed the twin's
exe. It was relinked with the conversion off.

# Why

Git Bash converts every argument that looks like a POSIX path when it
starts a native Windows program. MSVC options start with `/`, so they
look like paths.

# Rule

- From Git Bash, run any build command with a slash option as
  `MSYS_NO_PATHCONV=1 powershell.exe -NoProfile -ExecutionPolicy Bypass
  -File devtools/build/build.ps1 ... -LinkFlags "/MAP"`.
- After a relink, check the exe and the `.map` both exist and are new
  before reading the map.
