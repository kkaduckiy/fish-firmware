#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
compiler="${CXX:-g++}"
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
flags=(-std=c++17 -Wall -Wextra -Wpedantic -Werror -O2)
sources=(firmware/supervisor/supervisor.cpp firmware/supervisor/wire.cpp firmware/host/store.cpp)
"$compiler" --version | head -n 1
"$compiler" "${flags[@]}" "${sources[@]}" tests/stage03/supervisor_test.cpp -o "$build/tests"
"$build/tests"
"$compiler" "${flags[@]}" "${sources[@]}" firmware/host/main.cpp -o "$build/fish-supervisor-fixture"
python3 tests/stage03/fixture_test.py "$build/fish-supervisor-fixture"
