#!/usr/bin/env bash
# Checks that every SIGNAL()/SLOT() string-based connect carries a reason (see
# "String-based connect across aIDE libraries" in CODING_STANDARDS.md): a
# "// string-connect: <reason>" comment above it in the same block. One tag
# covers the consecutive lines up to the previous blank line or brace.
#
# Usage: tools/check-string-connects.sh [file...]
#   (default: every tracked .cpp/.hpp file)
# Exit codes: 0 = clean, 1 = untagged string-based connect, 2 = usage error.

set -u

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

if [[ $# -gt 0 ]]; then
    files=("$@")
else
    mapfile -t files < <(git -C "${script_dir}/.." ls-files --full-name -- '*.cpp' '*.hpp' |
        sed "s|^|${script_dir}/../|")
fi

status=0
for file in "${files[@]}"; do
    if [[ ! -f "${file}" ]]; then
        echo "error: '${file}' does not exist" >&2
        exit 2
    fi
    awk -v file="${file}" '
        { lines[NR] = $0 }
        /(^|[^A-Za-z0-9_])(SIGNAL|SLOT)\(/ {
            tagged = 0
            for (i = NR; i >= 1; i--) {
                if (lines[i] ~ /\/\/[ \t]*string-connect:/) { tagged = 1; break }
                if (i < NR && (lines[i] ~ /^[ \t]*$/ || lines[i] ~ /^[ \t]*[{}][ \t;]*$/)) break
            }
            if (!tagged) {
                printf "%s:%d: string-based connect without a \"// string-connect: <reason>\" comment\n", file, NR
                bad = 1
            }
        }
        END { exit bad }
    ' "${file}" || status=1
done

exit "${status}"
