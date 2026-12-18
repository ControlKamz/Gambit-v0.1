
import hashlib
import json
import os
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / "build-smart"
CACHE_FILE = BUILD / "build_cache.json"

ENGINE_SOURCES = [
    "Engine/Cpp/Core/EngineConfig.cpp",
    "Engine/Cpp/Core/Engine.cpp",
    "Engine/Cpp/Core/PerformanceMonitor.cpp",
    "Engine/Cpp/Gameplay/Player.cpp",
    "Engine/Cpp/Save/SaveSystem.cpp",
    "Engine/Cpp/Graphics/Renderer.cpp",
]

TARGETS = {
    "desktop": {
        "compiler": os.environ.get("CXX", "g++"),
        "sources": ENGINE_SOURCES + ["Desktop/main.cpp"],
        "output": BUILD / "desktop" / "gambit_desktop",
    },
    "browser": {
        "compiler": os.environ.get("EMXX", "em++"),
        "sources": ENGINE_SOURCES + ["Browser/main.cpp"],
        "output": ROOT / "build-web" / "gambit.html",
    },
}


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def load_cache():
    if CACHE_FILE.exists():
        try:
            return json.loads(CACHE_FILE.read_text())
        except json.JSONDecodeError:
            print("WARNING: Build cache is damaged. Rebuilding.")
    return {}


def save_cache(cache):
    BUILD.mkdir(parents=True, exist_ok=True)
    CACHE_FILE.write_text(json.dumps(cache, indent=2))


def header_signature():
    headers = sorted((ROOT / "Engine/Cpp").rglob("*.hpp"))
    combined = hashlib.sha256()

    for header in headers:
        combined.update(str(header.relative_to(ROOT)).encode())
        combined.update(header.read_bytes())

    return combined.hexdigest()


def compiler_exists(compiler):
    if shutil.which(compiler) is None:
        print(f"ERROR: Compiler not found: {compiler}")
        return False
    return True


def compile_target(mode, check_only=False):
    target = TARGETS[mode]
    compiler = target["compiler"]

    if not compiler_exists(compiler):
        return False

    if mode == "desktop":
        try:
            cflags = shlex.split(
                subprocess.check_output(
                    ["pkg-config", "--cflags", "sdl2"],
                    text=True
                )
            )
            libs = shlex.split(
                subprocess.check_output(
                    ["pkg-config", "--libs", "sdl2"],
                    text=True
                )
            )
        except (FileNotFoundError, subprocess.CalledProcessError):
            print("ERROR: SDL2 development files or pkg-config missing.")
            return False
    else:
        cflags = ["-sUSE_SDL=2"]
        libs = [
            "-sUSE_SDL=2",
            "-sALLOW_MEMORY_GROWTH=1",
            "-sMIN_WEBGL_VERSION=1",
            "-sMAX_WEBGL_VERSION=2",
        ]

    object_dir = BUILD / mode / "objects"
    object_dir.mkdir(parents=True, exist_ok=True)

    cache = load_cache()
    headers_hash = header_signature()
    pending = []

    print(f"\nGAMBIT {mode.upper()} BUILD")
    print("------------------------------")

    for relative in target["sources"]:
        source = ROOT / relative

        if not source.exists():
            print(f"MISSING: {relative}")
            return False

        source_hash = digest(source)
        cache_key = f"{mode}:{relative}"
        signature = hashlib.sha256(
            (source_hash + headers_hash + compiler).encode()
        ).hexdigest()

        object_file = object_dir / (Path(relative).stem + ".o")

        if cache.get(cache_key) == signature and object_file.exists():
            print(f"SKIP: {relative}")
        else:
            print(f"NEEDS BUILD: {relative}")
            pending.append((source, object_file, cache_key, signature))

    if check_only:
        print(f"\n{len(pending)} file(s) need compilation.")
        return True

    for source, object_file, cache_key, signature in pending:
        command = [
            compiler,
            "-std=c++20",
            "-O0",
            "-Wall",
            "-Wextra",
            "-Wpedantic",
            "-I", str(ROOT / "Engine/Cpp"),
            *cflags,
            "-c", str(source),
            "-o", str(object_file),
        ]

        print(f"\nCOMPILING: {source.relative_to(ROOT)}", flush=True)

        result = subprocess.run(command, cwd=ROOT)

        if result.returncode != 0:
            print("ERROR: Compilation failed. Build stopped.")
            return False

        cache[cache_key] = signature
        save_cache(cache)
        print("SUCCESS")

    all_objects = [
        object_dir / (Path(source).stem + ".o")
        for source in target["sources"]
    ]

    if not all(path.exists() for path in all_objects):
        print("ERROR: One or more object files are missing.")
        return False

    target["output"].parent.mkdir(parents=True, exist_ok=True)

    link_command = [
        compiler,
        *map(str, all_objects),
        *libs,
        "-o", str(target["output"]),
    ]

    if mode == "browser":
        link_command.extend([
            "-sWASM=1",
            "-sFORCE_FILESYSTEM=1",
            "-sEXPORTED_RUNTIME_METHODS=callMain",
        ])

        converted_assets = ROOT / "Assets" / "Models" / "converted"
        if converted_assets.is_dir() and any(
            item.is_file() for item in converted_assets.rglob("*")
        ):
            link_command.extend([
                "--preload-file",
                str(converted_assets) + "@/Assets/Models",
            ])
        else:
            print("INFO: No converted models found; skipping model preload.")

        link_command.extend([
            "--shell-file",
            str(ROOT / "Browser" / "shell.html"),
        ])

    print("\nLINKING GAMBIT...", flush=True)
    result = subprocess.run(link_command, cwd=ROOT)

    if result.returncode != 0:
        print("ERROR: Linking failed.")
        return False

    if mode == "browser":
        # ASSET VIEWER BUILD COPY: publish the generated GLB beside the web build.
        generated_map = ROOT / "Assets" / "Generated" / "Eldoria_AssetForge.glb"
        public_map = ROOT / "build-web" / "Assets" / "Generated" / generated_map.name

        if generated_map.is_file():
            public_map.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(generated_map, public_map)
            print(f"ASSET VIEWER MAP COPIED: {public_map}")
        else:
            print("WARNING: Generated Eldoria GLB not found; Asset Viewer will not have a map.")

    print(f"\nBUILD SUCCESSFUL: {target['output']}")
    return True


def main():
    if len(sys.argv) != 2 or sys.argv[1] not in {
        "check", "desktop", "browser"
    }:
        print("Usage:")
        print("  python3 Tools/BuildSystem/gambit_build.py check")
        print("  python3 Tools/BuildSystem/gambit_build.py desktop")
        print("  python3 Tools/BuildSystem/gambit_build.py browser")
        return 1

    mode = sys.argv[1]

    if mode == "check":
        success = True

        for target_mode in TARGETS:
            if not compile_target(target_mode, check_only=True):
                success = False

        return 0 if success else 1

    return 0 if compile_target(mode) else 1


if __name__ == "__main__":
    sys.exit(main())
