#!/usr/bin/env bash
# Runs the simulation and audio checks natively, one process per core. No browser needed.
set -euo pipefail
cd "$(dirname "$0")"; mkdir -p build/test
CXX="${CXX:-c++}"; flags="-std=c++20 -O2 -Wall"
pids=(); for f in src/game/*.cpp src/audio/synth.cpp tests/sim_test.cpp tests/audio_test.cpp; do $CXX $flags -c "$f" -o "build/test/$(basename "$f" .cpp).o" & pids+=($!); done; for p in "${pids[@]}"; do wait "$p"; done
$CXX build/test/{game,enemies,world,sim_test}.o -o build/test/sim; $CXX build/test/{synth,audio_test}.o -o build/test/audio
pids=(); for i in 0 1 2 3 4; do build/test/sim $i > build/test/sim$i.log & pids+=($!); done; build/test/audio > build/test/audio.log & pids+=($!)
bad=0; for p in "${pids[@]}"; do wait "$p" || bad=1; done
cat build/test/sim?.log; tail -1 build/test/audio.log; grep BAD build/test/audio.log || true
[ $bad = 0 ] && echo "ALL TESTS PASSED" || { echo "SOME TESTS FAILED"; exit 1; }
