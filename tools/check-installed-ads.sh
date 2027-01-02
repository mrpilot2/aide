#!/usr/bin/env bash
# Checks that an installed shared aIDE with Tool Windows finds the
# Qt-Advanced-Docking-System library in the installation (AIDE_INSTALL_ADS),
# not in a Conan cache or elsewhere on the build machine: libAideGui must
# resolve it next to itself, also after the installation was moved, and
# without LD_LIBRARY_PATH. Linux only: it asks ldd.
#
# Usage: tools/check-installed-ads.sh <install-prefix>
# Exit codes: 0 = found in the installation, 1 = not, 2 = usage error or no
# ldd.

set -u

if [[ $# -ne 1 || ! -d "$1" ]]; then
    echo "usage: $0 <install-prefix>" >&2
    exit 2
fi
if ! command -v ldd >/dev/null; then
    echo "error: ldd not found" >&2
    exit 2
fi

# Resolves ADS for the libAideGui under <prefix> and checks where it came from.
check_prefix() {
    local prefix description gui ads_line ads_path
    prefix="$(cd "$1" && pwd -P)"
    description="$2"
    gui="$(find "${prefix}" -name 'libAideGui.so*' -type f -print -quit)"
    if [[ -z "${gui}" ]]; then
        echo "FAIL: ${description}: no libAideGui in ${prefix}"
        return 1
    fi
    ads_line="$(env -u LD_LIBRARY_PATH ldd "${gui}" | grep 'libqtadvanceddocking' | sed 's/^[[:space:]]*//')"
    if [[ -z "${ads_line}" ]]; then
        echo "FAIL: ${description}: ${gui} does not link Qt-Advanced-Docking-System"
        return 1
    fi
    ads_path="$(awk '{ print $3 }' <<<"${ads_line}")"
    if [[ "${ads_path}" != "${prefix}/"* ]]; then
        echo "FAIL: ${description}: ${gui} resolves ${ads_line}"
        return 1
    fi
    echo "ok:   ${description}: ${ads_path}"
}

status=0
check_prefix "$1" "installed" || status=1

moved_dir="$(mktemp -d)"
trap 'rm -rf "${moved_dir}"' EXIT
cp -a "$1/." "${moved_dir}/"
check_prefix "${moved_dir}" "moved" || status=1

exit "${status}"
