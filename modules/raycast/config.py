def can_build(env, platform):
    # Supported architectures and platforms depend on the Embree library.
    # clang-cl (use_llvm) builds Embree's ARM64 path (SSE2NEON) with the MSVC ABI; MSVC itself can't.
    if env["arch"] == "arm64" and platform == "windows" and env.msvc and not env["use_llvm"]:
        return False
    if env["arch"] in ["x86_64", "arm64", "wasm32"]:
        return True
    if env["arch"] == "x86_32" and platform == "windows":
        return True
    return False


def configure(env):
    pass
