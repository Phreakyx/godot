#!/usr/bin/env python3
"""Build the PhysX 5 SDK for linking into the godot_physx module.

The module links against a PhysX SDK built out of tree with the static CRT.
This script clones NVIDIA's PhysX repository at a pinned revision, drops in a
build preset tuned to match Godot, runs PhysX's own project generation and
CMake build, and prints the path to pass to scons as physx_sdk=.

    python modules/godot_physx/misc/build_physx.py [--gpu] [--blast] [--flow] [--alembic]
    scons platform=windows target=editor physx_sdk=<printed path> [physx_gpu=yes] [blast_sdk=<printed path>] [flow_sdk=<printed path>] [alembic_sdk=<printed path>]

The GPU build also needs the CUDA Toolkit (CUDA_PATH set or nvcc on PATH).
SCsub copies the GPU library next to the Godot binary for you.

--blast additionally builds the Blast SDK (runtime mesh fracture/destruction,
NvBlast + extensions, backing PhysXDestructible3D and its in-editor fracture
dialog) from this same checkout's blast/ subdirectory -- it's version-locked
to the same NVIDIA-Omniverse/PhysX release train as PhysX itself, so no
separate clone or ref pin is needed. SCsub copies its libraries next to the
Godot binary too.

--flow additionally builds NVIDIA Flow (sparse-grid smoke / fire / dust,
backing PhysXFlow3D) from the same checkout's flow/ subdirectory, with its own
build.bat / build.sh. flow_sdk= is that flow/ directory itself. Nothing is
linked -- nvflow / nvflowext are loaded at run time, and SCsub copies both
next to the Godot binary.

--alembic additionally builds Alembic and Imath (static, Ogawa only, the
static CRT on Windows as Godot links it), cloned at pinned tags into an
'alembic-sdk' directory beside the PhysX checkout. Only the editor links them,
for PhysXGroom's .abc importer; alembic_sdk= is their install directory.

The last thing printed is the scons command for everything built.

Run this script on the machine you're building the module for -- --platform
defaults to the host OS (windows / linuxbsd).

--platform android cross-builds the CPU SDK for Android arm64 with the NDK
Godot uses (ANDROID_HOME, or ANDROID_NDK_ROOT for another NDK; needs cmake and
ninja on PATH); with --blast, also Blast as static libraries, and with
--flow, Flow's two libraries (after Flow's own build for this machine, which
compiles its shaders). GPU and Alembic aren't available there. Use a separate
checkout (--src) from the desktop SDK's.

--platform macos / ios builds the CPU SDK for Godot's macOS and iOS export
templates; run it on a Mac with cmake and ninja on PATH. macOS gets universal
(arm64 + x86_64) libraries, iOS arm64 device libraries, both in PhysX's
bin/linux.aarch64 folder (PhysX builds Apple as its Linux target); with
--blast, also Blast as static libraries. No --gpu, --flow or --alembic there.

--arch arm64 builds for arm64 (the default on an arm64 machine). On Linux:
CPU PhysX, Blast as static libraries through misc/blast_android, and Flow; run
it on the arm64 machine itself, PhysX's Linux build uses this machine's
compiler. No --gpu on arm64. On Windows: CPU PhysX only (no GPU, Blast or
Flow), configured with CMake -A ARM64.

--compiler clang-cl (Windows, x86_64 or arm64) builds PhysX with clang-cl, the
compiler of Godot's Windows release binaries, from the LLVM install at
--llvm-path: CMake with Ninja inside a vcvarsall environment (MSVC's headers
and libraries; --vcvars-ver picks the toolset, CUDA 12.x on Visual Studio 2026
needs 14.44), into its own install folder (install/vc17win64-godot-clangcl[-gpu]
or vc17winarm64-godot-clangcl). With --gpu, PhysXGpu_64.dll's C++ is clang-cl
too; its CUDA code keeps cl.exe as nvcc's host compiler (nvcc on Windows takes
no other). --flow builds Flow with Visual Studio's ClangCL toolset and the same
LLVM; Blast keeps its own MSVC build. Use a separate checkout (--src) from an
MSVC SDK's: Blast and Flow write fixed folders.

--custom-py FILE writes the scons options of everything built to FILE, in the
format of Godot's custom.py, after the last SDK has built.
"""

import argparse
import hashlib
import os
import platform
import re
import shutil
import subprocess
import sys

# Pinned so a given godot_physx revision always builds against the same SDK.
PHYSX_REPO = "https://github.com/NVIDIA-Omniverse/PhysX.git"
PHYSX_REF = "ovphysx-0.5.11"  # PhysX SDK 5.10.0

# Alembic and Imath for the editor's groom importer (--alembic), pinned the same way.
ALEMBIC_REPO = "https://github.com/alembic/alembic.git"
ALEMBIC_REF = "1.8.12"
IMATH_REPO = "https://github.com/AcademySoftwareFoundation/Imath.git"
IMATH_REF = "v3.2.3"

HERE = os.path.dirname(os.path.abspath(__file__))
PRESET_DIR = os.path.join(HERE, "physx_presets")
PATCH_DIR = os.path.join(HERE, "physx_patches")


def host_arch():
    return "arm64" if platform.machine().lower() in ("arm64", "aarch64") else "x86_64"


def run(cmd, cwd, env=None):
    print("+ " + " ".join(cmd) + f"  (in {cwd})")
    subprocess.check_call(cmd, cwd=cwd, env=env)


def msvc_dev_env(arch, vcvars_ver):
    """The environment of Visual Studio's vcvarsall.bat for target arch (x86_64 / arm64), run from this machine, with
    toolset vcvars_ver (None: Visual Studio's default). Names are upper case (Windows names are case-insensitive and
    `set` prints Path). vcvarsall can exit 1 on a working install, so success is a cl.exe on its PATH."""
    vswhere = os.path.join(
        os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"),
        "Microsoft Visual Studio",
        "Installer",
        "vswhere.exe",
    )
    if not os.path.isfile(vswhere):
        sys.exit("no vswhere.exe at " + vswhere + " (install Visual Studio with the C++ workload)")
    vs = subprocess.check_output(
        [vswhere, "-latest", "-products", "*", "-property", "installationPath"], text=True
    ).strip()
    vcvarsall = os.path.join(vs, "VC", "Auxiliary", "Build", "vcvarsall.bat")
    if not os.path.isfile(vcvarsall):
        sys.exit("no vcvarsall.bat at " + vcvarsall + " (install Visual Studio's C++ workload)")
    names = {"x86_64": "x64", "arm64": "arm64"}
    target, host = names[arch], names[host_arch()]
    arg = target if host == target else f"{host}_{target}"
    if vcvars_ver:
        arg += " -vcvars_ver=" + vcvars_ver
    print(f"+ {vcvarsall} {arg}")
    out = subprocess.run(f'"{vcvarsall}" {arg} >nul && set', shell=True, capture_output=True, text=True)
    env = {}
    for line in out.stdout.splitlines():
        name, sep, value = line.partition("=")
        if sep and name:
            env[name.upper()] = value
    if "VCTOOLSINSTALLDIR" not in env or not shutil.which("cl", path=env.get("PATH", "")):
        sys.exit("vcvarsall.bat " + arg + " gave no MSVC environment:\n" + "\n".join(out.stdout.splitlines()[-10:]))
    return env


def build_alembic(base, jobs):
    """Clones and builds static Imath + Alembic under base, installed to base/install. Returns the install path."""
    install = os.path.join(base, "install")
    os.makedirs(base, exist_ok=True)
    for name, repo, ref in (("imath", IMATH_REPO, IMATH_REF), ("alembic", ALEMBIC_REPO, ALEMBIC_REF)):
        if not os.path.isdir(os.path.join(base, name, ".git")):
            run(["git", "clone", "--depth", "1", "--branch", ref, repo, name], cwd=base)
        else:
            print(f"using existing {name} checkout: {os.path.join(base, name)}")
    common = [
        "-DCMAKE_BUILD_TYPE=Release",
        "-DCMAKE_INSTALL_PREFIX=" + install,
        "-DCMAKE_PREFIX_PATH=" + install,
        # Godot links the static CRT on Windows, and builds position-independent code on Linux.
        "-DCMAKE_POLICY_DEFAULT_CMP0091=NEW",
        "-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded",
        "-DCMAKE_POSITION_INDEPENDENT_CODE=ON",
    ]
    projects = (
        ("imath", ["-DBUILD_SHARED_LIBS=OFF", "-DBUILD_TESTING=OFF", "-DPYTHON=OFF"]),
        (
            "alembic",
            [
                "-DALEMBIC_SHARED_LIBS=OFF",
                "-DUSE_HDF5=OFF",
                "-DUSE_TESTS=OFF",
                "-DUSE_BINARIES=OFF",
                "-DUSE_ARNOLD=OFF",
                "-DUSE_MAYA=OFF",
                "-DUSE_PRMAN=OFF",
                "-DUSE_PYALEMBIC=OFF",
                "-DImath_DIR=" + os.path.join(install, "lib", "cmake", "Imath"),
            ],
        ),
    )
    for name, options in projects:
        build = os.path.join(base, "build", name)
        run(["cmake", "-S", os.path.join(base, name), "-B", build] + common + options, cwd=base)
        run(
            ["cmake", "--build", build, "--config", "Release", "--target", "install", "--parallel", str(jobs)], cwd=base
        )
    if not os.path.isdir(os.path.join(install, "include", "Alembic")):
        sys.exit("Alembic build finished but no SDK at " + install)
    return install


def android_ndk():
    """The NDK Godot's Android build uses (platform/android/detect.py), or ANDROID_NDK_ROOT if set."""
    ndk = os.environ.get("ANDROID_NDK_ROOT", "")
    if not ndk:
        home = os.environ.get("ANDROID_HOME") or os.environ.get("ANDROID_SDK_ROOT", "")
        if not home:
            sys.exit("--platform android needs ANDROID_HOME (the Android SDK) or ANDROID_NDK_ROOT")
        # Read, not imported: detect.py needs SCons' build environment.
        detect = os.path.join(HERE, "..", "..", "..", "platform", "android", "detect.py")
        with open(detect, encoding="utf-8") as f:
            m = re.search(r'def get_ndk_version\(\):\s*return "([^"]+)"', f.read())
        if not m:
            sys.exit("could not read the NDK version from " + detect)
        ndk = os.path.join(home, "ndk", m.group(1))
    toolchain = os.path.join(ndk, "build", "cmake", "android.toolchain.cmake")
    if not os.path.isfile(toolchain):
        sys.exit(f"no Android NDK at {ndk} (install it with the Android SDK manager)")
    return ndk


def build_physx_linux_target(physx, name, cmake_args, config, jobs):
    """CPU PhysX built as PhysX's own Linux target with cmake_args (a toolchain or Apple's SDK settings) into
    install/<name>/PhysX. PhysX's generate_projects needs NVIDIA's packman tools, so CMake is configured directly with
    what it would pass (the switches match linux64-godot.xml). Returns the installed SDK path."""
    if not shutil.which("ninja"):
        sys.exit("this build needs ninja on PATH")
    root = physx.replace("\\", "/")
    build = os.path.join(physx, "compiler", name + "-" + config)
    install = os.path.join(physx, "install", name, "PhysX")
    run(
        [
            "cmake",
            "-S",
            os.path.join(physx, "compiler", "public"),
            "-B",
            build,
            "-G",
            "Ninja",
            "--no-warn-unused-cli",
        ]
        + cmake_args
        + [
            "-DTARGET_BUILD_PLATFORM=linux",
            "-DPX_OUTPUT_ARCH=arm",
            "-DCMAKE_BUILD_TYPE=" + config,
            "-DPHYSX_ROOT_DIR=" + root,
            "-DPX_OUTPUT_LIB_DIR=" + root,
            "-DPX_OUTPUT_BIN_DIR=" + root,
            "-DPX_BUILDSNIPPETS=FALSE",
            "-DPX_BUILDPVDRUNTIME=FALSE",
            "-DPX_GENERATE_STATIC_LIBRARIES=TRUE",
            "-DPX_CMAKE_SUPPRESS_REGENERATION=TRUE",
            "-DPX_GENERATE_GPU_PROJECTS=FALSE",
            "-DPX_FLOAT_POINT_PRECISE_MATH=FALSE",
            "-DCMAKE_INSTALL_PREFIX=" + install.replace("\\", "/"),
        ],
        cwd=physx,
    )
    # -k 0: ninja keeps going, so a failed build shows every error, not just the first.
    run(["cmake", "--build", build, "--target", "install", "--parallel", str(jobs), "--", "-k", "0"], cwd=physx)
    if not os.path.isdir(os.path.join(install, "bin", "linux.aarch64", config)):
        sys.exit("build finished but no libraries under " + os.path.join(install, "bin", "linux.aarch64", config))
    return install


def build_android(physx, ndk, config, jobs):
    """CPU PhysX for Android arm64, as PhysX's own Linux arm64 target built with the NDK toolchain. Returns the
    installed SDK path."""
    return build_physx_linux_target(
        physx,
        "android-arm64-godot",
        [
            "-DCMAKE_TOOLCHAIN_FILE=" + os.path.join(ndk, "build", "cmake", "android.toolchain.cmake"),
            "-DANDROID_ABI=arm64-v8a",
            "-DANDROID_PLATFORM=android-24",  # Godot's minimum (get_min_target_api)
            "-DANDROID_STL=c++_static",  # as Godot links it
        ],
        config,
        jobs,
    )


def apple_cmake_args(target):
    """CMake settings shared by every Apple SDK build (PhysX and Blast): universal for macOS, arm64 devices for iOS.
    The deployment targets are Godot's: 11.0 is the lower of platform/macos/detect.py's two (x86_64; arm64 is 13.0),
    15.0 is platform/ios/detect.py's."""
    if target == "macos":
        return ["-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64", "-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0"]
    return [
        "-DCMAKE_SYSTEM_NAME=iOS",
        "-DCMAKE_OSX_ARCHITECTURES=arm64",
        "-DCMAKE_OSX_DEPLOYMENT_TARGET=15.0",
        "-DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY",
    ]


def build_apple(physx, target, config, jobs):
    """CPU PhysX for macOS (universal arm64 + x86_64) or iOS (arm64 devices), as PhysX's Linux target built with
    Apple's clang (patch 0014). One universal run is enough: PhysX's CMake has no per-arch sources, its SIMD choice
    is made per arch by the preprocessor. CMAKE_SYSTEM_PROCESSOR=aarch64 makes PhysX name the folder linux.aarch64
    and apply its aarch64 flags (a Mac reports arm64, which PhysX doesn't know); an explicit system name keeps CMake
    from overwriting the processor. Returns the installed SDK path."""
    cmake_args = apple_cmake_args(target) + ["-DCMAKE_SYSTEM_PROCESSOR=aarch64"]
    if target == "macos":
        cmake_args.append("-DCMAKE_SYSTEM_NAME=Darwin")
    return build_physx_linux_target(
        physx, "macos-universal-godot" if target == "macos" else "ios-arm64-godot", cmake_args, config, jobs
    )


def build_windows_cmake(physx, arch, clang_cl, llvm, vcvars_ver, gpu, config, jobs):
    """PhysX for Windows built by configuring CMake directly, with the switches of vc17win64-godot.xml (and
    vc17win64-godot-gpu.xml with gpu), into install/<name>/PhysX. Returns the installed SDK path.

    MSVC arm64: PhysX's generate_projects forces -Ax64 for every Visual Studio preset and has no Windows ARM64 target.
    PhysX still names the output folder win.x86_64.<vc>.mt (GetPlatformBinName hard-codes x86_), and its math is
    scalar on arm64 (vector intrinsics only for PX_INTEL_FAMILY).

    clang-cl (x64 or arm64): Ninja Multi-Config in a vcvarsall environment (MSVC's headers and libraries), clang-cl,
    lld-link and llvm-lib from llvm; patch 0020 turns PhysX's MSVC flags into clang-cl ones. With gpu,
    PhysXGpu_64.dll's C++ is clang-cl too, but its CUDA code keeps cl.exe as nvcc's host compiler: nvcc on Windows
    accepts no other."""
    root = physx.replace("\\", "/")
    name = "vc17winarm64-godot" if arch == "arm64" else "vc17win64-godot"
    if clang_cl:
        name += "-clangcl"
    if gpu:
        name += "-gpu"
    build = os.path.join(physx, "compiler", name)
    install = os.path.join(physx, "install", name, "PhysX")
    # clang-cl x64 and arm64 both name their folder bin/win.x86_64.<vc>.mt, so each tree keeps its own
    out = build.replace("\\", "/") if clang_cl else root
    switches = [
        "-DTARGET_BUILD_PLATFORM=windows",
        "-DPHYSX_ROOT_DIR=" + root,
        "-DPX_OUTPUT_LIB_DIR=" + out,
        "-DPX_OUTPUT_BIN_DIR=" + out,
        "-DPX_BUILDSNIPPETS=FALSE",
        "-DPX_BUILDPVDRUNTIME=FALSE",
        "-DPX_GENERATE_STATIC_LIBRARIES=TRUE",
        "-DPX_CMAKE_SUPPRESS_REGENERATION=TRUE",
    ]
    if gpu:
        switches += [
            "-DPX_GENERATE_GPU_PROJECTS=TRUE",
            "-DPX_GENERATE_GPU_PROJECTS_ONLY=FALSE",
            "-DPX_GENERATE_GPU_STATIC_LIBRARIES=FALSE",
            "-DPX_GENERATE_GPU_REDUCED_ARCHITECTURES=TRUE",
            "-DPX_CUDA_DEVICE_DEBUG=FALSE",
        ]
    else:
        switches.append("-DPX_GENERATE_GPU_PROJECTS=FALSE")
    switches += [
        "-DNV_USE_STATIC_WINCRT=TRUE",
        "-DNV_USE_DEBUG_WINCRT=FALSE",
        "-DPX_FLOAT_POINT_PRECISE_MATH=FALSE",
        "-DCMAKE_INSTALL_PREFIX=" + install.replace("\\", "/"),
    ]
    if not clang_cl:
        env = None
        # any defined PX_OUTPUT_ARCH gives the _64 library suffix
        generator = ["-A", "ARM64", "--no-warn-unused-cli", switches[0], "-DPX_OUTPUT_ARCH=arm"] + switches[1:]
    else:
        llvm_bin = os.path.join(llvm, "bin")
        if not os.path.isfile(os.path.join(llvm_bin, "clang-cl.exe")):
            sys.exit("--compiler clang-cl: no clang-cl.exe in " + llvm_bin + " (set --llvm-path)")
        env = msvc_dev_env(arch, vcvars_ver)
        if not shutil.which("ninja", path=env["PATH"]):
            sys.exit("--compiler clang-cl needs ninja (Visual Studio's C++ CMake tools bring one, or put it on PATH)")
        target = "aarch64-pc-windows-msvc" if arch == "arm64" else "x86_64-pc-windows-msvc"

        def tool(exe):
            return os.path.join(llvm_bin, exe).replace("\\", "/")

        generator = [
            "-G",
            "Ninja Multi-Config",
            "--no-warn-unused-cli",
            "-DCMAKE_C_COMPILER=" + tool("clang-cl.exe"),
            "-DCMAKE_CXX_COMPILER=" + tool("clang-cl.exe"),
            "-DCMAKE_LINKER=" + tool("lld-link.exe"),
            "-DCMAKE_AR=" + tool("llvm-lib.exe"),
            "-DCMAKE_C_COMPILER_TARGET=" + target,
            "-DCMAKE_CXX_COMPILER_TARGET=" + target,
            # cmcldeps preprocesses .rc files with the C compiler for their includes; clang-cl can't read PhysX's
            # UTF-16 ones (rc.exe still compiles them)
            "-DCMAKE_NINJA_CMCLDEPS_RC=OFF",
            # x86 is the vc17 presets' value; any defined value gives the _64 library suffix
            "-DPX_OUTPUT_ARCH=" + ("arm" if arch == "arm64" else "x86"),
        ] + switches
        if gpu:
            cuda = os.environ.get("CUDA_PATH") or os.path.dirname(os.path.dirname(shutil.which("nvcc")))
            generator += [
                "-DCUDAToolkit_ROOT_DIR=" + cuda.replace("\\", "/"),
                "-DCMAKE_CUDA_COMPILER=" + os.path.join(cuda, "bin", "nvcc.exe").replace("\\", "/"),
                "-DCMAKE_CUDA_HOST_COMPILER=" + shutil.which("cl", path=env["PATH"]).replace("\\", "/"),
            ]
    run(["cmake", "-S", os.path.join(physx, "compiler", "public"), "-B", build] + generator, cwd=physx, env=env)
    run(
        ["cmake", "--build", build, "--config", config, "--target", "install", "--parallel", str(jobs)],
        cwd=physx,
        env=env,
    )
    bin_dir = os.path.join(install, "bin")
    lib_dirs = [
        os.path.join(bin_dir, name, config)
        for name in (os.listdir(bin_dir) if os.path.isdir(bin_dir) else [])
        if name.startswith("win.") and os.path.isdir(os.path.join(bin_dir, name, config))
    ]
    if not lib_dirs:
        sys.exit("build finished but no Windows libraries under " + bin_dir)
    if gpu and not any(os.path.isfile(os.path.join(d, "PhysXGpu_64.dll")) for d in lib_dirs):
        sys.exit("build finished but no PhysXGpu_64.dll under " + bin_dir)
    return install


def build_host_flow(src, llvm=None):
    """Flow's own build for this machine (it lives in the checkout's flow/ subdirectory, with a premake5 build whose
    scripts must run from there). Returns (flow dir, its platform folder name). MSVC 14.44 turns warning C4756
    (overflow in constant arithmetic, in Flow's float-limit constants) into an error under Flow's
    warnings-as-errors; CL=/wd4756 silences just that one. With llvm (Windows), Flow builds with Visual Studio's
    ClangCL toolset and that LLVM install (patch 0021); MSBuild reads LLVMInstallDir and LLVMToolsVersion from the
    environment, the toolset sets them only when empty."""
    is_windows = os.name == "nt"
    flow_dir = os.path.join(src, "flow")
    if not os.path.isdir(flow_dir):
        sys.exit("--flow needs a flow/ directory in the checkout at " + src)
    if is_windows:
        flow_script = os.path.join(flow_dir, "build.bat")
    else:
        # ARM Linux has its own script.
        flow_script = os.path.join(flow_dir, "build_aarch64.sh" if platform.machine() == "aarch64" else "build.sh")
    if not os.path.isfile(flow_script):
        sys.exit("no Flow build script at " + flow_script)
    flow_env = os.environ.copy()
    if is_windows:
        flow_env["CL"] = (flow_env.get("CL", "") + " /wd4756").strip()
    if is_windows and llvm:
        # An LLVM upgrade can leave an older version's folder behind; the newest is the installed clang's.
        clang_lib = os.path.join(llvm, "lib", "clang")
        versions = [v for v in (os.listdir(clang_lib) if os.path.isdir(clang_lib) else []) if v.isdigit()]
        if not versions:
            sys.exit("--compiler clang-cl --flow: no version folder in " + clang_lib)
        flow_env["GODOT_PHYSX_CLANG_CL"] = "1"
        flow_env["LLVMInstallDir"] = os.path.normpath(llvm)
        flow_env["LLVMToolsVersion"] = max(versions, key=int)
    print(f"+ {flow_script}  (in {flow_dir})")
    subprocess.check_call([flow_script] if is_windows else ["bash", flow_script], cwd=flow_dir, env=flow_env)
    return flow_dir, "windows-x86_64" if is_windows else "linux-" + platform.machine()


def build_android_flow(src, ndk, jobs):
    """libnvflow.so and libnvflowext.so for Android arm64, with misc/flow_android/CMakeLists.txt (Flow's premake
    build has no Android target). Their shaders come precompiled from Flow's own build for this machine, run first:
    the module uses only the SPIR-V variants, which don't depend on the platform. Returns the flow/ directory
    (scons' flow_sdk=); SCsub picks the libraries up from its _build/android-arm64/install/lib."""
    flow_dir, host_platform = build_host_flow(src)
    generated = os.path.join(flow_dir, "_generated", host_platform, "release")
    if not os.path.isdir(os.path.join(generated, "nvflow", "shaders")):
        sys.exit("Flow's build finished but no generated shaders at " + generated)
    build = os.path.join(flow_dir, "_build", "android-arm64")
    run(
        [
            "cmake",
            "-S",
            os.path.join(HERE, "flow_android"),
            "-B",
            build,
            "-G",
            "Ninja",
            "-DCMAKE_TOOLCHAIN_FILE=" + os.path.join(ndk, "build", "cmake", "android.toolchain.cmake"),
            "-DANDROID_ABI=arm64-v8a",
            "-DANDROID_PLATFORM=android-24",
            "-DANDROID_STL=c++_static",
            "-DCMAKE_BUILD_TYPE=Release",
            "-DFLOW_ROOT=" + flow_dir.replace("\\", "/"),
            "-DFLOW_GENERATED=" + generated.replace("\\", "/"),
            "-DCMAKE_INSTALL_PREFIX=" + os.path.join(build, "install").replace("\\", "/"),
        ],
        cwd=flow_dir,
    )
    run(["cmake", "--build", build, "--target", "install", "--parallel", str(jobs)], cwd=flow_dir)
    for name in ("libnvflow.so", "libnvflowext.so"):
        if not os.path.isfile(os.path.join(build, "install", "lib", name)):
            sys.exit("Flow build for Android finished but no " + name)
    return flow_dir


def build_blast_cmake(src, folder, cmake_args, jobs):
    """Blast's NvBlast, NvBlastGlobals, NvBlastExtShaders and NvBlastExtAuthoring as static libraries, with
    misc/blast_android/CMakeLists.txt, into blast/_build/<folder>/blast-sdk: for Android arm64, macOS and iOS (Blast's
    premake build has no target for them) and Linux arm64 (Blast's packman target deps list BoostMultiprecision and
    googletest for x86_64 only, so its premake build can't run on linux-aarch64). Its one dependency,
    Boost.Multiprecision (header only), comes from Blast's own packman. Returns the installed SDK path."""
    if not shutil.which("ninja"):
        sys.exit("--blast here needs ninja on PATH")
    blast = os.path.join(src, "blast")
    if not os.path.isdir(os.path.join(blast, "source", "sdk", "lowlevel")):
        sys.exit("--blast needs a blast/ directory in the checkout at " + src)
    boost = os.path.join(blast, "_build", "target-deps", "BoostMultiprecision")
    if not os.path.isdir(os.path.join(boost, "boost")):
        packman = os.path.join(blast, "tools", "packman", "packman.cmd" if os.name == "nt" else "packman")
        run([packman, "install", "BoostMultiprecision", "1.64.0.1", "-l", boost], cwd=blast)
    build = os.path.join(blast, "_build", folder)
    install = os.path.join(build, "blast-sdk")
    run(
        [
            "cmake",
            "-S",
            os.path.join(HERE, "blast_android"),
            "-B",
            build,
            "-G",
            "Ninja",
        ]
        + cmake_args
        + [
            "-DCMAKE_BUILD_TYPE=Release",
            "-DBLAST_ROOT=" + blast.replace("\\", "/"),
            "-DBOOST_MULTIPRECISION=" + boost.replace("\\", "/"),
            "-DCMAKE_INSTALL_PREFIX=" + install.replace("\\", "/"),
        ],
        cwd=blast,
    )
    run(["cmake", "--build", build, "--target", "install", "--parallel", str(jobs), "--", "-k", "0"], cwd=blast)
    if not os.path.isfile(os.path.join(install, "bin", "libNvBlast.a")):
        sys.exit("Blast build finished but no libraries under " + install)
    return install


def write_custom_py(path, scons_args):
    """Writes scons_args ("name=value") to path as custom.py lines. Called last, so the file means success."""
    if not path:
        return
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        for arg in scons_args:
            name, value = arg.split("=", 1)
            f.write(f"{name} = {value!r}\n")
    print("scons options written to " + path)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--gpu", action="store_true", help="also build the CUDA GPU projects (needs the CUDA Toolkit)")
    ap.add_argument(
        "--blast",
        action="store_true",
        help="also build the Blast SDK (NvBlast + extensions) from this same checkout's blast/ subdirectory",
    )
    ap.add_argument(
        "--flow",
        action="store_true",
        help="also build NVIDIA Flow (nvflow + nvflowext) from this same checkout's flow/ subdirectory",
    )
    ap.add_argument(
        "--alembic",
        action="store_true",
        help="also build Alembic + Imath (static) for the editor's .abc groom importer",
    )
    ap.add_argument(
        "--platform",
        choices=["windows", "linuxbsd", "android", "macos", "ios"],
        default="windows" if os.name == "nt" else "linuxbsd",
        help="target platform / scons platform= value (default: autodetected from the host)",
    )
    ap.add_argument(
        "--arch",
        choices=["x86_64", "arm64"],
        default=host_arch(),
        help="the target CPU (default: this machine's); arm64 SDKs build natively on an arm64 machine; ignored with"
        " --platform android, macos and ios",
    )
    ap.add_argument(
        "--src",
        metavar="DIR",
        help="PhysX checkout to build in; cloned here if absent (default: a 'physx-sdk' directory beside the Godot repo)",
    )
    ap.add_argument("--ref", default=PHYSX_REF, help="git ref to check out when cloning (default: %(default)s)")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4, help="parallel build jobs")
    ap.add_argument("--config", default="release", choices=["release", "checked", "profile", "debug"])
    ap.add_argument(
        "--compiler",
        choices=["msvc", "clang-cl"],
        default="msvc",
        help="Windows only: clang-cl builds PhysX (and PhysXGpu_64.dll's C++) with clang-cl into its own install"
        " folder (default: %(default)s)",
    )
    ap.add_argument(
        "--llvm-path",
        metavar="DIR",
        default="C:/Program Files/LLVM",
        help="with --compiler clang-cl: the LLVM install, the folder holding bin/clang-cl.exe (default: %(default)s)",
    )
    ap.add_argument(
        "--vcvars-ver",
        metavar="VER",
        help="with --compiler clang-cl: the MSVC toolset for headers, libraries and nvcc's host compiler (default:"
        " Visual Studio's default; CUDA 12.x on Visual Studio 2026 needs 14.44)",
    )
    ap.add_argument(
        "--custom-py",
        metavar="FILE",
        help="write the scons options of everything built to FILE (Godot's custom.py format), once all SDKs built",
    )
    args = ap.parse_args()

    android = args.platform == "android"
    apple = args.platform in ("macos", "ios")
    arm64 = not android and not apple and args.arch == "arm64"
    clang_cl = args.compiler == "clang-cl"
    if clang_cl and args.platform != "windows":
        sys.exit("--compiler clang-cl: only for --platform windows (the other platforms pick their compiler)")
    if apple:
        if args.gpu:
            sys.exit(f"--gpu: CUDA PhysX has no Apple build (--platform {args.platform} builds the CPU SDK)")
        if args.flow:
            # Its libraries would have to be packaged into the .app / .xcframework.
            sys.exit(f"--flow: Flow is not built for Apple (--platform {args.platform} builds PhysX and Blast)")
        if args.alembic:
            sys.exit("--alembic: Apple builds are export templates only, which don't import grooms")
        if sys.platform != "darwin":
            sys.exit(f"--platform {args.platform} needs a Mac: PhysX builds with Apple's clang and SDKs")
    if arm64 and args.gpu:
        sys.exit("--gpu: CUDA PhysX has no arm64 build (--arch arm64 builds the CPU SDK only)")
    if args.platform == "windows" and arm64 and (args.blast or args.flow):
        # Blast's premake5.lua gives Windows only the x86_64 platform, and Flow's build.bat pulls windows-x86_64
        # packman deps and builds with the HostX64\x64 compiler.
        sys.exit("--blast / --flow: Blast and Flow have no Windows ARM64 build (Windows arm64 builds CPU PhysX only)")
    if args.platform == "linuxbsd" and args.arch != host_arch():
        sys.exit(
            f"--arch {args.arch}: PhysX's Linux build uses this machine's compiler, so run it on a Linux {args.arch} machine"
        )
    if android:
        if args.gpu or args.alembic:
            sys.exit("--platform android builds the CPU PhysX SDK, Blast and Flow (no --gpu / --alembic)")
        ndk = android_ndk()
    elif not apple:
        if args.platform == "windows" and (arm64 or clang_cl):
            preset = None  # build_windows_cmake() configures CMake itself
        elif args.platform == "linuxbsd" and arm64:
            preset = "linux-aarch64-godot"
        else:
            preset_base = "vc17win64-godot" if args.platform == "windows" else "linux64-godot"
            preset = preset_base + "-gpu" if args.gpu else preset_base
        preset_file = os.path.join(PRESET_DIR, preset + ".xml") if preset else None
        if preset_file and not os.path.isfile(preset_file):
            sys.exit("missing preset: " + preset_file)
    if args.gpu and not (os.environ.get("CUDA_PATH") or shutil.which("nvcc")):
        sys.exit("--gpu needs the CUDA Toolkit (set CUDA_PATH or put nvcc on PATH)")

    # Locate / create the PhysX source tree.
    src = args.src
    if not src:
        # Beside the Godot repo, not inside it -- SDK source is not part of the tree.
        repo_root = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
        src = os.path.join(os.path.dirname(repo_root), "physx-sdk")
    src = os.path.abspath(src)

    if not os.path.exists(os.path.join(src, ".git")):  # (a file in a git worktree)
        os.makedirs(os.path.dirname(src), exist_ok=True)
        run(["git", "clone", "--depth", "1", "--branch", args.ref, PHYSX_REPO, src], cwd=os.path.dirname(src) or ".")
    else:
        print("using existing PhysX checkout: " + src)

    physx = os.path.join(src, "physx")
    if not os.path.isdir(physx):
        sys.exit("no physx/ directory in " + src)

    # Apply bundled patches (fixes not yet in the pinned PhysX ref). Each is a
    # -p1 diff rooted at the checkout; skipped cleanly if already applied.
    # Applied patches are recorded in the checkout: once a later patch changes
    # the same lines (0015 after 0010), an earlier one can neither be reversed
    # nor applied, so a second run on the same checkout (Blast after PhysX)
    # trusts the record instead.
    if os.path.isdir(PATCH_DIR):
        record = os.path.join(src, ".git" if os.path.isdir(os.path.join(src, ".git")) else "", "godot_physx_patches")
        applied = set()
        if os.path.isfile(record):
            with open(record, encoding="utf-8") as f:
                applied = {line.strip() for line in f if line.strip()}
        for name in sorted(f for f in os.listdir(PATCH_DIR) if f.endswith(".patch")):
            patch = os.path.join(PATCH_DIR, name)
            with open(patch, "rb") as f:
                entry = name + " " + hashlib.sha256(f.read()).hexdigest()
            if entry in applied:
                print("patch already applied (recorded): " + name)
                continue
            if (
                subprocess.call(["git", "apply", "--reverse", "--check", patch], cwd=src, stderr=subprocess.DEVNULL)
                == 0
            ):
                print("patch already applied: " + name)
            else:
                if subprocess.call(["git", "apply", "--check", patch], cwd=src, stderr=subprocess.DEVNULL) != 0:
                    sys.exit("bundled patch does not apply (wrong PhysX ref?): " + name)
                run(["git", "apply", patch], cwd=src)
                print("applied patch: " + name)
            applied.add(entry)
            with open(record, "w", encoding="utf-8") as f:
                f.write("".join(e + "\n" for e in sorted(applied)))

    if android:
        sdk = build_android(physx, ndk, args.config, args.jobs)
        scons_args = ["physx_sdk=" + sdk.replace("\\", "/")]
        print()
        print("PhysX SDK ready:")
        print("    " + sdk)
        if args.blast:
            blast_sdk = build_blast_cmake(
                src,
                "android-arm64",
                [
                    "-DCMAKE_TOOLCHAIN_FILE=" + os.path.join(ndk, "build", "cmake", "android.toolchain.cmake"),
                    "-DANDROID_ABI=arm64-v8a",
                    "-DANDROID_PLATFORM=android-24",
                    "-DANDROID_STL=c++_static",
                ],
                args.jobs,
            )
            scons_args.append("blast_sdk=" + blast_sdk.replace("\\", "/"))
            print()
            print("Blast SDK ready (static, linked into the game's library):")
            print("    " + blast_sdk)
        if args.flow:
            flow_dir = build_android_flow(src, ndk, args.jobs)
            scons_args.append("flow_sdk=" + flow_dir.replace("\\", "/"))
            print()
            print("Flow ready (SCsub packs its libraries into the Android template):")
            print("    " + flow_dir)
        write_custom_py(args.custom_py, scons_args)
        print()
        print("Build the Android export templates with:")
        print("    scons platform=android target=template_release arch=arm64 " + " ".join(scons_args))
        return

    if apple:
        sdk = build_apple(physx, args.platform, args.config, args.jobs)
        scons_args = ["physx_sdk=" + sdk]
        print()
        print("PhysX SDK ready:")
        print("    " + sdk)
        if args.blast:
            folder = "macos-universal" if args.platform == "macos" else "ios-arm64"
            blast_sdk = build_blast_cmake(src, folder, apple_cmake_args(args.platform), args.jobs)
            scons_args.append("blast_sdk=" + blast_sdk)
            print()
            print("Blast SDK ready (static, linked into the template):")
            print("    " + blast_sdk)
        write_custom_py(args.custom_py, scons_args)
        print()
        print("Build the export templates with:")
        for arch in ("x86_64", "arm64") if args.platform == "macos" else ("arm64",):
            print(f"    scons platform={args.platform} target=template_release arch={arch} " + " ".join(scons_args))
        return

    is_windows = os.name == "nt"
    if preset is None:
        sdk = build_windows_cmake(
            physx, args.arch, clang_cl, args.llvm_path, args.vcvars_ver, args.gpu, args.config, args.jobs
        )
    else:
        # Install the Godot-tuned preset.
        shutil.copy2(preset_file, os.path.join(physx, "buildtools", "presets", "public", preset + ".xml"))

        gen = "generate_projects.bat" if is_windows else "generate_projects.sh"
        gen_path = os.path.join(physx, gen)
        run([gen_path, preset] if is_windows else ["bash", gen_path, preset], cwd=physx)

        # Visual Studio is a multi-config generator (one build dir, config picked at
        # build time); on Linux PhysX generates one Makefile build dir per config.
        build_dir = os.path.join(physx, "compiler", preset if is_windows else preset + "-" + args.config)
        if not os.path.isdir(build_dir):
            sys.exit("project generation did not produce " + build_dir)
        run(
            [
                "cmake",
                "--build",
                build_dir,
                "--config",
                args.config,
                "--target",
                "install",
                "--parallel",
                str(args.jobs),
            ],
            cwd=physx,
        )

        sdk = os.path.join(physx, "install", preset, "PhysX")
    if not os.path.isdir(os.path.join(sdk, "include")):
        sys.exit("build finished but no SDK at " + sdk)

    # Extra scons options from each optional SDK, printed as one command at the end.
    scons_args = ["physx_sdk=" + sdk.replace("\\", "/")]
    if args.gpu:
        scons_args.append("physx_gpu=yes")

    print()
    print("PhysX SDK ready:")
    print("    " + sdk)
    if args.gpu:
        print()
        print(
            "SCsub copies %s next to the Godot binary, nothing else to do."
            % ("PhysXGpu_64.dll" if args.platform == "windows" else "libPhysXGpu_64.so")
        )

    if args.blast and args.platform == "linuxbsd" and arm64:
        blast_sdk = build_blast_cmake(src, "linux-aarch64", ["-DCMAKE_CXX_COMPILER=clang++"], args.jobs)
        scons_args.append("blast_sdk=" + blast_sdk.replace("\\", "/"))

        print()
        print("Blast SDK ready (static, linked into the Godot binary):")
        print("    " + blast_sdk)
    elif args.blast:
        # Blast lives in the SAME checkout as PhysX (NVIDIA-Omniverse/PhysX's
        # own blast/ subdirectory), version-locked to the same release train --
        # no separate clone or ref to manage. It has its own build system
        # (premake5 via a bundled `repo` tool), independent of PhysX's CMake
        # build above, and always builds its "release" config by default (no
        # attempt is made to map PhysX's release/checked/profile/debug config
        # enum onto Blast's own, simpler config flag).
        blast_dir = os.path.join(src, "blast")
        if not os.path.isdir(blast_dir):
            sys.exit("--blast needs a blast/ directory in the checkout at " + src)
        blast_script = os.path.join(blast_dir, "build.bat" if is_windows else "build.sh")
        if not os.path.isfile(blast_script):
            sys.exit("no Blast build script at " + blast_script)
        if is_windows:
            if clang_cl:
                # Its repo tool builds with packman's VS 2017 MSBuild, which has no ClangCL toolset.
                print("Blast builds with its own MSVC (no clang-cl route for its build)")
            run([blast_script], cwd=blast_dir)
        else:
            # Use our own compiler instead of NVIDIA's build container (patch 0005).
            blast_cmd = ["bash", blast_script, "--no-docker"]
            # Parallel codegen sometimes leaves a half written header, a rerun fixes it.
            if subprocess.call(blast_cmd, cwd=blast_dir) != 0:
                print("Blast build failed, retrying once")
                run(blast_cmd, cwd=blast_dir)

        blast_platform = "windows-x86_64" if is_windows else "linux-x86_64"
        blast_sdk = os.path.join(blast_dir, "_build", blast_platform, "release", "blast-sdk")
        if not os.path.isdir(os.path.join(blast_sdk, "include")):
            sys.exit("Blast build finished but no SDK at " + blast_sdk)

        scons_args.append("blast_sdk=" + blast_sdk.replace("\\", "/"))

        print()
        print("Blast SDK ready:")
        print("    " + blast_sdk)
        print("SCsub copies Blast's libraries next to the Godot binary.")

    if args.flow:
        flow_dir, flow_platform = build_host_flow(src, args.llvm_path if clang_cl else None)
        flow_bin = os.path.join(flow_dir, "_build", flow_platform, "release")
        flow_libs = ("nvflow.dll", "nvflowext.dll") if is_windows else ("libnvflow.so", "libnvflowext.so")
        missing = [name for name in flow_libs if not os.path.isfile(os.path.join(flow_bin, name))]
        if missing:
            sys.exit("Flow build finished but {} missing from {}".format(", ".join(missing), flow_bin))
        scons_args.append("flow_sdk=" + flow_dir.replace("\\", "/"))

        print()
        print("Flow ready:")
        print("    " + flow_dir)
        print("SCsub copies {} and {} next to the Godot binary automatically.".format(*flow_libs))

    if args.alembic:
        # Beside the PhysX checkout: its own small tree, independent of PhysX's build.
        alembic_sdk = build_alembic(os.path.join(os.path.dirname(src), "alembic-sdk"), args.jobs)
        scons_args.append("alembic_sdk=" + alembic_sdk.replace("\\", "/"))

        print()
        print("Alembic + Imath ready (linked by editor builds only):")
        print("    " + alembic_sdk)
        print("SCsub copies their license notice, ALEMBIC-LICENSE.md, next to the editor.")

    write_custom_py(args.custom_py, scons_args)
    print()
    print("Build the module with:")
    arch_arg = "arch=arm64 " if arm64 else ""
    print("    scons platform={} target=editor {}{}".format(args.platform, arch_arg, " ".join(scons_args)))


if __name__ == "__main__":
    main()
