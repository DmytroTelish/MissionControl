#!/bin/sh
# SPDX-License-Identifier: GPL-2.0-only
set -eu
cd "$(dirname "$0")/../.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
src=mc_mitm/source/controllers
"${CXX:-c++}" -std=c++23 -Itest/joycon -I"$src" test/joycon/check.cpp \
    "$src/switch_sixaxis_processor.cpp" -o "$out/check"
"$out/check"
"${CXX:-c++}" -std=c++23 test/joycon/tilt.cpp -o "$out/tilt"
"$out/tilt"
echo 'Passed Motion Check zero, tilt, peak, hold and recenter tests'
"${CXX:-c++}" -std=c++20 test/joycon/hold.cpp -o "$out/hold"
"$out/hold"
echo 'Passed guided test angles, timing, gyro scale, gaps, stale samples and hold spread'
