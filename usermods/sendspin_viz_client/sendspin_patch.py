"""PlatformIO pre-build script adapting sendspin-cpp (and noise-c) to WLED.

sendspin-cpp ships as an ESP-IDF component without a PlatformIO manifest, so
without this script PlatformIO would compile host-only sources and all roles.
This reads cmake/sources.cmake directly to compile only core, ESP, and
visualizer sources, swaps in the ESPAsyncWebServer transport, and replaces the
outbound esp_websocket_client transport with client_connection_stub.cpp.

Registered via platformio_override.ini.sample:
  extra_scripts = pre:usermods/sendspin_viz_client/sendspin_patch.py
"""

import json
import re
from pathlib import Path

Import("env")  # noqa: F821  (provided by SCons/PlatformIO)

USERMOD_DIR = Path(env["PROJECT_DIR"]).resolve() / "usermods" / "sendspin_viz_client"  # noqa: F821
LIBDEPS_DIR = Path(env.subst("$PROJECT_LIBDEPS_DIR")) / env["PIOENV"]  # noqa: F821
BUILD_FLAGS = " ".join(env.GetProjectOption("build_flags", []) or [])  # noqa: F821
WLED_DEBUG = re.search(r"-D\s*WLED_DEBUG\b", BUILD_FLAGS) is not None

# Source sets from sendspin-cpp's cmake/sources.cmake needed for the visualizer role
SOURCE_SETS = (
    "SENDSPIN_CORE_SOURCES",
    "SENDSPIN_ESP_SOURCES",
    "SENDSPIN_VISUALIZER_SOURCES",
)

# Upstream ESP-IDF transports replaced by async_transport/
HTTPD_SERVER_SOURCES = ("esp/ws_server.cpp", "esp/server_connection.cpp")
CLIENT_CONNECTION_SOURCE = "esp/client_connection.cpp"
CLIENT_CONNECTION_STUB = "esp_async/client_connection_stub.cpp"

ASYNC_TRANSPORT_FILES = (
    "wled_transport_api.h",
    "ws_server.h",
    "ws_server.cpp",
    "server_connection.h",
    "server_connection.cpp",
    "client_connection_stub.cpp",
    "esp_websocket_client.h",
)
ASYNC_TRANSPORT_SOURCES = (
    "esp_async/ws_server.cpp",
    "esp_async/server_connection.cpp",
    CLIENT_CONNECTION_STUB,
)


def write_if_changed(path: Path, text: str) -> None:
    if not path.exists() or path.read_text(encoding="utf-8") != text:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")


def update_manifest(lib_dir: Path, patch_fn) -> None:
    manifest_path = lib_dir / "library.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8")) if manifest_path.exists() else {}
    patch_fn(manifest)
    write_if_changed(manifest_path, json.dumps(manifest, indent=2) + "\n")


def collect_sendspin_sources(lib_dir: Path) -> list[str]:
    cmake_path = lib_dir / "cmake" / "sources.cmake"
    if not cmake_path.is_file():
        raise RuntimeError(f"sendspin_patch.py: missing {cmake_path}")
    cmake = cmake_path.read_text(encoding="utf-8")

    sources: list[str] = []
    for name in SOURCE_SETS:
        match = re.search(rf"set\(\s*{re.escape(name)}\b(.*?)PARENT_SCOPE", cmake, re.DOTALL)
        if not match:
            raise RuntimeError(f"sendspin_patch.py: {name} not found in {cmake_path}")
        sources.extend(re.findall(r"\$\{BASE_DIR\}/src/(\S+\.cpp)", match.group(1)))

    required = (*HTTPD_SERVER_SOURCES, CLIENT_CONNECTION_SOURCE)
    for rel in required:
        if rel not in sources:
            raise RuntimeError(f"sendspin_patch.py: {rel} not found in {cmake_path}")

    excluded = set(required)
    filtered = [src for src in sources if src not in excluded]
    filtered.extend(ASYNC_TRANSPORT_SOURCES)
    return filtered


def patch_sendspin(manifest: dict) -> None:
    lib_dir = LIBDEPS_DIR / "sendspin-cpp"
    src_dir = (lib_dir / "src").as_posix()
    transport_src = USERMOD_DIR / "async_transport"
    transport_dst = lib_dir / "src" / "esp_async"

    for filename in ASYNC_TRANSPORT_FILES:
        write_if_changed(
            transport_dst / filename,
            (transport_src / filename).read_text(encoding="utf-8"),
        )

    flags = [
        f"-I{src_dir}/esp_async",  # precedes esp/ to shadow ws_server.h and server_connection.h
        f"-I{src_dir}/esp",
        f"-I{(LIBDEPS_DIR / 'ESPAsyncWebServerWLED' / 'src').as_posix()}",
        f"-I{(LIBDEPS_DIR / 'AsyncTCP' / 'src').as_posix()}",
        "-DSENDSPIN_ENABLE_VISUALIZER",
        "-DARDUINOJSON_ENABLE_STD_STRING=1",
        "-DARDUINOJSON_USE_LONG_LONG=1",
        # Undefine Arduino macros (DISPLAY, bit) that clash with sendspin-cpp identifiers
        f"-include{(USERMOD_DIR / 'sendspin_arduino_compat.h').as_posix()}",
    ]
    if WLED_DEBUG:
        flags.append("-DLOG_LOCAL_LEVEL=ESP_LOG_DEBUG")

    manifest["name"] = "sendspin-cpp"
    manifest["build"] = {
        "srcDir": "src",
        "srcFilter": ["-<*>"] + [f"+<{src}>" for src in collect_sendspin_sources(lib_dir)],
        # Required so noise_rand.cpp (referenced only by noise-c) is linked
        "libArchive": False,
        "flags": flags,
    }


def patch_noise(manifest: dict) -> None:
    # Sendspin uses Noise_KKpsk2_25519_ChaChaPoly_SHA256, which requires protocol name tables
    flags = manifest.setdefault("build", {}).setdefault("flags", [])
    flags[:] = [f for f in flags if not f.startswith("-DNOISE_USE_PROTOCOL_NAME_TABLE")]
    flags.append("-DNOISE_USE_PROTOCOL_NAME_TABLE=1")


if (LIBDEPS_DIR / "sendspin-cpp").is_dir():
    update_manifest(LIBDEPS_DIR / "sendspin-cpp", patch_sendspin)
    print(f"sendspin_patch.py: patched sendspin-cpp in {LIBDEPS_DIR}")
else:
    print(f"sendspin_patch.py: sendspin-cpp not yet installed in {LIBDEPS_DIR}")
if (LIBDEPS_DIR / "noise-c").is_dir():
    update_manifest(LIBDEPS_DIR / "noise-c", patch_noise)
    print(f"sendspin_patch.py: patched noise-c in {LIBDEPS_DIR}")
