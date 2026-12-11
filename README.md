# Vibe Coded with Claude and OpenCode
# Godot Engine with DDGI, NVIDIA DLSS, path tracing and PhysX 5

<p align="center">
  <a href="https://godotengine.org">
    <img src="misc/logo/logo_outlined.svg" width="300" alt="Godot Engine logo">
  </a>
</p>

This is a fork of [Godot Engine](https://github.com/godotengine/godot) that
tracks Godot's releases (currently Godot 4.8-stable) instead of
`master`, and combines three things in one source tree. It lives at
[Phreakyx/godot](https://github.com/Phreakyx/godot).

| Part | Source | What it adds |
| --- | --- | --- |
| Godot Engine | [godotengine/godot](https://github.com/godotengine/godot) 4.8-stable (`6b1d9928da`) | The engine itself, synced at each Godot release. |
| NVIDIA RTX branch | [NVIDIA-RTX/godot](https://github.com/NVIDIA-RTX/godot) `nvidia-pt-dlss` | DLSS through NVIDIA Streamline, a real-time path tracer with DLSS Ray Reconstruction, Reflex, and Nsight Aftermath crash dumps. |
| PhysX 5 module | [uno1982/godot](https://github.com/uno1982/godot/tree/feature/physx5-module) `feature/physx5-module` | `modules/godot_physx`: an NVIDIA PhysX 5 physics server with CUDA GPU dynamics, plus GPU fluid, cloth, soft bodies, destruction, vehicles and water. |

All credit for those features goes to their authors: the Godot contributors,
NVIDIA's RTX team, and the PhysX module's author. This fork merges them,
fixes the conflicts between them, and keeps them building against each new
Godot release.

## PhysX module by Wild Ox Studios

<p>
  <a href="https://www.youtube.com/@WildOxStudios">
    <img src="https://yt3.googleusercontent.com/ytc/AIdro_mRiIqNDV8Cx8l-2ze-wKUb9tczLXpsajPuE37jikCundo=s160-c-k-c0x00ffffff-no-rj" width="80" height="80" align="left" alt="Wild Ox Studios logo">
  </a>
</p>

The PhysX 5 module (`modules/godot_physx`) is made by **Wild Ox Studios**
([uno1982](https://github.com/uno1982) on GitHub). This fork only vendors and
adapts it; all the PhysX work is theirs.

- **YouTube:** [Wild Ox Studios](https://www.youtube.com/@WildOxStudios), for
  videos of the module in action.
- **Module source:** [uno1982/godot](https://github.com/uno1982/godot/tree/feature/physx5-module) (`feature/physx5-module`)
- **Example project:** [uno1982/godot-physx-example](https://github.com/uno1982/godot-physx-example),
  demo scenes and benchmarks for the module.

<br clear="left">

## Downloads

Prebuilt Windows editors and export templates (standard and .NET) are on the
[**Releases page**](https://github.com/Phreakyx/godot/releases).
Each release names the Godot version it's based on and this build's own
version: `godot4.8-stable-physx-pt-v0.12.0` is build 0.12.0, on Godot
4.8-stable. Older releases (up to 0.10.3, by the former maintainer) keep their
old names: `...-diginaat-physx-v...`, and before 0.9.0
`...-nvidia-rt-dlss-physx-v...`.

> [!IMPORTANT]
> **The downloads work out of the box. You only need the NVIDIA Streamline SDK
> if you want DLSS.**
>
> NVIDIA DLSS is not included in this repository or in the release downloads,
> because NVIDIA's license doesn't allow redistributing the DLSS, Ray
> Reconstruction, Frame Generation and Reflex runtime files this way.
> The editor, the path tracer, PhysX GPU, Blast and Flow all work without them.
>
> **Only if you want DLSS** (or Ray Reconstruction, Frame Generation or Reflex),
> either:
>
> - click **Get NVIDIA DLSS...** in the editor's menu bar (after Help). It
>   explains each step, asks you to accept NVIDIA's license terms and to confirm
>   the download from GitHub, checks the file's SHA-256, installs the DLLs next
>   to the editor and offers to restart; or
> - download the [NVIDIA Streamline SDK 2.14.16](https://github.com/NVIDIA-RTX/Streamline/releases/tag/v2.14.16)
>   yourself and copy the release DLLs of its `bin\x64` folder next to the editor.

**Platform:** Windows 10/11 x64 with an NVIDIA RTX GPU. DLSS, Ray
Reconstruction and the path tracer need an RTX card. PhysX GPU dynamics need an
NVIDIA GPU with CUDA. Everything else falls back gracefully (PhysX runs on the
CPU, rendering without DLSS).

## Building

Prebuilt editors and export templates are on the
[Releases page](https://github.com/Phreakyx/godot/releases). The Windows
release binaries are built with clang-cl (`use_llvm=yes lto=thin`);
development and test builds use MSVC. DLSS files are never included.

### Windows

- Visual Studio 2022 or newer (or Build Tools) with the "Desktop development
  with C++" workload, Python 3 with SCons (`python -m pip install scons`),
  Git and CMake. CUDA Toolkit 12.8 only for PhysX GPU dynamics.
- The D3D12 build dependencies, once:
  `python misc/scripts/install_d3d12_sdk_windows.py`.
- The PhysX SDK (with Blast and Flow; leave out `--gpu` for CPU only):
  ```
  python modules/godot_physx/misc/build_physx.py --gpu --blast --flow
  ```
  It prints the `physx_sdk=`, `blast_sdk=` and `flow_sdk=` options; put them
  into a `custom.py` at the repository root (SCons reads it on every run).
- The editor, from PowerShell or cmd (not Git Bash):
  ```
  python -m SCons platform=windows target=editor production=yes
  ```
  It lands in `bin\godot.windows.editor.x86_64.exe`, with the PhysX GPU,
  Blast and Flow DLLs copied next to it.

### Linux

Build the PhysX SDK with `build_physx.py` without `--gpu` (PhysX GPU dynamics
are Windows-only), put its options into `custom.py`, then run
`scons platform=linuxbsd target=editor production=yes`.

## Credits

- **[Diginaat](https://github.com/Diginaat)**, the original maintainer of this
  fork, who built it up to 0.10.3.
- **[Snesmocha](https://github.com/Snesmocha)** (mocha), for helping with
  this build's optimizations, and with the GPU and core engine improvements
  of 0.10.1.
- **[Wild Ox Studios](https://www.youtube.com/@WildOxStudios)**
  ([uno1982](https://github.com/uno1982)), for the PhysX 5 module (see
  [above](#physx-module-by-wild-ox-studios)).
- The Godot contributors and NVIDIA's RTX team, for the engine and the DLSS
  and path tracer branch this build is made from.

## Licenses

All components and their licenses are listed in
[**`THIRD_PARTY_LICENSES.md`**](THIRD_PARTY_LICENSES.md). In short:

- Godot Engine and this fork's changes: MIT, see [`LICENSE.txt`](LICENSE.txt)
  and [`COPYRIGHT.txt`](COPYRIGHT.txt).
- NVIDIA PhysX, Blast and Flow: BSD-3-Clause, see
  [`modules/godot_physx/PHYSX-LICENSE.md`](modules/godot_physx/PHYSX-LICENSE.md)
  and [`misc/dist/licenses/`](misc/dist/licenses/) (Blast also uses Boost and
  V-HACD, licenses there too).
- NVIDIA Streamline SDK headers: MIT, see
  [`thirdparty/streamline/LICENSE.txt`](thirdparty/streamline/LICENSE.txt).
- NVIDIA DLSS, Reflex and the Streamline runtime DLLs: **not included**.
  They're under NVIDIA's own license terms, which come with the
  [SDK download](https://github.com/NVIDIA-RTX/Streamline/releases/tag/v2.14.16).
- Microsoft DirectX Agility SDK (`D3D12Core.dll`, `d3d12SDKLayers.dll`, in the
  release zips only): Microsoft DirectX license, see
  [`misc/dist/licenses/`](misc/dist/licenses/).

This fork is not affiliated with or endorsed by the Godot Foundation or
NVIDIA. For general Godot documentation, see
[docs.godotengine.org](https://docs.godotengine.org), and for the upstream
project README, see
[godotengine/godot](https://github.com/godotengine/godot#readme).
