# Mistakes

* [A core change on the GDExtension call path passed every gate](/mistakes/gdextension-call-path-outside-the-gate.md) - no gate has a GDExtension or a release template; call-path changes get a review against GDExtension binds and a template_release build or a godot-cpp smoke

* [The forest pixel tests went stale when GPU occlusion became the default](/mistakes/pixel-tests-stale-after-default-change.md) - a default flip runs every pixel and stage test of its area and updates their disabled modes; a test failing before a change is fixed or recorded first

* [The export template was built before the new module](/mistakes/template-older-than-the-module.md) - build the template after the module's last config change; check the class is in the template before an exported run

* [A case run alone hid a per-frame cost](/mistakes/case-alone-hid-the-leak.md) - rerun the regressing sequence before calling it an artifact; print a new table's live count and span once

* [Ruled out scrolling with a jump smaller than the probe grid](/mistakes/jump-smaller-than-the-grid.md) - a short teleport scrolls the volume; move farther than the grid to reset it

* [Copy benchmark retained-byte omission](/mistakes/copy-benchmark-retained-bytes.md) - populate memory metrics per workload in untimed passes; zero defaults are not measured zero

* [Benchmark snapshot dependencies](/mistakes/benchmark-snapshot-dependencies.md) - validate infrastructure against original sources; declare generated prerequisites and optional dependency fingerprints

* [Bundled xxHash without XXH3](/mistakes/bundled-xxhash-without-xxh3.md) - inspect local feature defines; compare constexpr mixers against upstream references

Mistakes agents made in this project: what went wrong, why, and the rule
that prevents it. Read these before testing or measuring. Add one whenever
something goes wrong: a false claim, a wasted rebuild, a test that
measured the wrong thing, a correction from the user.
What worked is in [successes](/successes/).

* [Ran doctool with --gdscript-docs from the repository root](/mistakes/doctool-gdscript-docs-flag.md) - 567 stray XMLs and unrelated doc rewrites; use `--doctool .` alone and keep only the change's hunks

* [Bisected before reading the KB](/mistakes/bisected-before-reading-the-kb.md) - search kb/ for the symptom before any rebuild; GPU regressions: render graph switches first

* [Windows Compatibility Appraiser busied the bench CPUs](/mistakes/windows-appraiser-busies-bench-cpus.md) - on-demand scans from InventorySvc after new binaries are built; stop the service or wait them out, never raise --max-load

* [GUI clicks on a shared desktop](/mistakes/gui-clicks-on-a-shared-desktop.md) - only drive and capture the test window; stop when other apps are on screen

* [Editor theme validation](/mistakes/editor-theme-validation.md) - query the generated editor theme, not a Control's possibly null local theme

* [Build interpreter mismatch](/mistakes/python-build-interpreter.md) - check existing Python installations before installing SCons or rebuilding SDKs
* [Popup alpha without native composition](/mistakes/popup-alpha-without-native-composition.md) - compare desktop pixels as well as viewport alpha; account for screen origins
* [New translation-unit assumptions](/mistakes/new-translation-unit-assumptions.md) - check explicit includes, namespaces and container signatures in this fork
* [Native doc self-closing section](/mistakes/native-doc-self-closing-section.md) - validate embedded class help in editor startup as well as RST
* [Shared texture mip readback](/mistakes/shared-texture-mip-readback.md) - inspect owner mip chains, not assumed shared-view copy offsets
* [Deferred help after editor teardown](/mistakes/deferred-help-after-editor-teardown.md) - static worker callbacks need editor lifetime guards

* [Reported a bug from runs that hadn't converged](/mistakes/conclusions-from-unconverged-runs.md) - repeat and converge before claiming a difference
* [Metrics that measured noise](/mistakes/metric-measured-noise.md) - measure the noise floor first, then pick thresholds
* [Ran a GI test with auto exposure and real-time timing](/mistakes/uncontrolled-test-conditions.md) - pin everything that adapts or animates over time
* [Assumed shader cost scales with work](/mistakes/assumed-cost-scales-with-work.md) - measure the code compiled out first
* [Tuned for speed before checking flicker](/mistakes/tuned-speed-before-stability.md) - run the whole suite per variant
* [Test script bugs looked like engine bugs](/mistakes/script-bugs-taken-for-engine-bugs.md) - fail fast on script errors, check tests on known answers
* [Credited a fix on 3 runs of a noisy test](/mistakes/three-runs-of-a-noisy-test.md) - know the test's spread on the baseline first
* [Mixed up an encoding convention](/mistakes/encoding-convention-mismatch.md) - check the value range of shared helpers before pairing them
* [Quoting broke generated scripts](/mistakes/generated-code-quoting.md) - put code in files, make edits all-or-nothing
* [A test setting lived in the animation callback](/mistakes/test-setting-in-animation-callback.md) - still tests ran with the wrong sun; check one final image of a new scene
* [Single-flag benchmark runs measured the defaults](/mistakes/powershell-single-arg-splat.md) - cast splatted arguments to [string[]], call array-taking scripts in-process, check each flag took effect
* [A one-element array return ran the command "p"](/mistakes/powershell-one-element-array-return.md) - return arrays with the unary comma (`return , $a`); test one- and two-element results
* [A restored shader source didn't rebuild its generated header](/mistakes/stale-generated-shader-header.md) - touch restored files; check the .gen.h when a shader change doesn't show
* [Recorded a long run of a scene that couldn't show the problem](/mistakes/long-run-of-an-unfit-scene.md) - check one frame shows the effect before a long run
* [A per-frame readback callback outlived the renderer](/mistakes/readback-callback-after-renderer-teardown.md) - guard static async callbacks with a lifetime flag; resolve quit crashes with the event log and a map file
* [A walking test that didn't walk](/mistakes/motion-test-that-did-not-move.md) - check the first and last frames of a motion test differ as intended
* [A flicker metric that could not see the flicker](/mistakes/metric-blind-to-the-artifact.md) - check crops around each event; measure the artifact, not a proxy; reproduce the user's exact motion
* [Judged a scene-side change on renderer-bound frame time](/mistakes/renderer-bound-frame-for-scene-changes.md) - code layout moves windowed MeshInstance3D frames 2-11%; judge on `op` and headless runs with a layout control
* [Built and benched five variants of one milestone](/mistakes/iterated-builds-instead-of-design.md) - profile and estimate hot-path cost first, one design, one build, one control
* [An interrupted .NET build left its objects for the standard build](/mistakes/interrupted-mono-build-shared-objects.md) - standard and .NET builds share objects; after stopping a .NET build, delete outputs written since, then rebuild
* [A test scene that could not quit](/mistakes/test-scene-without-hard-quit.md) - give every automated run `--quit-after`, check for `SCRIPT ERROR` before looping
* [Static test expected a spot shadow pass every frame](/mistakes/cached-positional-shadows-in-tests.md) - positional shadows are cached; make the shadow dirty in frames that must render it
* [Camera-facing splats were wound as back faces](/mistakes/billboard-winding-under-cull-disabled.md) - wind generated billboards clockwise from the camera; `cull_disabled` flips NORMAL on back faces
* [Streaming pressure budget sized from the total data](/mistakes/pressure-budget-from-total-size.md) - measure per-view working sets before choosing a pressure budget
* [GPU stage check read timestamps after a texture readback](/mistakes/timestamps-after-texture-readback.md) - read RD timestamps before get_image(); a readback stalls and begins a new frame
* [Averaged noisy frames after the tonemapper](/mistakes/tonemapped-noise-averages-darker.md) - compare brightness in linear HDR at a fixed exposure; a reference must not depend on spp
* [GPU buffer copy followed by compute writes broke D3D12](/mistakes/d3d12-buffer-copy-then-compute-write.md) - seed a buffer that compute writes with buffer_update, not buffer_copy; run new GPU paths on D3D12 too
* [Built the fix before timing the stages](/mistakes/fix-before-locating-the-cost.md) - time the suspect with start and end timestamps before building a fix for it
* [A single-frame render info comparison passed by timing luck](/mistakes/single-frame-render-info-comparison.md) - compare late or cyclic counters as sums over whole cycles; isolate parts with switches in one build
* [The viewport's GPU time missed work recorded before the viewport](/mistakes/viewport-time-misses-pre-viewport-work.md) - measure whole-frame GPU time for features that record work outside the viewport; never one GPU timestamp per object
* [A benchmark ran with the feature it measures inactive](/mistakes/bench-without-the-feature-active.md) - check counters and timings are nonzero before printing numbers; shared mesh+material batches CLOD objects out of CLOD
* [Separate runs had an order bias; a draw count was taken for the cost](/mistakes/separate-runs-order-bias.md) - alternate A/B settings inside one process with an A/A floor; remove the suspected counter and measure again before naming a cause
* [Warm A/B runs on a new exe measured the driver cache](/mistakes/warm-runs-on-a-new-exe.md) - cold run first for every build; NVIDIA's driver cache is per exe
* [A relative benchmark-file path went to the project folder](/mistakes/relative-path-after-project-chdir.md) - pass absolute paths to the engine; a FLOOR line that reads INCOMPLETE is not a pass
* [A level driver quit right after freeing the level's audio](/mistakes/quit-right-after-freeing-audio.md) - free the scene, keep the tree running a fixed wall time, then quit; run a new driver several times alone first
* [A source pin named the tag object, not its commit](/mistakes/tag-object-as-commit-pin.md) - pin the `^{}` commit of an annotated tag; keep the rev-parse check; check an archive's sha256 against a second source
* [Benchmark build variants filled the disk](/mistakes/bench-variants-filled-the-disk.md) - check `disk_free_gb` before building variants (about 4 GB each); delete the objects and static libraries (`.obj` and `.lib`) of linked variants
* [A clock-flagged --write-floors run raised floors a repeat could not lower](/mistakes/flagged-floor-merge-cannot-be-undone.md) - copy floors.json before every --write-floors run and restore it before a repeat; rounds 0-5 and 6-11 run different workload mixes, so a split at round 6 is not throttling
* [Deleting the previous build's objects made the next build-only run rebuild it](/mistakes/deleted-prev-objects-rebuild.md) - keep a side's objects while a later --build-only names it; deleting them is fine only for sides that are measured with --skip-build
* [The first start of never-run bench exes made a cheap workload costly](/mistakes/first-start-of-new-exes-planned-n5.md) - start every new bench exe once before a series; the round plan reads the slowest cold process, and n = 5 against n = 11 floors reads RE-MEASURE-AA
* [Git Bash turned -LinkFlags "/MAP" into a path](/mistakes/git-bash-mangles-link-flags.md) - set MSYS_NO_PATHCONV=1 for build arguments that start with a slash; check the exe and map exist after a relink
* [Transient MSVC internal compiler errors in variant builds](/mistakes/transient-msvc-internal-compiler-errors.md) - a C1001 or cl.exe 0xC0000409 or 0xC000001D in a variant build gets one unchanged rerun before any code change
* [A profile ran a different command than its workload](/mistakes/profile-command-differs-from-workload.md) - profile with the measured command; check a summary's top directories are the workload's work
* [A version name change didn't reach the exe after an incremental build](/mistakes/version-name-incremental-build.md) - after changing version info in methods.py, delete the objects that use core/version.h (editor and tests builds); check the name in the output
* [A Linux build disk kept as an ext4 image on the NTFS drive](/mistakes/ext4-image-on-ntfs-build-disk.md) - Linux builds go on a real Linux partition, never an image file or mount on NTFS
* [An option list in a zsh variable reached the command as one argument](/mistakes/zsh-unquoted-args-not-split.md) - loops that keep options in a variable run under bash, or use an array
* [Linux peak memory of small workloads read the runner's own peak](/mistakes/child-peak-rss-inherits-the-runners.md) - keep the runner small (hash in chunks); a memory reading identical across binaries is the measurement; never keep a floor known to be wrong
* [pgrep -f and pkill -f matched the watching shell](/mistakes/pgrep-f-matches-its-own-shell.md) - match the real process anchored, or wait on the job; never pkill -f a pattern in the current command line
