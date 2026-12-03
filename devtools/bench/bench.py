"""Benchmark runner: same-source builds, pinned alternating rounds, paired differences and verdicts.

  python devtools/bench/bench.py check
  python devtools/bench/bench.py fetch
  python devtools/bench/bench.py aa --workloads scene:instance:10000 --builds editor,template_release
  python devtools/bench/bench.py compare --candidate x1=FORK_BACKEND_X=1 --candidate x2=FORK_BACKEND_X=2
      --target scene:churn:10000 --workloads scene:churn:10000,scene:instance:10000
  python devtools/bench/bench.py verdict --series <series>/x1 --rows scene:churn:10000@template_release
  python devtools/bench/bench.py profile --workload scene:instance:10000 --build template_release

`check` reads the machine state (power plan, core parking, idle compilers, bench-CPU load, Game Mode,
the runner lock) and prints every value. `aa` builds a control (extra_suffix bench) and an A/A twin
(bench.aa) and measures the noise floor. `compare` runs one or more candidates (same source plus their
defines, binary bench.<name>) and one shared same-source control. Each candidate is judged against the
control alone, into <series>/<name>/summary.csv and counts.csv. `--reference <sha>` adds official Godot,
built from that commit in its own worktree with the same flags, as the side `official`: run, never
judged, its medians and ratios in <series>/official/. Every series runs one discarded cold round, plans
its rounds within --budget, then alternates the order ([candidates..., official, control], reversed on
even rounds).
`profile` samples one workload on the existing bench control exe with devtools/profile/sampler.exe and
writes its TSV, analyze.py summary and family shares under devtools/out/bench/profile/.
On Linux (bench_linux.py) the same commands build with scons (--compiler gcc|clang), `--counters` adds one
perf stat pass per binary and workload after the timed rounds, and `profile` records with perf.
The protocol is kb/tooling/benchmark-protocol.md. Outputs go to devtools/out/bench/ (gitignored).
"""

import argparse
import csv
import hashlib
import json
import math
import os
import platform
import re
import shutil
import statistics
import subprocess
import sys
import tarfile
import time
import urllib.request
from pathlib import Path

if sys.version_info < (3, 12):  # hashlib.file_digest, tarfile filter="data"; fail before any build or export
    raise SystemExit(f"bench.py needs Python 3.12 or newer (this is {sys.version.split()[0]})")

if os.name == "nt":
    import bench_windows as osb
else:
    import bench_linux as osb

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "devtools/out/bench"
DEFAULT_FLOORS = ROOT / "devtools/bench/floors.json"
PLATFORM = "windows" if os.name == "nt" else "linuxbsd"
COMPILERS = ("msvc",) if os.name == "nt" else ("gcc", "clang")
COMPILER = COMPILERS[0]  # --compiler; part of every floor key and of meta.json
COUNTER_COLUMNS = ("instructions", "cycles", "cache_misses", "cache_references")  # --counters (Linux), never judged
MIN_ROUNDS = 5
TIMEOUT_S = 600
CHEAP_S = 3.0  # processes under this get n = 11 rounds, the others n = 5 (D-03)
MAX_LOAD_PCT = 10.0  # mean % Processor Utility of the bench CPUs before a series (starting value, --max-load)
CLOCK_TOLERANCE = 0.05  # rounds this far off the series median clock are flagged (D-14)
GAME_WORKERS = 14  # the worker pool cap of the bench project (D-12)
UNAVAILABLE = "unavailable"
PROFILE_FRAMES = 1000000  # a "frames" workload under `profile` outlives any warm-up plus sampling
ANALYZE = ROOT / "devtools/profile/analyze.py"
MIN_BUILD_FREE_GB = 5.0  # a build that fills the disk fails at the link (LNK1106) and can't write its logs
# Metrics judged per scene sample: one from the BENCH line, one from the OS.
SCENE_METRICS = ("frame_ms_p50", "peak_ws_mb")


# --- statistics and verdicts (one copy for every OS) ---


def wins_needed(n, alpha=0.05):
    """Smallest k such that k or more wins of n by chance alone has probability below alpha (one-sided)."""
    for k in range(1, n + 1):
        if sum(math.comb(n, i) for i in range(k, n + 1)) / 2**n < alpha:
            return k
    return None


def paired_diffs(control, candidate):
    """Relative per-round differences (cand - ctrl) / ctrl; a round missing or failed on either side is dropped."""
    return [(candidate[r] - control[r]) / control[r] for r in sorted(control) if r in candidate]


def floor_from_aa(diffs):
    """The A/A noise floor: the largest absolute paired difference (D-04)."""
    return max(abs(d) for d in diffs) if diffs else None


def wins_losses(diffs):
    wins = sum(d < 0 for d in diffs)
    return wins, len(diffs) - wins  # a tie is a loss for the candidate


def verdict(diffs, floor, is_target):
    """D-05 on the target workload, D-06 on every other one. Unrounded floats throughout."""
    if len(diffs) < MIN_ROUNDS:
        return "INCOMPLETE"
    if floor is None:
        return "NO-FLOOR"
    k = wins_needed(len(diffs))
    median = statistics.median(diffs)
    wins, losses = wins_losses(diffs)
    if is_target and median < -floor:
        return "ACCEPT" if wins >= k else "REJECT"
    # A slower target is judged like every other workload (so a slowed case of a multi-case target is reported).
    # Equal values (memory equal to the control) never pass the median test, so they never regress.
    return "REGRESSION" if median > floor and losses >= k else "WITHIN-NOISE"


def count_verdict(control_counts, candidate_counts, aa_identical):
    """Allocation counts are deterministic: any increase is flagged (D-06), unless A/A showed they are not."""
    if not aa_identical:
        return "COUNT-NONDETERMINISTIC"
    if any(candidate_counts.get(key, 0) > count for key, count in control_counts.items()):
        return "ALLOC-INCREASE"
    return "NO-INCREASE"


def aa_counts(control, twin):
    """A/A counts (round -> count): identical across both binaries and all rounds, or the spread."""
    missing = [label for label, series in (("control", control), ("aa", twin)) if not series]
    if missing:
        return f"n/a ({', '.join(missing)})"
    seen = set(control.values()) | set(twin.values())
    return "identical" if len(seen) == 1 else f"COUNT-NONDETERMINISTIC ({min(seen)}..{max(seen)})"


def compare_counts(control, candidate):
    """D-06 on counts (round -> count); a binary without counts (built before the counter) is n/a."""
    if not control or not candidate:
        return "n/a"
    deterministic = len(set(control.values())) == 1 and len(set(candidate.values())) == 1
    return count_verdict({"count": max(control.values())}, {"count": max(candidate.values())}, deterministic)


def max_gain(share, speedup):
    """Best case of a family (D-07): its share of the workload times the saved fraction of its time."""
    return share * (1 - 1 / speedup)


def skip_decision(gain, floor):
    return "skip" if gain < floor else "build"


# --- floors as data, round plan, clocks, metadata (one copy for every OS) ---


def floor_key(workload, case, metric, build, compiler):
    return "|".join((workload, case, metric, build, compiler))


def _major_os(build):
    """Windows "26100.9711": the build without the monthly update revision; a Linux kernel "6.17.8-2-cachyos": 6.17."""
    parts = str(build).split(".")
    return ".".join(parts[:2]) if len(parts) > 2 else parts[0]


def lookup_floor(floors, key, meta, n):
    """The stored floor, or why it can't be used: NO-FLOOR, or RE-MEASURE-AA after a machine change (D-04)."""
    entry = floors.get(key)
    if entry is None:
        return "NO-FLOOR"
    fields = ("compiler_version", "bios", "microcode")
    current = [meta.get(f) for f in fields] + [_major_os(meta.get("os_build"))]
    stored = [entry.get(f) for f in fields] + [_major_os(entry.get("os_build"))]
    if current != stored or UNAVAILABLE in current or entry.get("n") != n:
        return "RE-MEASURE-AA"
    return entry["floor"]


LAYOUT = "layout|"  # prefix of the layout floor keys: the control against a layout twin (FORK_LAYOUT_PAD=K)


def effective_floor(floors, key, meta, n):
    """(A/A floor, layout floor, the floor the verdict reads): a floor, or the token that keeps the row unjudged.
    An A/A token (NO-FLOOR, RE-MEASURE-AA) wins; a missing layout floor is NO-LAYOUT-FLOOR. The rule (Phase 3.1,
    kb/tooling/benchmark-protocol.md): the larger of the two floors; the layout floor is already the max over twins.
    The stored bias (median paired difference) is recorded, never judged."""
    aa = lookup_floor(floors, key, meta, n)
    layout = lookup_floor(floors, LAYOUT + key, meta, n)
    if isinstance(aa, str):
        return aa, layout, aa
    if isinstance(layout, str):
        return aa, layout, "NO-LAYOUT-FLOOR" if layout == "NO-FLOOR" else layout
    return aa, layout, max(aa, layout)


def merge_layout_floor(floors, key, entry, meta):
    """Store a layout twin's entry under key: merged by max of floor and bias, its K added to variants, when the
    stored entry has the same n and machine state (lookup_floor accepts it); otherwise it replaces the entry."""
    old = floors.get(key)
    if old is not None and not isinstance(lookup_floor(floors, key, meta, entry["n"]), str):
        entry = {**entry, "floor": max(old["floor"], entry["floor"]), "bias": max(old.get("bias", 0.0), entry["bias"]),
                 "variants": sorted(set(old.get("variants", [])) | set(entry["variants"]))}
    floors[key] = entry


def plan_rounds(cold_seconds):
    return 11 if cold_seconds < CHEAP_S else 5


def budget_minutes(plan, binaries, builds):
    """plan: (seconds per process, n) per workload; every binary and build type runs each workload n times."""
    return sum(seconds * n for seconds, n in plan) * binaries * builds / 60


def clock_flags(round_mhz):
    """1 for rounds more than CLOCK_TOLERANCE off the median clock, 0 otherwise; an unread clock stays unread."""
    known = [mhz for mhz in round_mhz.values() if mhz != UNAVAILABLE]
    median = statistics.median(known) if known else None
    return {
        rnd: UNAVAILABLE if mhz == UNAVAILABLE else int(abs(mhz - median) / median > CLOCK_TOLERANCE)
        for rnd, mhz in round_mhz.items()
    }


def series_dir(base, stamp):
    """A new directory per series: two series started in the same second get stamp-2, stamp-3."""
    base.mkdir(parents=True, exist_ok=True)
    for i in range(1, 1000):
        path = base / (stamp if i == 1 else f"{stamp}-{i}")
        try:
            path.mkdir()
            return path
        except FileExistsError:
            continue
    raise RuntimeError(f"No free series directory for {stamp}")


def probe(read):
    """A metadata value, or "unavailable" when it can't be read: never left out, never written as 0."""
    try:
        value = read()
    except Exception:
        return UNAVAILABLE
    return UNAVAILABLE if value is None or value == "" else value


def git(*args, root=ROOT):
    return subprocess.run(["git", *args], cwd=root, capture_output=True, check=True).stdout


def machine_meta(mask):
    meta = {
        "commit": probe(lambda: git("rev-parse", "HEAD").decode().strip()),
        "dirty": probe(lambda: bool(git("status", "--porcelain").strip())),
        "diff_sha256": probe(lambda: hashlib.sha256(git("diff", "HEAD")).hexdigest()),
        "compiler": COMPILER,
    }
    if os.name == "nt":
        meta.update(msvc_toolset=probe(osb.msvc_toolset), vs_version=probe(osb.vs_version))
    else:
        meta.update(compiler_version=probe(osb.compiler_version), distribution=probe(osb.distribution))
    return {
        **meta,
        "cpu": probe(osb.cpu_name),
        "bios": probe(osb.bios),
        "microcode": probe(osb.microcode),
        "os_build": probe(osb.os_build),  # Linux: the kernel release
        # Windows has no package temperature without a kernel driver (D-14); Linux reads hwmon coretemp.
        "temperature": UNAVAILABLE if os.name == "nt" else probe(osb.package_temp),
        "affinity_mask": hex(mask),
        "python": platform.python_version(),
    }


def floor_meta(meta):
    version = meta["msvc_toolset"] if COMPILER == "msvc" else meta["compiler_version"]
    return {"compiler_version": version, **{f: meta[f] for f in ("bios", "microcode", "os_build")}}


def load_floors(path):
    return json.loads(Path(path).read_text(encoding="utf-8")) if Path(path).is_file() else {}


# --- workloads ---

# Third-party sources, fetched into devtools/out/bench/src/<name>/<sha7>/ at a pinned commit and refused
# unless HEAD is the pin; never vendored (T-02-10).
PINS = {
    "godot-benchmarks": {
        "url": "https://github.com/godotengine/godot-benchmarks",
        "commit": "ff8e67af1eac6054f011ee7137163b64bd0bf7fb",
        "license": "MIT",
    },
    "tps-demo": {  # the real level (D-08): 470 MB, no LFS
        "url": "https://github.com/godotengine/tps-demo",
        "commit": "a82f15448e9b015440d3bbdf5e10801b260c4e9f",
        "license": "MIT code, CC-BY 3.0 assets",
    },
    # Container micro-benchmark controls (bench.py micro), compiled into every side; include: the include root.
    "unordered_dense": {
        "url": "https://github.com/martinus/unordered_dense",
        "commit": "7c58a8b7a48e790fe72f6508eb3b46317cbba9d5",
        "version": "v5.3.3",
        "license": "MIT",
        "include": "include",
    },
    "gtl": {
        "url": "https://github.com/greg7mdp/gtl",
        "commit": "b9a2586edd9f052b6d071c751fe188b0e71bd2ee",
        "version": "v1.3.1",
        "license": "Apache-2.0",
        "include": "include",
    },
    "emhash": {
        "url": "https://github.com/ktprime/emhash",
        "commit": "e84fa51009e5040a82801290313b22976bfa56de",  # v1.3.0^{} (the tag object is 2f6301b972)
        "version": "v1.3.0",
        "license": "MIT",
        "include": "include",
    },
    "boost": {  # a release archive, not a git pin: size and sha256 checked on every use (T-02-17)
        "url": "https://github.com/boostorg/boost/releases/download/boost-1.92.0/boost-1.92.0-b2-nodocs.tar.gz",
        "archive": "boost-1.92.0-b2-nodocs.tar.gz",
        "size": 73484649,
        "sha256": "e2a814b3a158ab482c7a3d330f8bf5a7a8423d258a4e2fb396996e00fcee2111",  # = GitHub's asset digest
        "version": "1.92.0",
        "license": "BSL-1.0",
        "include_marker": "boost/unordered/unordered_flat_map.hpp",
    },
}
CONTROLS = ("unordered_dense", "gtl", "emhash", "boost")
# The gdbench subset (BENCH-03): file at the godot-benchmarks pin -> ITERATIONS (None keeps upstream's value).
# Copies change only `extends Benchmark` (to RefCounted) and that constant. Upstream's values took 27 s of
# timed calls (55 s per process with the warm-up calls, template_release); these keep a process near 10 s.
GDBENCH_FILES = {
    "benchmarks/gdscript/string_format.gd": 100_000,  # upstream 1_000_000 (8.9 s)
    "benchmarks/gdscript/string_manipulation.gd": 100_000,  # upstream 1_000_000 (11.9 s)
    "benchmarks/gdscript/array.gd": 200_000,  # upstream 2_000_000 (3.6 s)
    "benchmarks/gdscript/alloc.gd": 25_000,  # upstream 100_000 (1.8 s)
    "benchmarks/core/string_name.gd": None,
    "benchmarks/core/signal.gd": None,
}
GDBENCH_EXTRA = ROOT / "devtools/bench/workloads/gdbench_dictionary.gd"  # the fork's own (no upstream one)
EDITOR_PROJECT = "misc/large_world_test_project"  # only ever opened as a copy under the series directory


def fetch_git(name):
    """The pinned checkout in a directory of its own; a reused directory is checked the same way."""
    pin = PINS[name]
    path = OUT / "src" / name / pin["commit"][:7]
    if not path.is_dir():
        path.mkdir(parents=True)
        git("init", "-q", root=path)
        git("fetch", "-q", "--depth", "1", pin["url"], pin["commit"], root=path)
        git("checkout", "-q", "FETCH_HEAD", root=path)
    # Without its own .git (a partial fetch) rev-parse finds the fork's HEAD, which is not the pin either.
    head = probe(lambda: git("rev-parse", "HEAD", root=path).decode().strip())
    if head != pin["commit"]:
        raise RuntimeError(f"{path.relative_to(ROOT).as_posix()} is at {head}, not the pin {pin['commit']}:"
                           " delete it and run bench.py fetch")
    return path


def fetch_archive(name):
    """The pinned archive, downloaded into a new directory, checked (size, sha256) and extracted with the data filter."""
    pin = PINS[name]
    path = OUT / "src" / name / pin["version"]
    if not (path / ".extracted").is_file():
        shutil.rmtree(path, ignore_errors=True)
        partial = path.with_name(path.name + ".partial")
        shutil.rmtree(partial, ignore_errors=True)
        partial.mkdir(parents=True)
        print(f"FETCH {name}: downloading {pin['url']}", flush=True)
        urllib.request.urlretrieve(pin["url"], partial / pin["archive"])
        _check_archive(name, partial / pin["archive"])
        with tarfile.open(partial / pin["archive"]) as archive:
            archive.extractall(partial / "x", filter="data")  # no absolute paths, links or traversal
        (partial / ".extracted").write_text(pin["sha256"] + "\n", encoding="utf-8")
        partial.rename(path)
    _check_archive(name, path / pin["archive"])
    return path


def _check_archive(name, archive):
    pin = PINS[name]
    size = archive.stat().st_size
    if size != pin["size"]:
        raise RuntimeError(f"{rel(archive)} is {size} bytes, not {pin['size']}: delete it and run bench.py fetch")
    digest = sha_file(archive)
    if digest != pin["sha256"]:
        raise RuntimeError(f"{rel(archive)} has sha256 {digest}, not the pin {pin['sha256']}")


def fetch(name):
    return fetch_git(name) if "commit" in PINS[name] else fetch_archive(name)


def gdbench_copy(text, iterations):
    """(copy, changed line count) of one upstream file: only the extends line and the ITERATIONS constant change."""
    lines = text.splitlines(keepends=True)
    out = []
    for line in lines:
        body = line.rstrip("\r\n")
        end = line[len(body):]
        if body == "extends Benchmark":
            body = "extends RefCounted"
        elif iterations is not None and re.fullmatch(r"const ITERATIONS = [\d_]+", body):
            body = f"const ITERATIONS = {iterations}"
        out.append(body + end)
    if not any(line == "extends Benchmark" for line in text.splitlines()):
        raise RuntimeError("no `extends Benchmark` line: the upstream file changed shape")
    if iterations is not None and not any(line.startswith("const ITERATIONS = ") for line in "".join(out).splitlines()):
        raise RuntimeError("no `const ITERATIONS = <n>` line to reduce: the upstream file changed shape")
    return "".join(out), sum(a != b for a, b in zip(lines, out))


def prepare_gdbench():
    """The subset, copied from the pinned checkout into devtools/out/bench/gdbench/<sha7>/ for every series."""
    src, pin = fetch_git("godot-benchmarks"), PINS["godot-benchmarks"]
    dest = OUT / "gdbench" / pin["commit"][:7]
    shutil.rmtree(dest, ignore_errors=True)
    dest.mkdir(parents=True)
    files = {}
    for rel, iterations in GDBENCH_FILES.items():
        name = Path(rel).name
        if name in files:
            raise RuntimeError(f"Two subset files named {name}: case names would collide")
        source = (src / rel).read_bytes().decode("utf-8")
        try:
            text, changed = gdbench_copy(source, iterations)
        except RuntimeError as error:
            raise RuntimeError(f"{rel}: {error}") from None
        (dest / name).write_bytes(text.encode("utf-8"))
        upstream = re.search(r"^const ITERATIONS = ([\d_]+)", source, re.M)
        files[name] = {"source": rel, "changed_lines": changed, "iterations": iterations,
                       "upstream_iterations": upstream.group(1) if upstream else None}
    info = {"repository": pin["url"], "commit": pin["commit"], "license": pin["license"], "files": files,
            "extra": GDBENCH_EXTRA.relative_to(ROOT).as_posix()}
    return dest, info


def prepare_editor_projects(out, labels):
    """A fresh mirror of the tracked test project per binary: the editor imports and writes into its own copy."""
    tracked = git("ls-files", "-z", "--", EDITOR_PROJECT).decode().split("\0")
    for label in labels:
        dest = out / "editor_project" / label
        shutil.rmtree(dest, ignore_errors=True)
        for rel in filter(None, tracked):
            target = dest / Path(rel).relative_to(EDITOR_PROJECT)
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(ROOT / rel, target)


LEVEL_SCRIPT = ROOT / "devtools/bench/workloads/real_level.gd"
LEVEL_ROBOTS = 32  # extra robots on top of the level's 4 (real_level.gd --robots)
LEVEL_FRAMES = 600
LEVEL_PRESET = f"""[preset.0]

name="bench"
platform="{'Windows Desktop' if PLATFORM == 'windows' else 'Linux'}"
runnable=true
export_filter="all_resources"
include_filter=""
exclude_filter=""
export_path=""
encrypt_pck=false
encrypt_directory=false

[preset.0.options]
"""
# Next to the .pck: what the project leaves to the machine, pinned without editing project.godot. The
# project asks for fullscreen, D3D12, HDR output and "Bullet" (a Godot 3 name; DEFAULT is GodotPhysics3D).
LEVEL_OVERRIDE = f"""[application]

run/max_fps=0

[display]

window/size/mode=0
window/size/viewport_width=1920
window/size/viewport_height=1080
window/size/window_width_override=1920
window/size/window_height_override=1080
window/vsync/vsync_mode=0
window/hdr/request_hdr_output=false

[physics]

3d/physics_engine="GodotPhysics3D"

[rendering]

rendering_device/driver.{PLATFORM}="vulkan"

[threading]

worker_pool/max_threads={GAME_WORKERS}
"""


def prepare_level(out, mask, labels, given=None):
    """D-10/D-11: label -> .pck. --pck gives a label its own .pck; the control editor imports the fetched copy and
    exports one .pck for every other label (only when there is one). Returns (label -> pck, label -> meta)."""
    pin, level, exported_by, changed = PINS["tps-demo"], dict(given or {}), {}, None
    missing = [label for label in labels if label not in level]
    if missing:
        src = fetch_git("tps-demo")
        editor = osb.engine_exe("editor", "bench")
        if not editor.is_file():
            raise RuntimeError(f"Missing {editor.relative_to(ROOT)}: the level is exported with the control editor")
        pck = out / "tps-demo.pck"
        pck.unlink(missing_ok=True)
        (src / "export_presets.cfg").write_text(LEVEL_PRESET, encoding="utf-8")  # gitignored by the demo
        for step in (["--import"], ["--export-pack", "bench", str(pck)]):
            result = osb.run_pinned([str(editor), "--headless", "--path", str(src), *step], ROOT, mask, 3600)
            if result["returncode"] != 0 or result["timed_out"]:
                tail = "\n".join(result["output"].splitlines()[-20:])
                raise RuntimeError(f"Level {step[0]} failed (exit {result['returncode']}):\n{tail}")
        if not pck.is_file():
            raise RuntimeError(f"--export-pack wrote no {pck.name}")
        changed = len(git("status", "--porcelain", root=src).decode().splitlines())
        level.update(dict.fromkeys(missing, pck))
        exported_by.update(dict.fromkeys(missing, editor.name))
    digests = {}
    for pck in set(level.values()):  # Godot reads override.cfg from the main pack's directory
        (pck.parent / "override.cfg").write_text(LEVEL_OVERRIDE, encoding="utf-8")
        digests[pck] = sha_file(pck)
    info = {label: {"path": rel(pck), "pck_sha256": digests[pck], "pck_bytes": pck.stat().st_size,
                    "exported_by": exported_by.get(label, "--pck"), "repository": pin["url"], "commit": pin["commit"],
                    "license": pin["license"], "robots": LEVEL_ROBOTS, "frames": LEVEL_FRAMES,
                    **({"editor_changed_files": changed} if label in exported_by else {})}
            for label, pck in level.items() if label in labels}
    return level, info


def print_level(info):
    """One LEVEL line per distinct .pck."""
    for sha in dict.fromkeys(i["pck_sha256"] for i in info.values()):
        users = [label for label, i in info.items() if i["pck_sha256"] == sha]
        first = info[users[0]]
        changed = first.get("editor_changed_files")
        print(f"LEVEL {sha[:16]} ({first['pck_bytes'] / 1048576:.0f} MB) for {', '.join(users)},"
              f" exported by {first['exported_by']}"
              + ("" if changed is None else f", {changed} files changed by the editor in the copy"), flush=True)


def prepare_scene_project():
    # Template builds print "ERROR: Could not load global script cache." without the cache an editor import
    # writes. The bench project has no global classes: an empty list, in its gitignored .godot/ folder.
    cache = ROOT / "misc/scene_bench_project/.godot/global_script_class_cache.cfg"
    if not cache.is_file():
        cache.parent.mkdir(exist_ok=True)
        cache.write_text("list=[]\n", encoding="utf-8")


def _game(exe, script, user_args):
    return [
        str(exe), "--headless", "--path", str(ROOT / "misc/scene_bench_project"), "--fixed-fps", "60",
        "--script", str(ROOT / "devtools/bench/workloads" / script), "--", *user_args,
    ]


def scene_command(exe, params, ctx):
    scenario, count = params[0], int(params[1])
    # 100k-node runs take up to a second or more per frame (instancing): fewer frames, as the old driver.
    frames, warmup = (30, 5) if count >= 100000 else (120, 30)
    frames = ctx.get("frames", frames)  # profile: runs until the runner ends it
    return _game(exe, "scene.gd", [f"--scenario={scenario}", f"--count={count}", f"--frames={frames}",
                                   f"--warmup={warmup}"])


def script_command(exe, params, ctx):
    return _game(exe, "script.gd", [f"--mode={params[0]}", f"--frames={ctx.get('frames', 120)}", "--warmup=30"])


def gdbench_command(exe, params, ctx):
    return _game(exe, "gdbench.gd", [f"--files={ctx['gdbench'].as_posix()}", f"--extra={GDBENCH_EXTRA.as_posix()}"])


def level_command(exe, params, ctx):
    # Windowed on Vulkan (render-thread CPU needs a window); no audio device, so no audio thread or sound.
    return [str(exe), "--main-pack", str(ctx["level"][ctx["label"]]), "--script", str(LEVEL_SCRIPT), "--fixed-fps", "60",
            "--rendering-driver", "vulkan", "--resolution", "1920x1080", "--audio-driver", "Dummy", "--",
            f"--frames={ctx.get('frames', LEVEL_FRAMES)}", f"--robots={LEVEL_ROBOTS}"]


BULLETS_SCRIPT = ROOT / "devtools/bench/workloads/bullets.gd"


def bullets_command(exe, params, ctx):
    # D-02: windowed on Vulkan like level (sprites draw, so the canvas renderer counts), in the bench project.
    return [str(exe), "--path", str(ROOT / "misc/scene_bench_project"), "--script", str(BULLETS_SCRIPT),
            "--fixed-fps", "60", "--rendering-driver", "vulkan", "--resolution", "1920x1080", "--audio-driver", "Dummy",
            "--", f"--frames={ctx.get('frames', LEVEL_FRAMES)}"]


MICRO_ENGINE_PARITY = ("operations", "checksum")  # the same work in every process of a series, as in micro


def micro_engine_command(exe, params, ctx):
    # The [Bench] doctest cases of tests/fork/test_fork_bench_variant_keys.cpp; skipped in every other run.
    # micro_engine:<name> runs only the cases whose name holds <name> (a profile of one case family).
    return [str(exe), "--test", f"--test-case=*Bench*{params[0]}*" if params else "--test-case=*Bench*", "--no-skip"]


def engine_parity(refs, item, fields, names):
    """Stop the series unless a case does the work its first process did (every binary, every round)."""
    seen = {name: fields.get(name) for name in names}
    first = refs.setdefault(item, seen)
    if first != seen:
        raise RuntimeError(f"{item} ran different work: {first} then {seen}")


def process_env(name, ctx):
    """The child environment: an editor process gets its own cache directory per binary (the doc cache file is
    named by the Godot version only and holds one binary's hash, so two binaries sharing it rebuild it in turns);
    None (inherit) for everything else."""
    if not WORKLOADS[name].get("editor_mode"):
        return None
    cache = Path(ctx["out"]).resolve() / "editor_cache" / ctx["label"]
    cache.mkdir(parents=True, exist_ok=True)
    return {**os.environ, osb.CACHE_ENV: str(cache)}


def _editor_json(ctx):
    return ctx["out"] / "editor_startup" / f"{ctx['label']}-{ctx['round']}.json"


def editor_command(exe, params, ctx):
    json_path = _editor_json(ctx)
    json_path.parent.mkdir(parents=True, exist_ok=True)
    json_path.unlink(missing_ok=True)
    project = ctx["out"] / "editor_project" / ctx["label"]
    return [str(exe), "--headless", "--editor", "--quit", "--path", str(project), "--benchmark-file", str(json_path)]


DOC_RUN_2 = "[EditorHelp] Generate Documentation (Run 2)"  # the doc cache did not match: it was rebuilt


def editor_fields(ctx):
    """Main::Start and First Scan from the editor's --benchmark-file JSON (seconds), in ms. A process that
    rebuilt the doc cache (a second generation run) measured the rebuild, not a startup: failed."""
    try:
        marks = json.loads(_editor_json(ctx).read_text(encoding="utf-8"))
        if DOC_RUN_2 in marks:
            return None, "doc cache regenerated"
        return {"main_start_ms": marks["[Startup] Main::Start"] * 1000,
                "first_scan_ms": marks["[Editor] First Scan"] * 1000}, None
    except (OSError, ValueError, KeyError, TypeError) as error:
        return None, f"benchmark file: {type(error).__name__} {error}"


SCENE_COUNTS = ("allocs", "reallocs")  # bench builds only (fork/alloc_count); judged by the count rule (D-06)
# name -> definition. metrics: judged per process, the time metric first; counts: allocation counts;
# cases: the process prints one BENCH line per case, each its own item <spec>/<case> with case_metrics and
# case_counts; info: printed and stored, never judged; builds: the build types it runs on (others read n/a);
# costly: n = 5 whatever the cold round takes; rounds: n whatever the cold round takes; editor_mode: starts 32
# workers whatever the project says (D-12 exception), so the count is recorded, not checked; workers: False for a
# process with no game (no worker check); tests_build: runs the bench tests build (bench[.<variant>].tests);
# parity: case fields every process must repeat; profile: how `profile` samples it, "frames" (runs PROFILE_FRAMES
# frames, sampled after --warmup for --seconds, then ended) or "launch" (sampled from launch until it exits,
# with the measured command: editor_startup is profiled with --quit, startup only); threads: an outside poller
# records each thread's CPU over the driver's window (thread_groups, threads.csv; BENCH-18, never judged).
WORKLOADS = {
    "scene": {"command": scene_command, "metrics": SCENE_METRICS, "counts": SCENE_COUNTS, "profile": "frames"},
    "script": {"command": script_command, "metrics": SCENE_METRICS, "counts": SCENE_COUNTS, "profile": "frames"},
    "gdbench": {"command": gdbench_command, "metrics": ("peak_ws_mb",), "counts": (), "cases": True,
                "case_metrics": ("time_ms",), "case_counts": SCENE_COUNTS, "costly": True, "profile": "launch"},
    "editor_startup": {"command": editor_command, "metrics": ("wall_ms", "peak_ws_mb"), "counts": (),
                       "info": ("main_start_ms", "first_scan_ms"), "read": editor_fields, "bench_line": False,
                       "builds": ("editor",), "costly": True, "editor_mode": True, "profile": "launch"},
    # BENCH-04 keys the standalone harness can't link (StringName, Variant, Dictionary), in the engine (02-07).
    "micro_engine": {"command": micro_engine_command, "metrics": ("peak_ws_mb",), "counts": (), "cases": True,
                     "case_metrics": ("ns_per_op",), "case_counts": ("allocs",), "rounds": 11, "workers": False,
                     "tests_build": True, "parity": MICRO_ENGINE_PARITY, "profile": "launch"},
    # D-09: load and CPU frame times are judged; GPU time and the wall frame time are stored, never judged.
    "level": {"command": level_command,
              "metrics": ("main_ms_p50", "instance_ms", "load_ms", "peak_ws_mb", "render_cpu_ms_p50"),
              "counts": ("load_allocs", "fly_allocs", "fly_reallocs"),
              "info": ("first_frame_ms", "main_ms_p95", "render_cpu_ms_p95", "gpu_ms_p50", "wall_ms",
                       "frame_ms_p50", "frame_ms_p99", "frame_ms_max", "main_ms_p99", "main_ms_max"),
              "costly": True, "profile": "frames", "threads": True},
    # D-06: frame_ms_p50 and the peak are judged; p99 and the spike fields are information only.
    "bullets": {"command": bullets_command, "metrics": ("frame_ms_p50", "peak_ws_mb"), "counts": SCENE_COUNTS,
                "info": ("frame_ms_p99", "frame_ms_max", "render_cpu_ms_p50", "physics_ms_p50", "alive_min"),
                "costly": True, "profile": "frames", "threads": True},
}


# The fixed suite `--workloads all` runs; the standalone container harness is `micro --aa` (D-03).
SUITE = ("scene:instance:10000", "scene:churn:10000", "scene:reparent:10000", "scene:script:10000",
         "script:nodes", "script:script", "script:instance", "gdbench", "editor_startup", "level", "bullets",
         "micro_engine")


def parse_workload(spec):
    name, *params = spec.split(":")
    if name not in WORKLOADS:
        raise ValueError(f"Unknown workload {name!r} (known: {', '.join(WORKLOADS)})")
    return name, params


def bench_lines(result, need_line=True):
    """(fields of every BENCH line, None) for a good process, or (None, reason) for a failed one."""
    lines = result["output"].splitlines()
    errors = [line for line in lines if line.startswith("ERROR") and "screen reader support driver" not in line]
    bench = [line for line in lines if line.startswith("BENCH: ")]
    reason = None
    if result["timed_out"]:  # D-20: whether the workload got as far as its BENCH line, and where its dump is
        reason = "timeout (after BENCH)" if bench else "timeout (before BENCH)"
        if result.get("stall_dump"):
            reason += f": {result['stall_dump']}"
    elif any("SCRIPT ERROR" in line for line in lines):
        reason = next(line for line in lines if "SCRIPT ERROR" in line)
    elif errors:
        reason = errors[0]
    elif any(line.startswith("BENCH_FAIL") for line in lines):
        reason = next(line for line in lines if line.startswith("BENCH_FAIL"))
    elif result["returncode"] != 0:
        reason = f"exit code {result['returncode']}"
    elif need_line and not bench:
        reason = "no BENCH line"
    if reason:
        return None, reason.strip()
    return [dict(re.findall(r"(\w+)=(\S+)", line[len("BENCH: ") :])) for line in bench], None


def save_stall(result, path):
    """D-20: a timed-out process's last 200 output lines, then its thread dump (Linux) or a note that there is none."""
    path.parent.mkdir(parents=True, exist_ok=True)
    tail = result["output"].splitlines()[-200:]
    path.write_text("\n".join([*tail, result.get("stall") or "no thread dump: Windows keeps the output only"]) + "\n",
                    encoding="utf-8")
    return path


def process_fields(spec, name, result, ctx, expected=()):
    """Item label -> (fields, reason) for one process. A multi-case workload's cases are items <spec>/<case>;
    a case in expected (the cold round's) but absent from this process is failed, never left out."""
    w = WORKLOADS[name]
    lines, reason = bench_lines(result, w.get("bench_line", True))
    extra = {}
    if reason is None and "read" in w:
        extra, reason = w["read"](ctx)
    if reason:
        return {spec: (None, reason), **{case: (None, reason) for case in sorted(expected)}}
    proc = {"peak_ws_mb": result["peak_ws_bytes"] / 1048576, "wall_ms": result["wall_s"] * 1000, **extra}
    if not w.get("cases"):
        return {spec: ({**(lines[0] if lines else {}), **proc}, None)}
    by_case = {f"{spec}/{line['case']}": line for line in lines if "case" in line}
    out = {spec: (proc, None)}
    for case in sorted(set(expected) | set(by_case)):
        out[case] = (by_case[case], None) if case in by_case else (None, "case missing (seen in the cold round)")
    return out


def metric_values(fields, reason, metrics):
    """Metric -> (value, reason); value None means failed. Never turns a failure into a number."""
    if reason:
        return {m: (None, reason) for m in metrics}
    sample = {}
    for metric in metrics:
        try:
            value = float(fields[metric])
        except (KeyError, ValueError):
            sample[metric] = (None, f"{metric} missing or not a number")
            continue
        sample[metric] = (value, None) if math.isfinite(value) and value > 0 else (None, f"{metric}={value}")
    return sample


THREAD_GROUPS = ("main", "render", "physics", "WorkerThreadPool", "other")


def thread_groups(samples, fields):
    """BENCH-18 (information only): CPU ms per thread group over the driver's window, from the outside poller's
    samples [(unix stamp, {tid: (name, cpu s, is_main)})]. A thread's window CPU is its value at the last poll at or
    before window_end_unix minus its value at the first poll at or after window_start_unix (0 when it is not in that
    poll: it started inside the window). render and physics are the driver's main-thread timers summed over the
    window, parts of main. None when a field or a poll inside the window is missing."""
    try:
        start, end = float(fields["window_start_unix"]), float(fields["window_end_unix"])
        render, physics = float(fields["render_cpu_ms_sum"]), float(fields["physics_ms_sum"])
    except (KeyError, TypeError, ValueError):
        return None
    inside = [sample for stamp, sample in samples or () if start <= stamp <= end]
    if not inside:
        return None
    last = {}
    for sample in inside:
        for tid, (name, cpu, is_main) in sample.items():
            if tid in last and cpu < last[tid][1]:
                raise RuntimeError(f"thread {tid} ({name}) CPU went down between polls: the poller misreads it")
            last[tid] = (name, cpu, is_main)
    groups = dict.fromkeys(("main", "WorkerThreadPool", "other"), 0.0)
    for tid, (name, cpu, is_main) in last.items():
        group = "main" if is_main else "WorkerThreadPool" if name.startswith("WorkerThread") else "other"
        groups[group] += (cpu - inside[0].get(tid, (name, 0.0, is_main))[1]) * 1000
    return {**groups, "render": render, "physics": physics, "window_ms": (end - start) * 1000}


def count_values(fields, names):
    """Count -> int, or None (n/a) when the sample failed or the binary has no counter. Zero is a count."""
    fields = fields or {}
    return {name: int(fields[name]) if re.fullmatch(r"-?\d+", str(fields.get(name, ""))) else None for name in names}


def item_def(spec, name, params, label):
    """An item's floor case and fields; time is the metric the accept rule judges (None: no time metric)."""
    w = WORKLOADS[name]
    if label == spec:
        return {"case": ":".join(params), "metrics": w["metrics"], "counts": w["counts"], "info": w.get("info", ()),
                "time": None if w.get("cases") else w["metrics"][0]}
    return {"case": label[len(spec) + 1 :], "metrics": w["case_metrics"], "counts": w["case_counts"], "info": (),
            "time": w["case_metrics"][0]}


def runs_on(name, build):
    return build in WORKLOADS.get(name, {}).get("builds", (build,))  # micro is not in WORKLOADS


def is_tests(name):
    return bool(WORKLOADS.get(name, {}).get("tests_build"))


# --- machine checks (D-13: read, refuse with the fix, never change) ---


def run_checks(mask, max_load, perf=False):
    """Every pre-series check; returns (values read, problems). Reads only. perf: counters or a profile follow."""
    values, problems = {"bench_mask": hex(mask)}, []

    def power():
        found = osb.check_power_plan()
        values["power_plan"] = found.pop("scheme")
        values["parking"] = found

    def compilers():
        osb.ensure_idle()
        values["compilers"] = "idle"

    def load():
        values["bench_cpu_load_pct"] = round(osb.bench_cpu_load(mask), 1)
        if values["bench_cpu_load_pct"] > max_load:
            raise RuntimeError(
                f"The bench CPUs ({hex(mask)}) are {values['bench_cpu_load_pct']}% busy, above {max_load:g}%:"
                " close what is running there ("
                + ("Task Manager, Details, sort by CPU" if os.name == "nt" else "top, then 1 for each CPU")
                + ") and run again."
            )

    if os.name != "nt":  # governor, EPP, boost, sched_ext, compiler hold, perf_event_paranoid (D-13, D-17)
        state = osb.read_state(mask)
        values.update(state)
        problems += osb.state_problems(state, osb.mask_cpus(mask), perf)
    for check in (power, compilers, load) if os.name == "nt" else (compilers, load):
        try:
            check()
        except (RuntimeError, OSError) as error:
            problems.append(str(error))
    if os.name == "nt":
        values["game_mode"] = probe(osb.game_mode)
    values["disk_free_gb"] = round(shutil.disk_usage(ROOT).free / 1e9, 1)
    return values, problems


# --- series: aa and compare ---


def base_variant(base_defines):
    """The control's variant on a baseline: b + 6 hex of the SHA-1 of the sorted macro list (order-free)."""
    return "b" + hashlib.sha1(" ".join(sorted(base_defines.split())).encode()).hexdigest()[:6]


def merge_defines(base, own):
    """Baseline macros plus a side's own: one entry per macro name, the side's value wins."""
    merged = {d.split("=", 1)[0]: d for d in base.split()}
    merged.update({d.split("=", 1)[0]: d for d in own.split()})
    return " ".join(merged.values())


UNJUDGED = ("INCOMPLETE", "NO-FLOOR", "RE-MEASURE-AA", "NO-LAYOUT-FLOOR")


def parse_rows(rows):
    """--rows: {(workload, build)}; an entry without @ is refused (it would never match a row)."""
    specs = [spec.strip() for spec in rows.split(",") if spec.strip()]
    bad = [spec for spec in specs if "@" not in spec]
    if bad:
        raise ValueError(f"--rows entries need <workload>@<build>: {', '.join(bad)}")
    return {tuple(spec.rsplit("@", 1)) for spec in specs}


# User decision 2026-12-02 (kb/project/mimalloc-allocator.md, "Phase 3.3: rules stated before measuring"): the
# allocator is judged on template_release real workloads only; peak_ws_mb may grow by at most +15% (inclusive).
RULES = {
    "allocator": {"builds": ("template_release",), "families": ("scene", "script", "level", "bullets"),
                  "info": ("scene:instance:100000", "scene:churn:100000"), "peak_cap": 0.15},
}


def _in_rule(row, rule):
    family = re.split(r"[:/]", row["workload"], maxsplit=1)[0]
    return row["build"] in rule["builds"] and family in rule["families"] and row["workload"] not in rule["info"]


def _number(text):
    try:
        value = float(text)
    except (TypeError, ValueError):
        return None
    return value if math.isfinite(value) else None


def series_verdict(series, rows, rule=None):
    """bench.py verdict: (exit code, lines). Reads summary.csv and counts.csv. In this order: no listed
    accept-rule row: FAIL (1); any REGRESSION (or MEMORY-CAP under a rule): FAIL (1); the listed rows all judged
    and none ACCEPT: FAIL (1); any unjudged row: UNJUDGED (3); else PASS (0). PASS needs every row judged
    (03-REVIEW WR-01); an unjudged row never hides a definite FAIL (03.1-REVIEW WR-01). rule: a RULES name; rows
    outside its scope are information only, and an in-scope peak_ws_mb row with a number is judged by the cap
    alone (its floor token is ignored)."""
    series = Path(series)
    if not (series / "summary.csv").is_file():
        return 2, [f"FAIL {series}: no summary.csv (an interrupted series writes none)"]
    with (series / "summary.csv").open(encoding="utf-8") as handle:
        summary = list(csv.DictReader(handle))
    counts = []
    if (series / "counts.csv").is_file():
        with (series / "counts.csv").open(encoding="utf-8") as handle:
            counts = list(csv.DictReader(handle))

    def name(r):
        return f"{r['workload']} {r['metric']} {r['build']}"

    wanted = parse_rows(rows)
    listed = [r for r in summary if (r["workload"], r["build"]) in wanted and r["rule"] == "accept"]
    info, caps = [], []
    if rule:
        scope = RULES[rule]
        info = [f"INFO {sum(not _in_rule(r, scope) for r in summary)} rows outside the {rule} rule"
                " (information only)"]
        summary = [r for r in summary if _in_rule(r, scope)]
        for r in summary:
            diff = _number(r.get("median_diff"))
            if r["metric"] == "peak_ws_mb" and diff is not None:
                r["verdict"] = "MEMORY-CAP" if diff > scope["peak_cap"] else "WITHIN-CAP"
                if diff > scope["peak_cap"]:
                    caps.append(f"MEMORY-CAP {name(r)}: {diff * 100:+.2f}% above +{scope['peak_cap'] * 100:.0f}%")
    regressions = [r for r in summary if r["verdict"] in ("REGRESSION", "MEMORY-CAP")]
    unjudged = [r for r in summary if r["verdict"] in UNJUDGED]
    listed_unjudged = [r for r in listed if r["verdict"] in UNJUDGED]
    # Joined before the f-strings: nested same-type quotes are Python 3.12 only (03-REVIEW CR-01).
    reads = ", ".join(name(r) + " reads " + r["verdict"] for r in listed)
    tokens = ", ".join(sorted({r["verdict"] for r in unjudged}))
    if not listed:
        result = (1, f"FAIL {series}: no accept-rule row for {rows}")
    elif regressions:
        parts = [token + " in " + ", ".join(name(r) for r in regressions if r["verdict"] == token)
                 for token in ("REGRESSION", "MEMORY-CAP") if any(r["verdict"] == token for r in regressions)]
        result = (1, f"FAIL {series}: {'; '.join(parts)}")
    elif not listed_unjudged and not any(r["verdict"] == "ACCEPT" for r in listed):
        result = (1, f"FAIL {series}: {reads}")
    elif unjudged:
        result = (3, f"UNJUDGED {series}: {len(unjudged)} rows have no usable floor ({tokens})")
    else:
        result = (0, f"PASS {series}")
    lines = [result[1], *caps, *info]
    lines += [f"UNJUDGED {name(r)}: {r['verdict']}" for r in unjudged]
    lines += [f"COUNT {name(r)}: {r['verdict']} (explain in kb)" for r in counts
              if r["verdict"] in ("ALLOC-INCREASE", "INCREASE")]
    return result[0], lines


CANDIDATE_NAME = re.compile(r"[a-z0-9_]+")
# Not candidate names: the other sides, and the series subdirectories a candidate's outputs would land in.
RESERVED_NAMES = ("control", "aa", "build", "counters", "editor_cache", "editor_startup", "editor_project", "official")
# Binary suffixes a candidate name would collide with: the layout twins and the baseline control (03.1-REVIEW IN-04).
# layoutK=FORK_LAYOUT_PAD=K is the twin itself (same binary, same flags), so it stays a valid smoke candidate.
SUFFIX_NAMES = re.compile(r"layout[1-3]|b[0-9a-f]{6}")


def is_layout_twin(name, defines):
    return re.fullmatch(r"layout[1-3]", name) is not None and defines.strip() == f"FORK_LAYOUT_PAD={name[-1]}"


def parse_candidates(values):
    """--candidate NAME=DEFINES: (name, defines) pairs, split at the first "=" (upstream=FORK_BACKEND_ALLOCATOR=0)."""
    pairs, seen = [], set()
    for value in values:
        name, _, defines = value.partition("=")
        if (not CANDIDATE_NAME.fullmatch(name) or name in RESERVED_NAMES
                or (SUFFIX_NAMES.fullmatch(name) and not is_layout_twin(name, defines))
                or name in seen or not defines.strip()):
            raise ValueError(f"--candidate {value!r}: needs NAME=DEFINES with a unique NAME of a-z, 0-9 and _"
                             f" (not {', '.join(RESERVED_NAMES)}, b<6 hex>, or layout1-3 unless it is"
                             " layoutK=FORK_LAYOUT_PAD=K) and non-empty DEFINES")
        seen.add(name)
        pairs.append((name, defines.strip()))
    return pairs


REFERENCE_SHA = re.compile(r"[0-9a-f]{40}")


def object_type(sha):
    try:
        return git("cat-file", "-t", sha).decode().strip()
    except subprocess.CalledProcessError:
        return None


def parse_pcks(values, labels):
    """--pck LABEL=PATH: label -> absolute .pck path (the engine resolves relative paths from its project)."""
    pcks = {}
    for value in values:
        label, _, path = value.partition("=")
        if label not in labels or label in pcks or not Path(path).is_file():
            raise ValueError(f"--pck {value!r}: needs LABEL=PATH with one of {', '.join(labels)} (once each) and an"
                             " existing file")
        pcks[label] = Path(path).resolve()
    return pcks


def write_candidate(out, label, summary, count_rows):
    """One candidate's summary.csv and counts.csv under <out>/<label>/, read by verdict --series <out>/<label>."""
    path = Path(out) / label
    path.mkdir(parents=True, exist_ok=True)
    write_csv(path / "summary.csv", summary)
    if count_rows:
        write_csv(path / "counts.csv", count_rows)


def print_rules(n):
    k = wins_needed(n)
    print(f"RULES n={n} k={k} (one-sided sign test, chance passes below 5%)")
    print(f"  accept (target workload): median paired difference faster than the A/A floor and wins >= k={k} of {n}")
    print(f"  regression (other workloads, time and peak memory): median paired difference slower than the floor"
          f" and losses >= k={k} of {n}")
    print("  a tie counts as a loss for the candidate; a round failed on either side is dropped;"
          f" fewer than {MIN_ROUNDS} pairs is INCOMPLETE", flush=True)


def ensure_worktree(sha, create):
    """A commit in its own git worktree, so the live tree stays as it is; custom.py copied in. Builds the official
    reference side (compare --reference, BENCH-15)."""
    path = OUT / "wt" / sha[:7]
    if not path.is_dir():
        if not create:
            raise RuntimeError(f"No worktree for {sha[:10]}; run without --skip-build")
        git("worktree", "add", "--detach", str(path), sha)
    head = git("rev-parse", "HEAD", root=path).decode().strip()
    if head != sha:
        raise RuntimeError(f"devtools/out/bench/wt/{sha[:7]} is at {head[:10]}, not {sha[:10]}; remove it first")
    if (ROOT / "custom.py").is_file():
        shutil.copyfile(ROOT / "custom.py", path / "custom.py")
    return path


def worker_count(command, mask, env=None):
    result = osb.run_pinned(command[:1] + ["--verbose"] + command[1:], ROOT, mask, TIMEOUT_S, env=env)
    match = re.search(r"WorkerThreadPool: (\d+) threads", result["output"])
    return int(match.group(1)) if match else None


def write_csv(path, rows):
    with path.open("w", newline="", encoding="utf-8") as handle:
        writer = csv.DictWriter(handle, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)


def run_series(args, sides):
    """sides: the binaries in round-1 order, each {label, suffix, variant, defines, commit}, built from the live
    tree or from side["root"] (a worktree); in compare the control is last and every other side is a candidate,
    except a side with "reference" (compare --reference): built from its worktree, run, never judged (BENCH-15)."""
    mode = args.command
    workloads = [(spec, *parse_workload(spec)) for spec in args.workloads.split(",")]
    builds = args.builds.split(",")
    labels = [side["label"] for side in sides]
    ref = next((side["label"] for side in sides if side.get("reference")), None)
    mask = osb.p_core_mask()
    base = getattr(args, "base_defines", "")
    control_variant = next(s["variant"] for s in sides if s["label"] == "control")
    if base:
        print(f"BASE {base} (control variant {control_variant})", flush=True)
    if getattr(args, "build_only", False):  # nothing is measured: no load, clock or power checks, only the disk
        checks = {"disk_free_gb": round(shutil.disk_usage(ROOT).free / 1e9, 1)}
    else:
        checks, problems = run_checks(mask, args.max_load, args.counters)
        if problems:
            raise RuntimeError("Refusing to start; nothing was changed.\n" + "\n".join(problems))
    # (build type, tests build) pairs some workload runs on: micro_engine runs the bench tests build.
    kinds = sorted({(b, is_tests(name)) for _, name, _ in workloads for b in builds if runs_on(name, b)})
    if not args.skip_build and checks["disk_free_gb"] < MIN_BUILD_FREE_GB:
        raise RuntimeError(f"{checks['disk_free_gb']} GB free on the repository's disk, below {MIN_BUILD_FREE_GB} GB:"
                           " a bench variant writes about 3 GB of objects and a 0.7 GB pdb; delete the objects"
                           " (bin/obj/**/*.<variant>.obj) of variants you no longer need")
    def has(side, tests):  # the reference has no tests build (no tests/fork, D-10)
        return not (tests and side.get("reference"))

    if not args.skip_build:
        for build, tests in kinds:
            for side in sides:
                if has(side, tests):
                    osb.build(build, side["variant"], side["defines"], side.get("root"), tests)
    exes = {(b, s["label"], t): osb.engine_exe(b, s["suffix"] + (".tests" if t else ""), s.get("root", ROOT))
            for b, t in kinds for s in sides if has(s, t)}
    missing = [str(exe.relative_to(ROOT)) for exe in exes.values() if not exe.is_file()]
    if missing:
        raise RuntimeError(f"Missing {', '.join(missing)}; run without --skip-build")
    if getattr(args, "build_only", False):
        for (_, label, _), exe in exes.items():
            print(f"BUILT {label} {rel(exe)}", flush=True)
        return
    checks["home_mask"] = hex(osb.set_home_affinity(mask))  # the runner and its helpers stay off the bench CPUs
    out = Path(args.out).resolve()  # absolute: the engine resolves relative paths from the --path project
    ctx = {"out": out}  # per process: + label and round
    names = {name for _, name, _ in workloads}
    prepare_scene_project()
    if "gdbench" in names:
        ctx["gdbench"], gdbench_info = prepare_gdbench()
    if "editor_startup" in names:
        prepare_editor_projects(out, labels)
    if "level" in names:
        ctx["level"], level_info = prepare_level(out, mask, labels, getattr(args, "pck_labels", None))
        print_level(level_info)
    meta = {
        **machine_meta(mask), **checks,
        "timestamp_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "runner_args": vars(args),
        "base_defines": base,
        "control_variant": control_variant,
        "binaries": [  # round-1 order
            {
                "build": build, "label": s["label"], "exe": exes[build, s["label"], tests].name, "commit": s["commit"],
                "build_ps1_args" if os.name == "nt" else "build_command":
                    osb.build_args(build, s["variant"], s["defines"], s.get("root"), tests),
                "scons_args": osb.scons_args(build, s["variant"], s["defines"], tests),
                "cppdefines": osb.bench_defines(s["defines"]),
            }
            for build, tests in kinds
            for s in sides if has(s, tests)
        ],
    }
    if "gdbench" in names:
        meta["gdbench"] = gdbench_info
    if "level" in names:
        meta["level"] = level_info

    raw, values, clocks, temps, cold_s = [], {}, {}, {}, {}  # values: (item, metric, build, label) -> {round: value}
    ref_cold = {}  # the reference's cold seconds: counted in the budget, never in the round plan
    # (spec, build) -> why the reference skips it for the whole series (D-10, and its failed cold processes).
    na = {(spec, b): "no tests/fork" for spec, name, _ in workloads if ref and is_tests(name)
          for b in builds if runs_on(name, b)}
    for spec in dict.fromkeys(spec for spec, _ in na):
        print(f"NA {ref} {spec}: no tests/fork (D-10)", flush=True)

    def skipped(label, spec, build):
        return label == ref and (spec, build) in na
    counts = {}  # (item, count, build, label) -> {round: count}; a binary without the counter has none
    # item label -> (spec, name, params, item_def): every workload's process item, plus the cases found.
    items = {spec: (spec, name, params, item_def(spec, name, params, spec)) for spec, name, params in workloads}
    expected = {}  # spec -> the case items its cold round printed (multi-case workloads)
    thread_rows = []  # threads.csv (BENCH-18, information only)
    parity = {}  # case item -> the parity fields of its first process

    def row(rnd, position, label, build, name, case, metric, value, failed, reason, result, wall):
        return {
            "round": rnd, "position": position, "binary": label, "build": build, "workload": name, "case": case,
            "metric": metric, "value": value, "failed": failed, "reason": reason, "cpu_s": repr(result["cpu_s"]),
            "wall_s": f"{wall:.3f}",
        }

    def record(rnd, position, label, build, spec, name, params, result, wall, call):
        """Rows for one process; returns what the progress line shows and why the process failed (None: it didn't)."""
        fields = process_fields(spec, name, result, call, expected.get(spec, ()))
        if rnd == 0 and WORKLOADS[name].get("cases"):
            expected.setdefault(spec, set()).update(k for k, (f, _) in fields.items() if k != spec and f is not None)
        shown, failed_cases = [], []
        for item, (item_fields, reason) in fields.items():
            d = item_def(spec, name, params, item)
            items.setdefault(item, (spec, name, params, d))
            if item != spec and item_fields is not None and "parity" in WORKLOADS[name]:
                engine_parity(parity, item, item_fields, WORKLOADS[name]["parity"])
            for metric, (value, why) in metric_values(item_fields, reason, d["metrics"]).items():
                raw.append(row(rnd, position, label, build, name, d["case"], metric,
                               "" if value is None else repr(value), int(value is None), why or "", result, wall))
                if rnd > 0 and value is not None:
                    values.setdefault((item, metric, build, label), {})[rnd] = value
                if item == spec:
                    shown.append(f"{metric}={value:.3f}" if value is not None else f"{metric}=FAILED ({why})")
                elif value is None:
                    failed_cases.append(f"{item}: {why}")
            for metric, count in count_values(item_fields, d["counts"]).items():
                raw.append(row(rnd, position, label, build, name, d["case"], metric, "" if count is None else count,
                               0, "n/a" if count is None else "", result, wall))
                if rnd > 0 and count is not None:
                    counts.setdefault((item, metric, build, label), {})[rnd] = count
                if item == spec:
                    shown.append(f"{metric}={'n/a' if count is None else count}")
            for metric in d["info"]:  # printed and stored, never judged
                value = (item_fields or {}).get(metric)
                value = None if value is None else float(value)  # BENCH line fields are strings
                raw.append(row(rnd, position, label, build, name, d["case"], metric,
                               "" if value is None else repr(value), int(value is None), reason or "", result, wall))
                if rnd > 0 and value is not None:
                    values.setdefault((item, metric, build, label), {})[rnd] = value
                if item == spec and value is not None:
                    shown.append(f"{metric}={value:.1f}")
        if len(fields) > 1:
            shown.append(f"cases={len(fields) - 1} failed={len(failed_cases)}")
        if rnd > 0 and call.get("threads") is not None and fields[spec][1] is None:
            groups = thread_groups(call["threads"], fields[spec][0])
            if groups is None:
                print(f"THREADS {spec} {label} r{rnd}: no window", flush=True)
            else:
                total = groups["main"] + groups["WorkerThreadPool"] + groups["other"]
                for group in THREAD_GROUPS:
                    thread_rows.append({"binary": label, "build": build, "workload": spec, "round": rnd,
                                        "group": group, "cpu_ms": f"{groups[group]:.1f}",
                                        "share": f"{groups[group] / total:.4f}" if total else "",
                                        "window_ms": f"{groups['window_ms']:.1f}"})
        return shown, failed_cases, fields[spec][1]

    def run_round(rnd, order, specs):
        osb.ensure_idle()
        sampler = probe(lambda: osb.ClockSampler(mask))
        position = 0
        for build in builds:
            for spec, name, params in specs:
                if not runs_on(name, build):
                    continue
                for label in order:
                    if skipped(label, spec, build):
                        continue
                    position += 1
                    call = {**ctx, "label": label, "round": f"r{rnd}"}
                    command = WORKLOADS[name]["command"](exes[build, label, is_tests(name)], params, call)
                    start = time.perf_counter()
                    result = osb.run_pinned(command, ROOT, mask, TIMEOUT_S, env=process_env(name, call),
                                            threads=WORKLOADS[name].get("threads", False))
                    wall = time.perf_counter() - start
                    call["threads"] = result.get("threads")
                    if result["timed_out"]:  # D-20: keep what the process left; record() puts the path in raw.csv
                        name_part = f"{'cold' if rnd == 0 else f'r{rnd}'}-{build}-{label}-{spec.replace(':', '_')}"
                        dump = save_stall(result, out / "stalls" / f"{name_part}.txt")
                        rel = dump.relative_to(ROOT) if dump.is_relative_to(ROOT) else dump
                        result["stall_dump"] = rel.as_posix()
                    if result["child_mask"] != mask:
                        raise RuntimeError(f"Child affinity {hex(result['child_mask'])}, expected {hex(mask)}")
                    if rnd == 0 and label == ref:  # the reference never changes the round plan
                        ref_cold[spec, build] = wall
                    elif rnd == 0:
                        cold_s[spec] = max(cold_s.get(spec, 0.0), wall)
                    shown, failed_cases, reason = record(rnd, position, label, build, spec, name, params, result,
                                                         wall, call)
                    tag = "cold" if rnd == 0 else f"r{rnd}"
                    print(f"[{tag}] {build:16} {spec} {label:9} {' '.join(shown)} cpu_s={result['cpu_s']:.2f}",
                          flush=True)
                    for line in failed_cases[:3]:
                        print(f"  FAILED {line}", flush=True)
                    if rnd == 0 and label == ref and reason:  # the reference n/a rule: skipped from here on
                        na[spec, build] = reason
                        print(f"NA {ref} {spec} {build}: {reason}", flush=True)
        clocks[rnd] = UNAVAILABLE if sampler == UNAVAILABLE else probe(sampler.stop)
        temps[rnd] = probe(lambda: sampler.temperature_c)  # Linux hwmon; the Windows sampler has none
        shown = clocks[rnd] if clocks[rnd] == UNAVAILABLE else f"{clocks[rnd]:.0f} MHz"
        print(f"[{'cold' if rnd == 0 else f'r{rnd}'}] effective clock of the bench CPUs: {shown}", flush=True)

    print(f"ORDER round 1: {', '.join(labels)}; even rounds reversed", flush=True)
    run_round(0, labels, workloads)  # cold, discarded (driver and file caches per exe; editor_startup imports)
    for spec, name, _ in workloads:
        if WORKLOADS[name].get("cases") and not expected.get(spec):
            reasons = sorted({r["reason"] for r in raw if r["workload"] == name and r["failed"]})
            raise RuntimeError(f"{spec} printed no cases in the cold round: {'; '.join(reasons) or 'no BENCH lines'}")

    # D-12: game runs must start GAME_WORKERS workers; editor-mode runs start 32 and are recorded only.
    found = {False: {}, True: {}}
    for editor_mode in found:
        first = next((w for w in workloads if bool(WORKLOADS[w[1]].get("editor_mode")) == editor_mode
                      and WORKLOADS[w[1]].get("workers", True)), None)
        if first is None:
            continue
        spec, name, params = first
        for b in (b for b in builds if runs_on(name, b)):
            for s in labels:
                if skipped(s, spec, b):
                    continue
                call = {**ctx, "label": s, "round": "workers"}
                command = WORKLOADS[name]["command"](exes[b, s, is_tests(name)], params, call)
                found[editor_mode][f"{b}/{s}"] = worker_count(command, mask, process_env(name, call))
        print(f"WORKERS {spec}: {', '.join(f'{k}={v}' for k, v in found[editor_mode].items())}")
    meta["workers"] = found[False]
    if found[True]:
        meta["editor_workers"] = found[True]
    wrong = {k: v for k, v in found[False].items() if v != GAME_WORKERS}
    if wrong:
        raise RuntimeError(
            f"Game runs must start {GAME_WORKERS} worker threads, found {wrong}: check [threading]"
            " worker_pool/max_threads in misc/scene_bench_project/project.godot"
        )

    # D-03: plan the rounds from the cold round and refuse a plan over the budget.
    def costly(spec, name):
        return WORKLOADS[name].get("costly") or cold_s.get(spec, 0.0) >= CHEAP_S

    n_of = {spec: args.rounds or WORKLOADS[name].get("rounds")
            or (5 if costly(spec, name) else plan_rounds(cold_s.get(spec, 0.0)))
            for spec, name, _ in workloads}
    print(f"\nPLAN {'workload':28} {'s/process':>9} {'class':>6} {'n':>3} {'k':>3} {'processes':>9} {'minutes':>7}")
    total = 0.0
    for spec, name, _ in workloads:
        n, run_builds = n_of[spec], [b for b in builds if runs_on(name, b)]
        judged = len(sides) - (ref is not None)
        ref_runs = [ref_cold[spec, b] for b in run_builds if (spec, b) in ref_cold and (spec, b) not in na]
        processes = n * (judged * len(run_builds) + len(ref_runs))
        minutes = (budget_minutes([(cold_s.get(spec, 0.0), n)], judged, len(run_builds))
                   + budget_minutes([(seconds, n) for seconds in ref_runs], 1, 1))
        total += minutes
        print(f"PLAN {spec:28} {cold_s.get(spec, 0.0):9.2f} {'costly' if costly(spec, name) else 'cheap':>6} {n:3}"
              f" {wins_needed(n):3} {processes:9} {minutes:7.1f}")
    print(f"PLAN total {total:.1f} min of measurement (budget {args.budget:g} min per compiler)", flush=True)
    meta["plan"] = {s: {"seconds": round(cold_s.get(s, 0.0), 3), "n": n_of[s], "k": wins_needed(n_of[s])}
                    for s in n_of}
    meta["plan_minutes"] = round(total, 2)
    if ref:
        meta["reference_na"] = {f"{spec}@{b}": reason for (spec, b), reason in na.items()}
    (out / "meta.json").write_text(json.dumps(meta, indent=2, default=str), encoding="utf-8")
    if total > args.budget:
        raise RuntimeError(f"The plan takes {total:.1f} min, above --budget {args.budget:g}: run fewer workloads"
                           " or build types, or pass --rounds 5")
    for n in sorted(set(n_of.values())):
        print_rules(n)

    for rnd in range(1, max(n_of.values()) + 1):
        order = labels if rnd % 2 else labels[::-1]  # odd rounds in round-1 order, even rounds reversed
        run_round(rnd, order, [w for w in workloads if n_of[w[0]] >= rnd])
    found_counters = counter_pass(workloads, builds, labels, exes, ctx, mask, out, skipped) if args.counters else None

    flags = clock_flags(clocks)
    for entry in raw:
        mhz = clocks[entry["round"]]
        entry["clock_mhz"] = mhz if mhz == UNAVAILABLE else f"{mhz:.0f}"
        entry["clock_flag"] = flags[entry["round"]]
    flagged = [rnd for rnd, flag in flags.items() if flag == 1]
    if flagged:
        print(f"CLOCK rounds {flagged} are more than {CLOCK_TOLERANCE:.0%} off the median clock (flagged in raw.csv)")
    write_csv(out / "raw.csv", raw)
    if thread_rows:
        write_csv(out / "threads.csv", thread_rows)
        print_threads(thread_rows)
    meta["clock_mhz"] = {str(r): (m if m == UNAVAILABLE else round(m)) for r, m in clocks.items()}
    if any(t != UNAVAILABLE for t in temps.values()):
        meta["temperature_c"] = {str(r): (t if t == UNAVAILABLE else round(t, 1)) for r, t in temps.items()}
    if found_counters is not None:
        meta["counter_events"] = osb.COUNTER_EVENTS
    (out / "meta.json").write_text(json.dumps(meta, indent=2, default=str), encoding="utf-8")
    ordered = sorted_items(items)
    if mode == "aa":
        summary = summarize_aa(args, ordered, builds, values, n_of, meta)
        if found_counters is not None:
            add_counter_columns(summary, found_counters, labels)
        write_csv(out / "summary.csv", summary)
        count_rows = summarize_counts(mode, ordered, builds, counts)
        if count_rows:
            write_csv(out / "counts.csv", count_rows)
        print(f"\nraw.csv, summary.csv and meta.json in {out}")
        return
    for side in sides[:-1]:  # each candidate against the shared control, as if it ran alone; the reference unjudged
        label = side["label"]
        if side.get("reference"):
            print(f"\nREFERENCE {label}: {side['commit'][:10]} (information only, never judged)")
        else:
            print(f"\nCANDIDATE {label}: {side['defines']}")
        summary = summarize_compare(args, ordered, builds, values, n_of, meta, label,
                                    na=na if side.get("reference") else None)
        if found_counters is not None:
            add_counter_columns(summary, found_counters, (label, "control"))
        write_candidate(out, label, summary, summarize_counts(mode, ordered, builds, counts, label))
    print(f"\nraw.csv and meta.json in {out}; summary.csv and counts.csv in {out / '<candidate>'}")


def counter_pass(workloads, builds, labels, exes, ctx, mask, out, skipped=lambda *_: False):
    """BENCH-08: one perf stat pass per binary and workload after the timed rounds, never part of a timed or
    memory sample. Returns (spec, build, label) -> counter values (None: not counted)."""
    found = {}
    for build in builds:
        for spec, name, params in workloads:
            if not runs_on(name, build):
                continue
            for label in labels:
                if skipped(label, spec, build):
                    continue
                call = {**ctx, "label": label, "round": "counters"}
                command = WORKLOADS[name]["command"](exes[build, label, is_tests(name)], params, call)
                path = out / "counters" / f"{profile_stem(spec, build)}.{label}.txt"
                path.parent.mkdir(parents=True, exist_ok=True)
                result = osb.run_pinned(osb.counter_command(path, command), ROOT, mask, TIMEOUT_S,
                                        env=process_env(name, call))
                values = dict.fromkeys(COUNTER_COLUMNS)
                if result["returncode"] == 0 and not result["timed_out"] and path.is_file():
                    values = osb.parse_perf_stat(path.read_text(encoding="utf-8"))
                else:
                    tail = "; ".join(result["output"].splitlines()[-3:])
                    print(f"COUNTERS {spec} {build} {label}: FAILED (exit {result['returncode']}): {tail}", flush=True)
                found[spec, build, label] = values
    return found


def counter_text(values):
    """instructions, cycles, IPC, cache-misses and miss rate of one binary; n/a for a missing count."""
    def ratio(a, b):
        return f"{values[a] / values[b]:.3f}" if values[a] is not None and values[b] else "n/a"

    shown = {k: "n/a" if v is None else v for k, v in values.items()}
    return (f"instructions={shown['instructions']} cycles={shown['cycles']} IPC={ratio('instructions', 'cycles')}"
            f" cache-misses={shown['cache_misses']} miss-rate={ratio('cache_misses', 'cache_references')}")


def add_counter_columns(summary, found, labels):
    """Counter columns (label=value per binary) on each workload's rows of summary.csv, and COUNTERS lines after
    the medians. Reported only: the verdicts are made before and never read them."""
    printed = set()
    for row in summary:
        per_label = {label: found.get((row["workload"], row["build"], label)) for label in labels}
        for column in COUNTER_COLUMNS:
            row[column] = " ".join(f"{label}={'n/a' if v[column] is None else v[column]}"
                                   for label, v in per_label.items() if v)
        if any(per_label.values()) and (row["workload"], row["build"]) not in printed:
            printed.add((row["workload"], row["build"]))
            for label, v in per_label.items():
                if v:
                    print(f"COUNTERS {row['workload']} {row['build']} {label}: {counter_text(v)} (not judged)")


def sorted_items(items):
    """BENCH-06 order: workload, then case; summaries then go by build type, then metric (both sorted)."""
    return sorted(items.items(), key=lambda kv: (kv[1][1], kv[1][3]["case"], kv[0]))


def only_on(name):
    return f"n/a ({' and '.join(WORKLOADS[name]['builds'])} only)"


def print_info(item, d, build, values, labels):
    for metric in sorted(d["info"]):
        medians = {label: values.get((item, metric, build, label)) for label in labels}
        shown = ", ".join(f"{label} {statistics.median(v.values()):.1f}" if v else f"{label} n/a"
                          for label, v in medians.items())
        print(f"INFO {item} {metric} {build}: {shown} (median; not judged)")


def print_threads(rows):
    """One INFO THREADS line per workload, build and label: the median of each group over the rounds."""
    by = {}
    for r in rows:
        by.setdefault((r["workload"], r["build"], r["binary"]), {}).setdefault(r["group"], []).append(r)

    def med(group, column):
        values = [float(r[column]) for r in group if r[column] != ""]
        return statistics.median(values) if values else math.nan

    for (spec, build, label), groups in by.items():
        g = {name: (med(groups[name], "cpu_ms"), med(groups[name], "share") * 100) for name in THREAD_GROUPS}
        print(f"INFO THREADS {spec} {build} {label}: main {g['main'][0]:.1f} ({g['main'][1]:.1f}%),"
              f" render {g['render'][0]:.1f}, physics {g['physics'][0]:.1f},"
              f" WorkerThreadPool {g['WorkerThreadPool'][0]:.1f} ({g['WorkerThreadPool'][1]:.1f}%),"
              f" other {g['other'][0]:.1f} ({g['other'][1]:.1f}%)"
              " (median over rounds; render and physics are parts of main; not judged)")


def summarize_aa(args, items, builds, values, n_of, meta):
    """A/A floors; with --layout K the twin is layout twin K and only layout| keys are written (never A/A keys)."""
    summary, floors = [], load_floors(args.floors)
    machine, date = floor_meta(meta), time.strftime("%Y-%m-%d")
    layout = getattr(args, "layout", None)
    print()
    for item, (spec, name, params, d) in items:
        for build in sorted(builds):  # build types are never pooled
            for metric in sorted(d["metrics"]):
                if not runs_on(name, build):
                    print(f"FLOOR {item} {metric} {build}: {only_on(name)}")
                    summary.append({"workload": item, "metric": metric, "build": build, "n": 0, "control_median": "",
                                    "aa_median": "", "median_diff": "", "wins": "", "losses": "",
                                    "floor": only_on(name)})
                    continue
                control = values.get((item, metric, build, "control"), {})
                twin = values.get((item, metric, build, "aa"), {})
                diffs = paired_diffs(control, twin)
                wins, losses = wins_losses(diffs)
                floor = floor_from_aa(diffs) if len(diffs) >= MIN_ROUNDS else None
                row = {
                    "workload": item, "metric": metric, "build": build, "n": len(diffs),
                    "control_median": statistics.median(control.values()) if control else "",
                    "aa_median": statistics.median(twin.values()) if twin else "",
                    "median_diff": statistics.median(diffs) if diffs else "",
                    "wins": wins, "losses": losses, "floor": "" if floor is None else floor,
                }
                summary.append(row)
                if diffs:
                    print(f"{item} {metric} {build}: control {row['control_median']:.3f}, aa {row['aa_median']:.3f},"
                          f" median diff {row['median_diff'] * 100:+.2f}%, wins {wins} losses {losses}")
                shown = "INCOMPLETE" if floor is None else f"{floor * 100:.2f}%"
                if layout and floor is not None:
                    shown += f" layout twin {layout}, bias {abs(row['median_diff']) * 100:.2f}%"
                print(f"FLOOR {item} {metric} {build}: {shown} (n={len(diffs)})")
                if floor is not None:
                    key = floor_key(name, d["case"], metric, build, COMPILER)
                    entry = {"workload": name, "case": d["case"], "metric": metric, "build": build,
                             "compiler": COMPILER, "floor": floor, "n": len(diffs), "date": date, **machine}
                    if layout:
                        merge_layout_floor(floors, LAYOUT + key, {**entry, "bias": abs(row["median_diff"]),
                                                                  "variants": [layout]}, machine)
                    else:
                        floors[key] = entry
            if runs_on(name, build):
                print_info(item, d, build, values, ("control", "aa"))
    if args.write_floors:
        Path(args.floors).parent.mkdir(parents=True, exist_ok=True)
        Path(args.floors).write_text(json.dumps(floors, indent=2, sort_keys=True) + "\n", encoding="utf-8", newline="\n")
        print(f"Floors written to {args.floors}")
    return summary


def pct(value):
    """A floor as a percentage, or the token that stands for it."""
    return value if isinstance(value, str) else f"{value * 100:.2f}%"


def summarize_compare(args, items, builds, values, n_of, meta, label, na=None):
    """One candidate (label) against the control; the other candidates' values are never read. With na (the
    reference's (spec, build) -> n/a reason) the side is information only: no floor or verdict() is read, every row
    is rule "info", verdict "INFO" (or n/a with the reason), plus ratio = its median / the control's (BENCH-15)."""
    if na is not None:
        return summarize_reference(items, builds, values, label, na)
    floors = load_floors(args.floors)
    machine = floor_meta(meta)
    targets = set(args.target.split(","))
    summary = []

    def median(series):
        return statistics.median(series.values()) if series else float("nan")

    for item, (spec, name, params, d) in items:
        for build in sorted(builds):
            for metric in sorted(d["metrics"]):
                # The accept rule judges the target's time metric; memory and other workloads get the regression rule.
                is_target = (spec in targets or item in targets) and metric == d["time"]
                if not runs_on(name, build):
                    print(f"VERDICT {item} {metric} {build}: {only_on(name)}")
                    summary.append({
                        "workload": item, "metric": metric, "build": build, "n": 0,
                        "candidate_median": "", "control_median": "", "median_diff": "",
                        "wins": "", "losses": "", "aa_floor": "", "layout_floor": "", "floor": "",
                        "rule": "accept" if is_target else "regression", "verdict": only_on(name),
                    })
                    continue
                cand, ctrl = (values.get((item, metric, build, side), {}) for side in (label, "control"))
                diffs = paired_diffs(ctrl, cand)
                wins, losses = wins_losses(diffs)
                aa_floor, layout_floor, floor = effective_floor(
                    floors, floor_key(name, d["case"], metric, build, COMPILER), machine, n_of[spec])
                token = verdict(diffs, None if isinstance(floor, str) else floor, is_target)
                if token == "NO-FLOOR":
                    token = floor  # NO-FLOOR, RE-MEASURE-AA (machine changed since the A/A run) or NO-LAYOUT-FLOOR
                med = statistics.median(diffs) if diffs else float("nan")
                shown_floor = f"{pct(floor)} (A/A {pct(aa_floor)}, layout {pct(layout_floor)})"
                print(f"{item} {metric} {build}: {label} {median(cand):.3f}, control {median(ctrl):.3f};"
                      f" {label} vs control {med * 100:+.2f}%"
                      f" (wins {wins} losses {losses} of {len(diffs)}, k={wins_needed(len(diffs))});"
                      f" floor {shown_floor};"
                      f" {'accept' if is_target else 'regression'} rule")
                print(f"VERDICT {item} {metric} {build}: {token}", flush=True)
                summary.append({
                    "workload": item, "metric": metric, "build": build, "n": len(diffs),
                    "candidate_median": median(cand), "control_median": median(ctrl),
                    "median_diff": med, "wins": wins, "losses": losses,
                    "aa_floor": "" if isinstance(aa_floor, str) else aa_floor,
                    "layout_floor": "" if isinstance(layout_floor, str) else layout_floor,
                    "floor": "" if isinstance(floor, str) else floor, "rule": "accept" if is_target else "regression",
                    "verdict": token,
                })
            if runs_on(name, build):
                print_info(item, d, build, values, (label, "control"))
    return summary


def summarize_reference(items, builds, values, label, na):
    summary = []
    for item, (spec, name, params, d) in items:
        for build in sorted(builds):
            for metric in sorted(d["metrics"]):
                row = {"workload": item, "metric": metric, "build": build, "n": 0, "candidate_median": "",
                       "control_median": "", "median_diff": "", "wins": "", "losses": "", "aa_floor": "",
                       "layout_floor": "", "floor": "", "rule": "info", "verdict": "INFO", "ratio": ""}
                summary.append(row)
                if not runs_on(name, build) or (spec, build) in na:
                    row["verdict"] = only_on(name) if not runs_on(name, build) else f"n/a ({label}: {na[spec, build]})"
                    print(f"REF {item} {metric} {build}: {row['verdict']}")
                    continue
                ref, ctrl = (values.get((item, metric, build, side), {}) for side in (label, "control"))
                diffs = paired_diffs(ctrl, ref)
                row["n"] = len(diffs)
                row["wins"], row["losses"] = wins_losses(diffs)
                if diffs:
                    row["median_diff"] = statistics.median(diffs)
                if ref:
                    row["candidate_median"] = statistics.median(ref.values())
                if ctrl:
                    row["control_median"] = statistics.median(ctrl.values())
                if ref and ctrl:
                    row["ratio"] = row["candidate_median"] / row["control_median"]
                ref_m, ctrl_m, ratio = (f"{row[k]:.3f}" if row[k] != "" else "n/a"
                                        for k in ("candidate_median", "control_median", "ratio"))
                print(f"REF {item} {metric} {build}: {label} {ref_m}, control {ctrl_m};"
                      f" ratio {label}/control {ratio} (information only)", flush=True)
            if runs_on(name, build) and (spec, build) not in na:
                print_info(item, d, build, values, (label, "control"))
    return summary


def summarize_counts(mode, items, builds, counts, label="candidate"):
    """COUNTS lines: A/A determinism in aa mode, the D-06 count rule (candidate label vs control) in compare mode."""
    summary = []
    for item, (_, name, _, d) in items:
        for build in sorted(b for b in builds if runs_on(name, b)):
            for metric in sorted(d["counts"]):
                series = {column: counts.get((item, metric, build, side), {})
                          for column, side in (("control", "control"), ("aa", "aa"), ("candidate", label))}
                shown = {column: f"{min(s.values())}..{max(s.values())}" if s else "n/a" for column, s in series.items()}
                if mode == "aa":
                    token = aa_counts(series["control"], series["aa"])
                    print(f"COUNTS {item} {metric} {build}: {token} (control {shown['control']}, aa {shown['aa']})")
                else:
                    token = compare_counts(series["control"], series["candidate"])
                    print(f"COUNTS {item} {metric} {build}: {label} {shown['candidate']}, control {shown['control']}")
                    print(f"VERDICT {item} {metric} {build}: {token}", flush=True)
                summary.append({"workload": item, "metric": metric, "build": build, "verdict": token,
                                **{f"{column}_counts": shown[column] for column in series}})
    return summary


# --- container micro-benchmark (BENCH-04): one standalone process prints every case ---

MICRO_SOURCE = ROOT / "devtools/bench/micro/containers_bench.cpp"
# The container and String sources the harness compiles from the tree; their sha256 goes into meta.json.
MICRO_HEADERS = (
    "core/templates/vector.h", "core/templates/cowdata.h", "core/templates/a_hash_map.h", "core/templates/hash_map.h",
    "core/templates/hash_set.h", "core/templates/hashfuncs.h", "core/templates/hashfuncs.cpp",
    "core/templates/rb_map.h", "core/templates/rb_set.h", "core/templates/list.h", "core/templates/local_vector.h",
    "core/string/ustring.h", "core/string/ustring.cpp", "thirdparty/xxhash/xxhash.h",
)
# Not the whole String TU (it needs Variant, translation and OS): only these definitions, verbatim.
STRING_METHODS = (
    "bool String::operator==(const String &p_str) const",
    "uint32_t String::hash() const",
    "bool String::operator<(const char32_t *p_str) const",
    "bool String::operator<(const String &p_str) const",
)
# core/os/fork_mimalloc.c is C and compiles mimalloc unless the side's defines set FORK_BACKEND_ALLOCATOR to 0.
MICRO_TREE_INPUTS = ("core/os/memory.cpp", "core/os/fork_alloc_counters.cpp", "core/os/fork_mimalloc.c",
                     "core/profiling/profiling.gen.h")
MICRO_FIELDS = ("ns_per_op", "operations", "live_bytes", "allocs", "checksum")
MICRO_PARITY = ("operations", "checksum", "live_bytes", "allocs")
MICRO_BUILD = "standalone"  # the build field of a micro floor key
MICRO_KEYS = ("i64", "ptr", "str")
MICRO_OPS = ("insert", "hit", "miss", "erase", "churn", "iterate", "copy", "push")
CONTROL_OPS = ("insert", "hit", "miss", "iterate")
ORDERED_CONTAINERS = ("rbmap", "rbset")
ORDERED_CONTROLS = ("gtl_btree", "std_map")
HASH_CASES = "hash_bytes_"  # a candidate may change the byte hash, so their checksums are not compared across sides


def parse_case(name):
    """(container, key, op, N) of a matrix case <container>_<key>_<op>_<N>, or None (string_copy_*, hash_bytes_*)."""
    parts = name.rsplit("_", 3)
    if len(parts) != 4 or parts[1] not in MICRO_KEYS or parts[2] not in MICRO_OPS or not parts[3].isdigit():
        return None
    return parts[0], parts[1], parts[2], int(parts[3])


def micro_mismatch(ref, rows, fields, skip_checksum=False):
    """The first difference between two harness outputs on fields, or None."""
    if [r["case"] for r in ref] != [r["case"] for r in rows]:
        return "the case list differs"
    for a, b in zip(ref, rows):
        for field in fields:
            if field == "checksum" and skip_checksum and a["case"].startswith(HASH_CASES):
                continue
            if a[field] != b[field]:
                return f"{a['case']} {field} {a[field]} != {b[field]}"
    return None


def micro_check(refs, label, rows, first, cross):
    """Stop the series unless rows repeat the label's first process exactly and do the first side's work."""
    refs.setdefault(label, rows)
    problem = micro_mismatch(refs[label], rows, MICRO_PARITY)
    if problem:
        raise RuntimeError(f"Non-repeatable workload in {label}: {problem}")
    problem = micro_mismatch(refs[first], rows, cross, skip_checksum=True)
    if problem:
        raise RuntimeError(f"{label} and {first} ran different workloads: {problem}")


def micro_rows(result):
    """The harness CSV as row dicts; a failed process raises (micro processes are deterministic)."""
    lines = result["output"].splitlines()
    fail = next((line for line in lines if line.startswith("BENCH_FAIL")), None)
    if result["timed_out"] or result["returncode"] or fail:
        reason = fail or ("timeout" if result["timed_out"] else f"exit code {result['returncode']}")
        raise RuntimeError(f"Micro harness failed: {reason}")
    header = "case," + ",".join(MICRO_FIELDS)
    if header not in lines:
        raise RuntimeError(f"No harness header {header!r} in the output")
    rows = []
    for line in lines[lines.index(header) + 1 :]:
        values = line.split(",")
        if len(values) != len(MICRO_FIELDS) + 1:
            raise RuntimeError(f"Bad harness line {line!r}")
        row = dict(zip(("case", *MICRO_FIELDS), values))
        if not (math.isfinite(float(row["ns_per_op"])) and float(row["ns_per_op"]) > 0 and int(row["operations"]) > 0):
            raise RuntimeError(f"Invalid timing: {line}")
        rows.append(row)
    return rows


def fastest_controls(medians):
    """case -> (ratio of its median to the fastest matching ctl_ row, that row) for Godot cases with controls.
    Ordered containers (RBMap, RBSet) are matched with the ordered controls only, hash containers with the hash ones."""
    out = {}
    for case, ns in medians.items():
        parsed = parse_case(case)
        if not parsed or parsed[0].startswith("ctl_") or parsed[2] not in CONTROL_OPS:
            continue
        container, key, op, n = parsed
        ordered = container in ORDERED_CONTAINERS
        ctl = {c: v for c, v in medians.items() if c.startswith("ctl_") and parse_case(c)[1:] == (key, op, n)
               and (parse_case(c)[0][len("ctl_"):] in ORDERED_CONTROLS) == ordered}
        if ctl:
            best = min(ctl, key=ctl.get)
            out[case] = (ns / ctl[best], best)
    return out


def layout_sentinel(summary):
    """(control rows beyond their floor, control rows with a floor) in a compare summary (Pitfall 2)."""
    # The A/A floor, not the effective floor: a layout floor would blunt the sentinel (03.1-REVIEW WR-02).
    rows = [r for r in summary if r["workload"].startswith("micro/ctl_") and r["aa_floor"] != "" and r["n"]]
    return sum(abs(r["median_diff"]) > r["aa_floor"] for r in rows), len(rows)


def micro_counts(cases, control_rows, candidate_rows, label):
    """counts.csv rows of one micro candidate: live_bytes and allocs of its first process against the control's."""
    ctrl_of, cand_of = ({r["case"]: r for r in rows} for rows in (control_rows, candidate_rows))
    count_rows = []
    for case in cases:
        ctrl, cand = ctrl_of[case], cand_of[case]
        for field in ("live_bytes", "allocs"):
            token = "INCREASE" if int(cand[field]) > int(ctrl[field]) else "NO-INCREASE"
            count_rows.append({"workload": f"micro/{case}", "metric": field, "build": MICRO_BUILD,
                               "control": ctrl[field], "candidate": cand[field], "verdict": token})
            if cand[field] != ctrl[field]:
                print(f"COUNTS micro/{case} {field}: control {ctrl[field]}, {label} {cand[field]}: {token}")
    return count_rows


def extract_string_methods(ustring_cpp, dest):
    text = ustring_cpp.read_text(encoding="utf-8")
    methods = []
    for signature in STRING_METHODS:
        found = re.findall(r"^" + re.escape(signature) + r" \{\n.*?^\}", text, re.MULTILINE | re.DOTALL)
        if len(found) != 1:
            raise RuntimeError(f"Cannot extract the String method {signature} from {ustring_cpp}")
        methods.append(found[0])
    dest.write_text('#include "core/string/ustring.h"\n\n' + "\n\n".join(methods) + "\n", encoding="utf-8")


def sha_file(path):
    # In chunks: a whole-file read of the 569 MB level pack made the runner's peak RSS what Linux reports as every
    # smaller child's (bench_linux.child_peak_bytes).
    with open(path, "rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def rel(path):
    path = Path(path)
    return path.relative_to(ROOT).as_posix() if path.is_relative_to(ROOT) else path.as_posix()


def control_includes():
    """(include directories, pin info) of the third-party controls, fetched and checked against their pins."""
    dirs, info = [], {}
    for name in CONTROLS:
        pin, path = PINS[name], fetch(name)
        if "include_marker" in pin:
            found = sorted((path / "x").glob(f"*/{pin['include_marker']}"))
            if len(found) != 1:
                raise RuntimeError(f"No single {pin['include_marker']} in {rel(path)}: the archive changed shape")
            include = found[0].parents[len(Path(pin["include_marker"]).parts) - 1]
        else:
            include = path / pin["include"]
        dirs.append(include)
        info[name] = {"version": pin["version"], "license": pin["license"], "url": pin["url"],
                      **{k: pin[k] for k in ("commit", "sha256") if k in pin}, "include": rel(include)}
    return dirs, info


def build_micro(side, build_dir, controls):
    """Compile one side; returns its meta entry (sources and their sha256)."""
    shutil.rmtree(build_dir, ignore_errors=True)
    build_dir.mkdir(parents=True)
    string_methods = build_dir / "string_methods.cpp"
    extract_string_methods(ROOT / "core/string/ustring.cpp", string_methods)
    modern = int("uint64_t hash_buffer64(" in (ROOT / "core/templates/hashfuncs.h").read_text(encoding="utf-8"))
    inputs = [MICRO_SOURCE, ROOT / "core/os/memory.cpp", ROOT / "core/os/fork_alloc_counters.cpp", string_methods,
              ROOT / "core/templates/hashfuncs.cpp", ROOT / "core/os/fork_mimalloc.c"]
    includes = [ROOT, ROOT / "platform" / PLATFORM, ROOT / "thirdparty/mimalloc/include"] + controls
    defines = [f"BENCH_MODERN_HASH={modern}"] + (["BENCH_CONTROLS"] if controls else []) + side["defines"]
    version = osb.compile_micro(build_dir, inputs, includes, defines)
    sources = {name: sha_file(ROOT / name) for name in (rel(MICRO_SOURCE), *MICRO_TREE_INPUTS, *MICRO_HEADERS)}
    return {"label": side["label"], "commit": side["commit"], "exe": rel(build_dir / osb.MICRO_EXE),
            "defines": defines, "flags": osb.MICRO_FLAGS + osb.MICRO_LINK,
            "c_flags": osb.MICRO_C_FLAGS,
            "cl_version" if COMPILER == "msvc" else "compiler_version": version, "sources": sources}


def run_micro(args, sides):
    mask = osb.p_core_mask()
    checks, problems = run_checks(mask, args.max_load)
    if problems:
        raise RuntimeError("Refusing to start; nothing was changed.\n" + "\n".join(problems))
    out = Path(args.out).resolve()
    controls, control_info = control_includes()
    print(f"CONTROLS {', '.join(control_info) or 'none (run bench.py fetch)'}", flush=True)
    built = {}
    for side in sides:
        print(f"BUILD micro {side['label']}", flush=True)
        built[side["label"]] = build_micro(side, out / "build" / side.get("dir", side["label"]), controls)
    labels = [side["label"] for side in sides]
    checks["home_mask"] = hex(osb.set_home_affinity(mask))
    meta = {**machine_meta(mask), **checks, "timestamp_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
            "runner_args": vars(args), "binaries": list(built.values()), "controls": control_info,
            "base_defines": getattr(args, "base_defines", ""),
            "control_variant": base_variant(args.base_defines) if getattr(args, "base_defines", "") else None}
    (out / "meta.json").write_text(json.dumps(meta, indent=2, default=str), encoding="utf-8")
    # Every side must still match what was built ("changed after build").
    for side in sides:
        for name, digest in built[side["label"]]["sources"].items():
            if sha_file(ROOT / name) != digest:
                raise RuntimeError(f"{name} changed after the {side['label']} build")

    raw, values, clocks, refs = [], {}, {}, {}
    cross = MICRO_PARITY if args.aa else ("operations", "checksum")  # compare: memory is a result, not a failure

    def run_round(rnd, order):
        osb.ensure_idle()
        sampler = probe(lambda: osb.ClockSampler(mask))
        for position, label in enumerate(order, 1):
            result = osb.run_pinned([str(ROOT / built[label]["exe"])], ROOT, mask, TIMEOUT_S)
            if result["child_mask"] != mask:
                raise RuntimeError(f"Child affinity {hex(result['child_mask'])}, expected {hex(mask)}")
            rows = micro_rows(result)
            micro_check(refs, label, rows, labels[0], cross)
            tag = "cold" if rnd == 0 else f"r{rnd}"
            print(f"[{tag}] micro {label:9} cases={len(rows)} wall_s={result['wall_s']:.2f}"
                  f" peak_ws_mb={result['peak_ws_bytes'] / 1048576:.0f}", flush=True)
            for row in rows:
                raw.append({"round": rnd, "position": position, "binary": label, **row,
                            "wall_s": f"{result['wall_s']:.3f}"})
                if rnd > 0:
                    values.setdefault((f"micro/{row['case']}", "ns_per_op", MICRO_BUILD, label), {})[rnd] = \
                        float(row["ns_per_op"])
        clocks[rnd] = UNAVAILABLE if sampler == UNAVAILABLE else probe(sampler.stop)

    print(f"ORDER round 1: {', '.join(labels)}; even rounds reversed", flush=True)
    run_round(0, labels)  # the warm-up pair (cold), discarded
    print_rules(args.samples)
    for rnd in range(1, args.samples + 1):
        run_round(rnd, labels if rnd % 2 else labels[::-1])
    flags = clock_flags(clocks)
    for entry in raw:
        mhz = clocks[entry["round"]]
        entry["clock_mhz"] = mhz if mhz == UNAVAILABLE else f"{mhz:.0f}"
        entry["clock_flag"] = flags[entry["round"]]
    write_csv(out / "raw.csv", raw)
    meta["clock_mhz"] = {str(r): (m if m == UNAVAILABLE else round(m)) for r, m in clocks.items()}
    (out / "meta.json").write_text(json.dumps(meta, indent=2, default=str), encoding="utf-8")

    cases = [row["case"] for row in refs[labels[0]]]
    items = [(f"micro/{case}", ("micro", "micro", [], {"case": case, "metrics": ("ns_per_op",), "counts": (),
                                                        "info": (), "time": "ns_per_op"})) for case in cases]
    n_of, builds = {"micro": args.samples}, [MICRO_BUILD]
    medians = {case: statistics.median(values[(f"micro/{case}", "ns_per_op", MICRO_BUILD, "control")].values())
               for case in cases}
    ratios = fastest_controls(medians)  # control binary only: the same for every candidate
    for case, (ratio, best) in ratios.items():
        print(f"RATIO micro/{case}: {ratio:.2f}x the fastest control ({best}, control binary medians)")

    def with_ratios(summary):
        for row in summary:
            ratio, best = ratios.get(row["workload"][len("micro/"):], ("", ""))
            row["fastest_control"], row["ratio_to_fastest_control"] = best, ratio
        return summary

    if args.aa:
        write_csv(out / "summary.csv", with_ratios(summarize_aa(args, items, builds, values, n_of, meta)))
        print(f"\nraw.csv, summary.csv and meta.json in {out}")
        return
    for side in sides[:-1]:  # each candidate against the shared control, as if it ran alone
        label = side["label"]
        print(f"\nCANDIDATE {label}: {' '.join(side['defines'])}")
        summary = with_ratios(summarize_compare(args, items, builds, values, n_of, meta, label))
        moved, total = layout_sentinel(summary)
        print(f"LAYOUT-SENTINEL {label}: {moved} of {total} control rows moved" + (
            " (the run measured code layout, Pitfall 2)" if moved else "") + ("" if total else " (no control floors)"))
        write_candidate(out, label, summary, micro_counts(cases, refs["control"], refs[label], label))
    print(f"\nraw.csv and meta.json in {out}; summary.csv and counts.csv in {out / '<candidate>'}")


# --- profile: a sampling profile of one workload (BENCH-07), with its family shares (BENCH-10) ---


def profile_stem(spec, build):
    return spec.replace(":", "_").replace("/", "_") + "." + build


def run_profile(args, _sides):
    """Start the bench control exe (--variant: bench.<name>) pinned, attach sampler.exe to its PID, end it,
    analyze the TSV."""
    name, params = parse_workload(args.workload)
    w = WORKLOADS[name]
    if not runs_on(name, args.build):
        raise RuntimeError(f"{name} runs only on {', '.join(w['builds'])}")
    variant = args.variant
    suffix = "bench" + (f".{variant}" if variant else "")
    exe = osb.engine_exe(args.build, suffix + (".tests" if is_tests(name) else ""))
    if not exe.is_file():
        shown = f" -Variant {variant} -Defines <its macros>" if variant else ""
        how = (f"devtools\\build\\build.ps1 -Bench{' -Tests' if is_tests(name) else ''}{shown} -Target {args.build}"
               if os.name == "nt" else " ".join(osb.build_args(args.build, variant, None, None, is_tests(name))))
        raise RuntimeError(f"Missing {exe.relative_to(ROOT)}: build it with {how} (profile never builds)")
    mask = osb.p_core_mask()
    checks, problems = run_checks(mask, args.max_load, perf=True)
    if problems:
        raise RuntimeError("Refusing to start; nothing was changed.\n" + "\n".join(problems))
    sampler = osb.sampler_exe()
    checks["home_mask"] = hex(osb.set_home_affinity(mask))  # the runner and the sampler stay off the bench CPUs
    out = Path(args.out).resolve()
    ctx = {"out": out, "label": variant or "control", "round": 0}
    prepare_scene_project()
    if name == "gdbench":
        ctx["gdbench"], _ = prepare_gdbench()
    if name == "editor_startup":
        prepare_editor_projects(out, [ctx["label"]])
    if name == "level":
        ctx["level"], _ = prepare_level(out, mask, [ctx["label"]])
    form = w["profile"]
    if form == "frames":
        ctx["frames"] = PROFILE_FRAMES
    command = w["command"](exe, params, ctx)
    stem = out / (profile_stem(args.workload, args.build) + (f".{variant}" if variant else ""))
    tsv = stem.with_name(stem.name + ".tsv")
    print(f"PROFILE {args.workload} {exe.name} ({form})", flush=True)
    with open(stem.with_name(stem.name + ".log"), "w", encoding="utf-8") as log:
        if os.name != "nt":  # perf record, then perf script into the same TSV (bench_linux.perf_profile)
            proc, sampled = osb.perf_profile(sampler, command, mask, form, args.warmup, args.seconds, stem, log,
                                             TIMEOUT_S, env=process_env(name, ctx))
        else:
            proc = osb.start_pinned(command, ROOT, mask, stdout=log, env=process_env(name, ctx))
            try:
                if form == "frames":
                    time.sleep(args.warmup)
                    if proc.poll() is not None:
                        raise RuntimeError(f"{exe.name} ended during the warm-up (exit {proc.returncode});"
                                           f" see {log.name}")
                seconds = args.seconds if form == "frames" else TIMEOUT_S  # launch: the sampler stops when it exits
                sampled = subprocess.run([str(sampler), str(proc.pid), str(seconds), str(args.interval_us), str(tsv),
                                          str(exe.parent)], capture_output=True, text=True)
            finally:
                if proc.poll() is None:
                    proc.kill()  # the runner's own child only
                proc.wait()
    if sampled.returncode != 0 or not tsv.is_file():
        raise RuntimeError(f"{Path(sampler).name} failed (exit {sampled.returncode}): {sampled.stderr.strip()}")
    meta_path = out / "meta.json"
    meta = json.loads(meta_path.read_text(encoding="utf-8")) if meta_path.is_file() else {"profiles": {}}
    meta.update({**machine_meta(mask), **checks})
    meta["profiles"][stem.name] = {
        "workload": args.workload, "build": args.build, "variant": variant, "exe": exe.name, "form": form,
        "command": command[1:],
        "pid": proc.pid, "returncode": proc.returncode, "sampler": sampled.stdout.strip(),
        "seconds": args.seconds if form == "frames" else None, "warmup_s": args.warmup if form == "frames" else 0,
        "interval_us": args.interval_us, "timestamp_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "runner_args": vars(args),
    }
    meta_path.write_text(json.dumps(meta, indent=2), encoding="utf-8")
    summary = subprocess.run([sys.executable, str(ANALYZE), str(tsv), "summary"], capture_output=True, text=True,
                             check=True).stdout
    stem.with_name(stem.name + ".summary.txt").write_text(summary, encoding="utf-8")
    families = subprocess.run([sys.executable, str(ANALYZE), str(tsv), "families", "--json",
                               str(stem.with_name(stem.name + ".families.json"))], capture_output=True, text=True,
                              check=True).stdout
    print(sampled.stdout.strip())
    print(families, end="", flush=True)


def run_check(args):
    mask = osb.p_core_mask()
    values, problems = run_checks(mask, args.max_load, perf=True)  # check covers counters and profiles too
    try:
        osb.acquire_lock(OUT / ".lock").close()
        values["runner_lock"] = "free"
    except RuntimeError as error:
        problems.append(str(error))
    meta = machine_meta(mask)
    shown = ("msvc_toolset", "vs_version") if os.name == "nt" else ("compiler_version", "distribution", "temperature")
    for key, value in {**values, **{k: meta[k] for k in ("cpu", "bios", "microcode", "os_build", *shown,
                                                          "python")}}.items():
        print(f"{key}: {value}")
    for problem in problems:
        print(f"REFUSE: {problem}")
    print("CHECK " + ("FAILED" if problems else "OK"))
    return 1 if problems else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    check = sub.add_parser("check", help="read and print the machine state the series need; change nothing")
    aa = sub.add_parser("aa", help="A/A noise floor: control against a same-source twin")
    compare = sub.add_parser("compare", help="one or more candidates and one same-source control; a verdict per"
                             " candidate against the control")
    sub.add_parser("fetch", help="fetch every pinned third-party source into devtools/out/bench/src/ and check it")
    micro = sub.add_parser("micro", help="container micro-benchmark: --aa, or candidates and one control")
    prof = sub.add_parser("profile", help="sampling profile of one workload with its family shares (no build)")
    judge = sub.add_parser("verdict", help="PASS (exit 0), FAIL (1), no summary.csv (2) or UNJUDGED (3) of a finished"
                           " series from its summary.csv; --rule allocator reads the allocator rule (template_release"
                           " scene, script, level and bullets rows; peak_ws_mb at most +15%%)")
    judge.add_argument("--series", required=True, help="the series directory")
    judge.add_argument("--rows", required=True, help="comma list of <workload>@<build> target rows,"
                       " e.g. script:script@template_release or micro/<case>@standalone")
    judge.add_argument("--rule", choices=tuple(RULES), default=None,
                       help="judge only the rows the rule covers; the others are information only")
    prof.add_argument("--workload", required=True, help="e.g. scene:instance:10000")
    prof.add_argument("--build", default="editor", choices=("editor", "template_release"))
    prof.add_argument("--variant", default=None,
                      help="profile bench.<name> (bench.<name>.tests for tests-build workloads), not the control")
    prof.add_argument("--seconds", type=float, default=15.0, help="sampling time of a frames workload")
    prof.add_argument("--warmup", type=float, default=3.0, help="seconds before sampling a frames workload")
    prof.add_argument("--interval-us", type=int, default=1000)
    prof.add_argument("--out", default=None)
    micro.add_argument("--aa", action="store_true", help="A/A floors: the control against a second control build")
    micro.add_argument("--layout", type=int, choices=(1, 2, 3), default=None,
                       help="with --aa: the twin is the control plus FORK_LAYOUT_PAD_MICRO=K (build dir layoutK);"
                            " writes only layout| keys")
    micro.add_argument("--candidate", action="append", default=[], metavar="NAME=DEFINES",
                       help="repeatable: a candidate (label and build directory NAME) compiled with the macros after"
                            " the first = (/D)")
    micro.add_argument("--base-defines", default="", help="space-separated baseline macros on control and candidates")
    micro.add_argument("--target", default="", help="comma list of micro/<case> items judged by the accept rule")
    micro.add_argument("--samples", type=int, default=11, help="rounds after the warm-up pair (at least 5)")
    micro.add_argument("--floors", default=str(DEFAULT_FLOORS))
    micro.add_argument("--write-floors", action="store_true", help="merge the measured floors into --floors")
    micro.add_argument("--out", default=None)
    for parsed in (check, aa, compare, micro, prof):
        parsed.add_argument("--max-load", type=float, default=MAX_LOAD_PCT,
                            help="refuse above this mean %% busy of the bench CPUs; floors and shares use the default")
        parsed.add_argument("--compiler", default=COMPILERS[0], choices=("msvc", "gcc", "clang"),
                            help=f"the build and floor key (default {COMPILERS[0]}; this OS: {', '.join(COMPILERS)})")
    for series in (aa, compare):
        series.add_argument("--workloads", required=True, help="comma list, e.g. scene:instance:10000, or all (SUITE)")
        series.add_argument("--builds", default="editor,template_release")
        series.add_argument("--rounds", type=int, default=None, help="n for every workload (default: planned)")
        series.add_argument("--budget", type=float, default=30.0, help="minutes of measurement allowed (D-03)")
        series.add_argument("--floors", default=str(DEFAULT_FLOORS))
        series.add_argument("--skip-build", action="store_true")
        series.add_argument("--out", default=None)
        series.add_argument("--counters", action="store_true",
                            help="Linux: one perf stat pass per binary and workload after the rounds (not judged)")
        series.add_argument("--pck", action="append", default=[], metavar="LABEL=PATH",
                            help="repeatable: the level .pck of one side (D-11); the control editor exports one for"
                                 " the sides without")
    aa.add_argument("--write-floors", action="store_true", help="merge the measured floors into --floors")
    aa.add_argument("--layout", type=int, choices=(1, 2, 3), default=None,
                    help="layout floor: the twin is the control plus FORK_LAYOUT_PAD=K (binary bench.layoutK);"
                         " writes only layout| keys")
    aa.add_argument("--build-only", action="store_true",
                    help="build the control and the twin, print BUILT lines and stop (no measuring)")
    compare.add_argument("--candidate", action="append", required=True, metavar="NAME=DEFINES",
                         help="repeatable: a candidate (build.ps1 -Variant NAME, binary bench.<NAME>) built with the"
                              " space-separated macros after the first =, e.g. upstream=FORK_BACKEND_ALLOCATOR=0")
    compare.add_argument("--target", required=True, help="comma list of workloads judged by the accept rule")
    compare.add_argument("--base-defines", default="",
                         help="space-separated baseline macros: the control builds as variant b<hash> with them,"
                              " every candidate with them plus its own")
    compare.add_argument("--build-only", action="store_true",
                         help="build the binaries the series needs, print BUILT lines and stop (no measuring)")
    compare.add_argument("--reference", default=None, metavar="SHA",
                         help="40-hex commit (official Godot) built in devtools/out/bench/wt/<sha7> with the same"
                              " flags and run as the side 'official': information only, never judged (BENCH-15)")
    args = parser.parse_args()
    if getattr(args, "compiler", COMPILER) not in COMPILERS:
        parser.error(f"--compiler {args.compiler} does not build on this OS (use {' or '.join(COMPILERS)})")
    if getattr(args, "counters", False) and os.name == "nt":
        parser.error("--counters reads perf stat (Linux only)")
    set_compiler(getattr(args, "compiler", COMPILER))
    if args.command == "check":
        raise SystemExit(run_check(args))
    if args.command == "fetch":
        for name, pin in PINS.items():
            shown = rel(fetch(name))
            what = "HEAD is the pin" if "commit" in pin else "size and sha256 are the pin"
            print(f"FETCH {name} {pin.get('commit', pin.get('sha256'))} ({pin['license']}) in {shown}: {what}")
        return
    if args.command == "verdict":
        try:
            parse_rows(args.rows)
        except ValueError as error:
            parser.error(str(error))
        code, lines = series_verdict(args.series, args.rows, args.rule)
        print("\n".join(lines))
        raise SystemExit(code)
    if args.command == "micro":
        return main_micro(parser, args)
    if args.command == "profile":
        try:
            parse_workload(args.workload)
        except ValueError as error:
            parser.error(str(error))
        return locked(args, run_profile, None)
    if args.rounds is not None and args.rounds < MIN_ROUNDS:
        parser.error(f"Use at least {MIN_ROUNDS} rounds: the sign test cannot pass below that")
    if args.workloads == "all":
        args.workloads = ",".join(SUITE)
    specs = args.workloads.split(",")
    for spec in specs:
        try:
            parse_workload(spec)
        except ValueError as error:
            parser.error(str(error))
    head = git("rev-parse", "HEAD").decode().strip()
    control = {"label": "control", "suffix": "bench", "variant": None, "defines": None, "commit": head}
    if args.command == "aa" and args.layout:
        sides = [control, {**control, "label": "aa", "suffix": f"bench.layout{args.layout}",
                           "variant": f"layout{args.layout}", "defines": f"FORK_LAYOUT_PAD={args.layout}"}]
    elif args.command == "aa":
        sides = [control, {**control, "label": "aa", "suffix": "bench.aa", "variant": "aa"}]
    else:
        unknown = set(args.target.split(",")) - set(specs)
        if unknown:
            parser.error(f"--target {', '.join(sorted(unknown))} is not in --workloads")
        try:
            pairs = parse_candidates(args.candidate)
        except ValueError as error:
            parser.error(str(error))
        base = args.base_defines.strip()
        if base and any(SUFFIX_NAMES.fullmatch(name) for name, _ in pairs):
            parser.error("A layoutK candidate is the layout twin binary: it takes no --base-defines")
        if base:
            control = {**control, "suffix": f"bench.{base_variant(base)}", "variant": base_variant(base),
                       "defines": base}
        sides = [{**control, "label": name, "suffix": f"bench.{name}", "variant": name,
                  "defines": merge_defines(base, defines)} for name, defines in pairs] + [control]
        if args.reference is not None:
            if not (REFERENCE_SHA.fullmatch(args.reference) and object_type(args.reference) == "commit"):
                parser.error(f"--reference {args.reference!r}: needs the full 40-hex sha of a commit")
            sides.insert(-1, {"label": "official", "suffix": "bench", "variant": None, "defines": None,
                              "commit": args.reference, "root": ensure_worktree(args.reference, not args.skip_build),
                              "reference": True})
    try:
        args.pck_labels = parse_pcks(args.pck, [side["label"] for side in sides])
    except ValueError as error:
        parser.error(str(error))
    locked(args, run_series, sides)


def set_compiler(name):
    global COMPILER
    COMPILER = osb.COMPILER = name  # bench_linux picks gcc or clang builds and binaries by it


def locked(args, run, sides):
    """One runner at a time; a series directory per run. An interrupted series writes no summary.csv."""
    lock = osb.acquire_lock(OUT / ".lock")  # held until the process ends
    stamp = time.strftime("%Y%m%d-%H%M%S", time.gmtime()) + "-" + args.command
    if args.out is None:
        args.out = str(series_dir(OUT / "profile" if args.command == "profile" else OUT, stamp))
    else:
        Path(args.out).mkdir(parents=True, exist_ok=True)
    try:
        run(args, sides)
    finally:
        lock.close()


def main_micro(parser, args):
    if args.samples < MIN_ROUNDS:
        parser.error(f"Use at least {MIN_ROUNDS} samples: the sign test cannot pass below that")
    if args.aa == bool(args.candidate):
        parser.error("Pass either --aa or at least one --candidate")
    if args.layout and not args.aa:
        parser.error("--layout measures a layout twin: pass it with --aa")
    try:
        pairs = parse_candidates(args.candidate)
    except ValueError as error:
        parser.error(str(error))
    if not (ROOT / "core/profiling/profiling.gen.h").is_file():
        parser.error("Missing core/profiling/profiling.gen.h (SCons-generated): build Godot once first")
    head = git("rev-parse", "HEAD").decode().strip()
    control = {"label": "control", "commit": head, "defines": []}
    if args.aa and args.layout:  # the harness's own pad (memory.cpp's FORK_LAYOUT_PAD would add a second one)
        sides = [control, {**control, "label": "aa", "dir": f"layout{args.layout}",
                           "defines": [f"FORK_LAYOUT_PAD_MICRO={args.layout}"]}]
    elif args.aa:
        sides = [control, {**control, "label": "aa"}]
    else:
        base = args.base_defines.split()
        if base:
            print(f"BASE {' '.join(base)} (control variant {base_variant(' '.join(base))})", flush=True)
        sides = [{**control, "label": name, "dir": name, "defines": merge_defines(" ".join(base), defines).split()}
                 for name, defines in pairs]
        sides.append({**control, "defines": base})
    locked(args, run_micro, sides)


if __name__ == "__main__":
    try:
        main()
    except RuntimeError as error:  # a refusal or a failed build: the reason, not a traceback
        print(f"REFUSE: {error}", flush=True)
        raise SystemExit(1) from None
