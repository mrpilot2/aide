#!/usr/bin/env bash
# Checks that tests reuse the shared test doubles instead of deriving local
# variants of them (see "Shared test doubles" in CODING_STANDARDS.md): a test
# file may not declare a class deriving from Mock*, Spy*, NullLogger or
# RecordingLogger. Extend the shared double (a flag, setter, hook or recorded
# value) instead.
#
# Usage: tools/check-test-doubles.sh [file...]
#   (default: every tracked tests/ut/*test.cpp file)
# Exit codes: 0 = clean, 1 = local subclass of a shared double, 2 = usage error.

set -u

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

if [[ $# -gt 0 ]]; then
    files=("$@")
else
    mapfile -t files < <(git -C "${script_dir}/.." ls-files --full-name -- 'tests/ut/*test.cpp' |
        sed "s|^|${script_dir}/../|")
fi

status=0
for file in "${files[@]}"; do
    if [[ ! -f "${file}" ]]; then
        echo "error: '${file}' does not exist" >&2
        exit 2
    fi
    hits=$(grep -nE 'class[[:space:]]+[A-Za-z_][A-Za-z0-9_]*[[:space:]]*(final[[:space:]]*)?:[^:]*public[[:space:]]+([A-Za-z_:]*::)?(Mock[A-Za-z0-9_]*|Spy[A-Za-z0-9_]*|NullLogger|RecordingLogger)\b' "${file}")
    if [[ -n "${hits}" ]]; then
        sed "s|^|${file}:|; s|$| <- derives from a shared test double; extend the double instead|" <<< "${hits}"
        status=1
    fi
done

exit "${status}"
