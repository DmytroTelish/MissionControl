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
