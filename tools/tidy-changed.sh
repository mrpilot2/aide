#!/usr/bin/env bash
# Runs clang-tidy, with the command and the result cache of the dev preset build,
# on only the .cpp files changed against a base ref (default: HEAD, i.e. the
# uncommitted working tree), including untracked files. Changed headers are
# checked through the .cpp files that include them. Much faster feedback than
# a full `cmake --workflow --preset workflow-dev-...` rebuild.
#
# Usage: tools/tidy-changed.sh [base-ref] [build-dir]
#   base-ref   git ref to diff against (default: HEAD; e.g. main)
#   build-dir  configured build dir with compile_commands.json
#              (default: build/dev-unix-static-debug); it need not be built
set -euo pipefail

repo_root=$(git rev-parse --show-toplevel)
cd "$repo_root"

base_ref=${1:-HEAD}
build_dir=${2:-build/dev-unix-static-debug}

if [[ ! -f "$build_dir/compile_commands.json" ]]; then
    echo "No $build_dir/compile_commands.json - configure the dev preset once first:" >&2
    echo "  cmake --preset dev-unix-static-debug" >&2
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

# Runs the clang-tidy command of the build itself, taken from build.ninja. It
# includes the cache launcher, and the cache only finds a result again under
# the exact same command line: that way this script and the build share results.
# clang-tidy's summary of suppressed system-header warnings is dropped.
python3 - "$build_dir" "${files[@]}" << 'EOF'
import os
import re
import shlex
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

build_dir = sys.argv[1]
wanted = {os.path.realpath(path): path for path in sys.argv[2:]}

# Regenerate build.ninja first if a CMakeLists.txt changed, and generate the
# one header that comes from a custom command.
regenerate = subprocess.run(
    ["ninja", "-C", build_dir, "build.ninja", "include/aide/buildinformation.hpp"],
    capture_output=True, text=True,
)
if regenerate.returncode != 0:
    sys.exit(f"error: configuring {build_dir} failed:\n{regenerate.stdout}{regenerate.stderr}")

commands = subprocess.run(
    ["ninja", "-C", build_dir, "-t", "commands"],
    capture_output=True, text=True, check=True,
).stdout

# The sources include headers that uic generates. Call the generator directly:
# building the *_autogen targets first builds the libraries they link to, with
# clang-tidy on every file.
for command in sorted(set(re.findall(r"\S+ -E cmake_autogen \S+ \w+", commands))):
    generate = subprocess.run(
        shlex.split(command), cwd=build_dir, capture_output=True, text=True
    )
    if generate.returncode != 0:
        sys.exit(f"error: {command} failed:\n{generate.stdout}{generate.stderr}")

# CMake compiles through
#   cmake -E __run_co_compile --tidy=<a;b;c> ... --source=<file> -- <compiler> ...
# and runs clang-tidy as: a b c <file> -- <compiler> ...
jobs = []
found = set()
for line in commands.splitlines():
    if "--tidy=" not in line:
        continue
    args = shlex.split(line)
    separator = args.index("--")
    options = dict(
        arg[2:].split("=", 1) for arg in args[:separator]
        if arg.startswith(("--tidy=", "--source="))
    )
    source = os.path.realpath(os.path.join(build_dir, options["source"]))
    if source in wanted:
        found.add(source)
        jobs.append(options["tidy"].split(";") + [options["source"]] + args[separator:])

if "--tidy=" not in commands:
    sys.exit(f"error: {build_dir} does not run clang-tidy, use a dev preset")
for source in sorted(wanted.keys() - found):
    print(f"warning: {wanted[source]} is not part of the build, not checked", file=sys.stderr)


def run(command):
    return subprocess.run(
        command, cwd=build_dir, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        text=True, errors="replace",
    )


NOISE = re.compile(
    r"\d+ warnings? generated\.|Suppressed \d+ warnings? .*|Use -header-filter=.*"
)

failed = False
with ThreadPoolExecutor(os.cpu_count()) as executor:
    for result in executor.map(run, jobs):
        failed = failed or result.returncode != 0
        for line in result.stdout.splitlines():
            if not NOISE.fullmatch(line):
                print(line, flush=True)

if failed:
    sys.exit(1)
print("clang-tidy: clean")
EOF
