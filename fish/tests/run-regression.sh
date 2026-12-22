#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
bash fish/host-reference/scripts/test-stage03.sh
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
for test in fish/tests/*_test.cpp; do
  "${CXX:-g++}" -std=c++11 -Wall -Wextra -Werror -pedantic "$test" -o "$build/test"
  "$build/test"
done
