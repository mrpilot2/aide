#!/usr/bin/env bash
# Verifies a change, cheapest check first:
#   1. tools/tidy-changed.sh on the changed files (stops at the first error),
#   2. the ci-strict preset build (warnings-as-errors, sanitizers) and its
#      ctest run. The build keeps going after an error (ninja -k 0), so
#      one run reports every error that does not hide behind a failed
#      dependency.
# The dev preset is only configured, for its clang-tidy command: building it
# runs clang-tidy and cppcheck on every affected file, which takes up to 20
# times as long. CI does that; --full does it here.
# The full log goes to a file; only errors, the test summary and the time each
# step took are printed.
#
# Usage: tools/verify.sh [--full] [base-ref]
#   --full    build and test the dev preset instead of ci-strict
#   base-ref  git ref tidy-changed.sh diffs against (default: HEAD)
# Exit codes: 0 = all checks passed, 1 = a check failed.

set -uo pipefail

repo_root=$(git rev-parse --show-toplevel)
cd "$repo_root" || exit 1

# Shared presets: only they build the plugin system and its tests
# (ut.aide.plugins with real plugin libraries).
tidy_preset=dev-unix-shared-debug
preset=ci-strict-unix-shared-debug
if [[ "${1:-}" == --full ]]; then
    preset=$tidy_preset
    shift
fi
if [[ "${1:-}" == -* ]]; then
    echo "Usage: tools/verify.sh [--full] [base-ref]" >&2
    exit 1
fi
base_ref=${1:-HEAD}
log="build/$preset/verify.log"

for needed in "$tidy_preset" "$preset"; do
    if [[ ! -f "build/$needed/compile_commands.json" ]]; then
        echo "== configuring $needed"
        cmake --preset "$needed" > /dev/null || exit 1
    fi
done

echo "== clang-tidy on changed files (base: $base_ref)"
SECONDS=0
if ! tools/tidy-changed.sh "$base_ref" "build/$tidy_preset" > "$log" 2>&1; then
    grep -E "(error|warning):" "$log" | sort -u
    echo "FAILED: clang-tidy (full log: $log)"
    exit 1
fi
echo "   ${SECONDS}s"

echo "== build ($preset)"
SECONDS=0
if ! cmake --build --preset "build-$preset" -- -k 0 > "$log" 2>&1; then
    grep -E "^FAILED:| error:|^.*: error " "$log" | sort -u
    echo "FAILED: build (full log: $log)"
    exit 1
fi
echo "   ${SECONDS}s"

echo "== tests"
SECONDS=0
if ! ctest --preset "test-$preset" > "$log" 2>&1; then
    grep -E "tests passed|\*\*\*Failed|\*\*\*Exception|Timeout|^[[:space:]]+[0-9]+ - " "$log"
    echo "FAILED: tests (full log: $log)"
    exit 1
fi
echo "   ${SECONDS}s"

grep -E "tests passed" "$log"
echo "OK: all checks passed"
