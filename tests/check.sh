#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# No serial access or firmware image required.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
work=$(mktemp -d build/check.XXXXXXXX)
trap 'rm -rf -- "$work"' EXIT
export PYTHONDONTWRITEBYTECODE=1
for source in tests/*.cpp; do
    name=${source##*/}
    exe="$work/${name%.cpp}"
    "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -Itests/stubs "$source" -o "$exe"
    "$exe"
done
python3 -m unittest discover -s tests/capture
for rpm in 850 1000; do
    python3 tests/capture/decode.py "tests/capture/examples/CAM$rpm.txt" --replay "$work/$rpm.txt" > /dev/null
done
for name in NEXT PREV; do
    python3 tests/capture/wheel_decode.py "tests/capture/examples/$name.txt" > /dev/null
done
echo 'PASS included USB-only cam and wheel captures'
