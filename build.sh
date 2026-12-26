#!/usr/bin/env bash
# Builds the game into dist/index.html: one self-contained page.
#   ./build.sh        optimised build
#   ./build.sh dev    quick build with test hooks, into build/dev/index.html
set -euo pipefail
cd "$(dirname "$0")"
command -v em++ >/dev/null || { echo "em++ not found. Install Emscripten first: https://emscripten.org/docs/getting_started/downloads.html" >&2; exit 1; }
mode="${1:-release}"
if [ "$mode" = dev ]; then flags="-O1 -DMEOW_DEV"; out=build/dev; link="-O1"; else flags="-O3 -ffast-math -fno-finite-math-only -flto"; out=dist; link="-O3 -flto --closure 0"; fi
obj="build/obj-$mode"; mkdir -p "$obj" "$out"
common="-std=c++20 -Wall -fno-exceptions -fno-rtti -Wno-c99-designator"
pids=(); objs=()
for f in src/*/*.cpp; do
  o="$obj/$(echo "${f#src/}" | tr / _).o"; objs+=("$o")
  if [ ! -e "$o" ] || [ -n "$(find src third_party -newer "$o" \( -name '*.hpp' -o -name '*.h' \) -print -quit)" ] || [ "$f" -nt "$o" ]; then em++ $common $flags -c "$f" -o "$o" & pids+=($!); fi
done
for p in ${pids[@]+"${pids[@]}"}; do wait "$p"; done
em++ "${objs[@]}" $link -o "$out/index.html" --shell-file web/shell.html -sSINGLE_FILE=1 -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=64MB -sSTACK_SIZE=1MB -sENVIRONMENT=web -sFILESYSTEM=0 -sMINIFY_HTML=0 -sMALLOC=emmalloc
echo "built $out/index.html ($(du -h "$out/index.html" | cut -f1))"
