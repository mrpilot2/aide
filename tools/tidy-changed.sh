#!/usr/bin/env bash
# Runs clang-tidy, with the same options the dev preset uses at build time,
# on only the .cpp files changed against a base ref (default: HEAD, i.e. the
# uncommitted working tree), including untracked files. Changed headers are
# checked through the .cpp files that include them. Much faster feedback than
# a full `cmake --workflow --preset workflow-dev-...` rebuild.
#
# Usage: tools/tidy-changed.sh [base-ref] [build-dir]
#   base-ref   git ref to diff against (default: HEAD; e.g. develop)
#   build-dir  configured build dir with compile_commands.json
#              (default: build/dev-unix-static-debug)
set -euo pipefail

repo_root=$(git rev-parse --show-toplevel)
cd "$repo_root"

base_ref=${1:-HEAD}
build_dir=${2:-build/dev-unix-static-debug}

if [[ ! -f "$build_dir/compile_commands.json" ]]; then
    echo "No $build_dir/compile_commands.json - configure and build the dev preset once first:" >&2
    echo "  cmake --preset dev-unix-static-debug && cmake --build --preset build-dev-unix-static-debug" >&2
    exit 2
fi

changed_files() {
    git diff --name-only --diff-filter=d "$base_ref" -- "$1"
    git ls-files --others --exclude-standard -- "$1"
}

# Prints the .cpp files that include the given headers (matched by file name).
# A header that no .cpp file includes directly is followed through the headers
# that include it.
including_sources() {
    local -a queue=("$@") includers sources
    local -A seen=()
    local header name
    while [[ ${#queue[@]} -gt 0 ]]; do
        header=${queue[0]}
        queue=("${queue[@]:1}")
        [[ -n ${seen[$header]:-} ]] && continue
        seen[$header]=1

        name=$(basename "$header")
        mapfile -t includers < <(
            git grep --untracked -lE \
                "^[[:space:]]*#[[:space:]]*include[[:space:]]*[<\"]([^>\"]*/)?${name//./\\.}[>\"]" \
                -- '*.cpp' '*.hpp'
        )
        mapfile -t sources < <(printf '%s\n' "${includers[@]}" | grep '\.cpp$')
        if [[ ${#sources[@]} -gt 0 ]]; then
            printf '%s\n' "${sources[@]}"
        elif [[ ${#includers[@]} -gt 0 ]]; then
            queue+=("${includers[@]}")
        else
            echo "warning: no .cpp file includes $header, not checked" >&2
        fi
    done
}

mapfile -t headers < <(changed_files '*.hpp' | sort -u)
mapfile -t files < <(
    {
        changed_files '*.cpp'
        including_sources "${headers[@]}"
    } | sort -u
)

if [[ ${#files[@]} -eq 0 ]]; then
    echo "No .cpp files to check for changes against $base_ref."
    exit 0
fi

echo "clang-tidy on ${#files[@]} file(s) affected by changes against $base_ref (build dir: $build_dir)"

# clang-tidy reports every suppressed system-header warning count on stderr;
# drop those lines but keep xargs' exit status (non-zero on any finding).
set +e
printf '%s\0' "${files[@]}" | xargs -0 -P "$(nproc)" -n 1 \
    clang-tidy --quiet \
    -p="$build_dir" \
    -extra-arg=-Wno-unknown-warning-option \
    -extra-arg=-Wno-ignored-optimization-argument \
    -extra-arg=-Wno-unused-command-line-argument \
    -extra-arg=-std=c++20 \
    -warnings-as-errors='*' 2>&1 |
    grep -v -E '^[0-9]+ warnings? generated\.$'
status=${PIPESTATUS[1]}

if [[ $status -eq 0 ]]; then echo "clang-tidy: clean"; fi
exit "$status"
