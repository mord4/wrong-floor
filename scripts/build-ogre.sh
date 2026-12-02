#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."
project_dir="$PWD"
ogre_version=14.6.4
imgui_version=1.92.9b

for tool in cmake ninja pkg-config g++ curl tar sha256sum; do
    if ! command -v "$tool" >/dev/null; then
        echo "Missing tool: $tool. See README.md for dependencies." >&2
        exit 1
    fi
done

mkdir -p third_party/downloads build/ogre
fetch_archive() {
    local url="$1" archive="$2" expected="$3"
    if [[ ! -f "$archive" ]]; then
        curl --fail --location --retry 3 "$url" -o "$archive.part"
        mv -- "$archive.part" "$archive"
    fi
    echo "$expected  $archive" | sha256sum --check
}

fetch_archive "https://github.com/OGRECave/ogre/archive/refs/tags/v${ogre_version}.tar.gz" \
    "third_party/downloads/ogre-${ogre_version}.tar.gz" \
    5041f85f2d85c09d51882bc4ee0d8c6cc607256c2f19c391e971853cb4fcc2a7
fetch_archive "https://github.com/ocornut/imgui/archive/v${imgui_version}.tar.gz" \
    "third_party/downloads/imgui-${imgui_version}.tar.gz" \
    21d8a0a565e85dce943e375db00812c2f3f0ab21f3f0f7964e364a63422d7f99

if [[ ! -d "third_party/ogre-${ogre_version}" ]]; then
    tar -xzf "third_party/downloads/ogre-${ogre_version}.tar.gz" -C third_party
fi
if [[ ! -d "build/ogre/imgui-${imgui_version}" ]]; then
    tar -xzf "third_party/downloads/imgui-${imgui_version}.tar.gz" -C build/ogre
fi

cmake -S "third_party/ogre-${ogre_version}" -B build/ogre -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$project_dir/.local/ogre" \
    -DOGRE_BUILD_DEPENDENCIES=OFF \
    -DOGRE_BUILD_COMPONENT_PYTHON=OFF \
    -DOGRE_BUILD_COMPONENT_JAVA=OFF \
    -DOGRE_BUILD_COMPONENT_CSHARP=OFF \
    -DOGRE_BUILD_RENDERSYSTEM_GLES2=OFF \
    -DOGRE_BUILD_SAMPLES=OFF \
    -DOGRE_INSTALL_SAMPLES=OFF \
    -DOGRE_INSTALL_DOCS=OFF
cmake --build build/ogre --parallel "${OGRE_BUILD_JOBS:-2}"
cmake --install build/ogre
