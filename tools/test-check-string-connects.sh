#!/usr/bin/env bash
# Self-test for tools/check-string-connects.sh: the check must accept tagged
# and pointer-to-member connects and reject an untagged string-based one.
#
# Usage: tools/test-check-string-connects.sh

set -u

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
check="${script_dir}/check-string-connects.sh"

work_dir="$(mktemp -d)"
trap 'rm -rf "${work_dir}"' EXIT

failures=0

expect_exit() {
    local expected="$1" description="$2"
    shift 2
    # Exit codes: 0 = clean, 1 = untagged string-based connect, 2 = usage error.
    "${check}" "$@" >/dev/null 2>&1
    local actual=$?
    if [[ ${actual} -ne ${expected} ]]; then
        echo "FAIL: ${description} (exit ${actual}, expected ${expected})"
        failures=$((failures + 1))
    else
        echo "ok:   ${description}"
    fi
}

make_file() {
    local name="$1" body="$2"
    printf '%s\n' "${body}" >"${work_dir}/${name}.cpp"
    echo "${work_dir}/${name}.cpp"
}

expect_exit 0 "pointer-to-member connect" "$(make_file member 'void f()
{
    QObject::connect(&a, &A::changed, &b, &B::update);
}')"

expect_exit 0 "tagged connect" "$(make_file tagged 'void f()
{
    // string-connect: onChanged() is a private slot of B, which a
    // pointer-to-member connect cannot name from here.
    QObject::connect(&a,
                     SIGNAL(changed()),
                     &b,
                     SLOT(onChanged()));
}')"

expect_exit 0 "one tag covers a block" "$(make_file block 'void f()
{
    // string-connect: source is any QObject behind the interface.
    connect(source, SIGNAL(posted()), this, SLOT(onPosted()));
    connect(source, SIGNAL(removed()), this, SLOT(onRemoved()));
}')"

expect_exit 1 "untagged connect" "$(make_file untagged 'void f()
{
    QObject::connect(&a, SIGNAL(changed()), &b, SLOT(onChanged()));
}')"

expect_exit 1 "tag does not cross a blank line" "$(make_file blank 'void f()
{
    // string-connect: private slot.
    QObject::connect(&a, SIGNAL(changed()), &b, SLOT(onChanged()));

    QObject::connect(&a, SIGNAL(other()), &b, SLOT(onOther()));
}')"

expect_exit 1 "untagged QSignalSpy" "$(make_file spy 'void f()
{
    const QSignalSpy spy(&a, SIGNAL(changed()));
}')"

expect_exit 0 "shipped sources"
expect_exit 2 "missing file" "${work_dir}/does-not-exist.cpp"

if [[ ${failures} -gt 0 ]]; then
    echo "${failures} test(s) failed"
    exit 1
fi
echo "all tests passed"
