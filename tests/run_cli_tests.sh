#!/usr/bin/env sh
set -eu

cd "$(dirname "$0")/.."
mkdir -p build/tests

compiler="${CXX:-c++}"
flags="-std=c++17 -Wall -Wextra -Wpedantic -Isrc"

$compiler $flags tests/cli_text_test.cpp src/cli/text_output.cpp \
    src/core/metrics.cpp -o build/tests/cli_text_test
./build/tests/cli_text_test

$compiler $flags tests/cli_visual_test.cpp tests/support/policy_stubs.cpp \
    src/cli/output.cpp src/cli/text_output.cpp src/core/engine.cpp \
    src/core/metrics.cpp \
    -o build/tests/cli_visual_test
./build/tests/cli_visual_test

printf 'Testes da interface passaram.\n'
