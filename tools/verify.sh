#!/usr/bin/env bash
# Verifies a change the way CI's strictest presets do, cheapest check first:
#   1. tools/tidy-changed.sh on the changed files (stops at the first error),
#   2. the dev preset build (clang-tidy, cppcheck, warnings-as-errors,
#      sanitizers) and its ctest run.
# The full log goes to a file; only errors and the test summary are printed.
#
# Usage: tools/verify.sh [base-ref]
#   base-ref  git ref tidy-changed.sh diffs against (default: HEAD)
# Exit codes: 0 = all checks passed, 1 = a check failed.

set -uo pipefail

repo_root=$(git rev-parse --show-toplevel)
cd "$repo_root" || exit 1

base_ref=${1:-HEAD}
preset=dev-unix-static-debug
build_dir=build/$preset
log="$build_dir/verify.log"

if [[ ! -f "$build_dir/compile_commands.json" ]]; then
    echo "== configuring $preset"
    cmake --preset "$preset" > /dev/null || exit 1
fi

echo "== clang-tidy on changed files (base: $base_ref)"
if ! tools/tidy-changed.sh "$base_ref" "$build_dir" > "$log" 2>&1; then
    grep -E "(error|warning):" "$log" | sort -u
    echo "FAILED: clang-tidy (full log: $log)"
    exit 1
fi

echo "== dev build"
if ! cmake --build --preset "build-$preset" > "$log" 2>&1; then
    grep -E "^FAILED:| error:|^.*: error " "$log" | sort -u
    echo "FAILED: dev build (full log: $log)"
    exit 1
fi

echo "== tests"
if ! ctest --preset "test-$preset" > "$log" 2>&1; then
    grep -E "tests passed|\*\*\*Failed|\*\*\*Exception|Timeout|^[[:space:]]+[0-9]+ - " "$log"
    echo "FAILED: tests (full log: $log)"
    exit 1
fi

grep -E "tests passed" "$log"
echo "OK: all checks passed"
