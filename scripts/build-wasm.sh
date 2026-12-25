#!/usr/bin/env bash
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
output="$root/frontend/src/engine/wasm"

emcmake cmake -S "$root" -B "$root/build-wasm" -DCMAKE_BUILD_TYPE=MinSizeRel
cmake --build "$root/build-wasm" --target routecore_wasm --parallel

mkdir -p "$output"
cp "$root/build-wasm/routecore.js" "$root/build-wasm/routecore.wasm" "$output/"
