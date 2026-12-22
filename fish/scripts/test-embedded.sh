#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
for test in diagnostic embedded_core virtual_execution; do
  "${CXX:-g++}" -std=c++11 -Wall -Wextra -Werror -pedantic "fish/tests/${test}_test.cpp" -o "$build/$test"
  "$build/$test"
done
