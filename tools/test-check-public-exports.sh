#!/usr/bin/env bash
# Self-test for tools/check-public-exports.sh: the check must accept a clean
# source tree and reject each kind of missing or wrong export macro.
#
# Usage: tools/test-check-public-exports.sh

set -u

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
check="${script_dir}/check-public-exports.sh"

work_dir="$(mktemp -d)"
trap 'rm -rf "${work_dir}"' EXIT

failures=0

expect_exit() {
    local expected="$1" description="$2" dir="$3"
    # Exit codes: 0 = clean, 1 = violation found, 2 = usage error.
    "${check}" "${dir}" >/dev/null 2>&1
    local actual=$?
    if [[ ${actual} -ne ${expected} ]]; then
        echo "FAIL: ${description} (exit ${actual}, expected ${expected})"
        failures=$((failures + 1))
    else
        echo "ok:   ${description}"
    fi
}

clean_header='#ifndef CLEAN_HPP
#define CLEAN_HPP

#include <functional>

#include <aide/aidecore_export.h>

namespace aide
{
    // Header-only types need no macro.
    struct Aggregate
    {
        std::function<void()> handler;
    };

    class Interface
    {
    public:
        virtual ~Interface() = default;
        virtual void run() = 0;
        [[nodiscard]] int inlineValue() const { return 1; }
    };

    template <typename T>
    struct Tokens
    {
        T value{};
        void declaredOnly();
    };

    class AIDECORE_EXPORT Exported : public QObject
    {
        Q_OBJECT

    public:
        explicit Exported(QObject* parent = nullptr);

    signals:
        void changed();
    };

    [[nodiscard]] AIDECORE_EXPORT int freeFunction(int value);
} // namespace aide

#endif
'

# make_tree <name> <extra header body> [owner of extra.hpp: core|gui|none]
make_tree() {
    local name="$1" extra="$2" owner="${3:-core}"
    local dir="${work_dir}/${name}"
    local prefix='${CMAKE_CURRENT_SOURCE_DIR}/../include/aide'
    mkdir -p "${dir}/include/aide" "${dir}/core" "${dir}/gui"
    printf '%s' "${clean_header}" >"${dir}/include/aide/clean.hpp"
    local core_files="${prefix}/clean.hpp"
    local gui_files=''
    if [[ -n "${extra}" ]]; then
        printf '%s\n' "${extra}" >"${dir}/include/aide/extra.hpp"
        case "${owner}" in
            core) core_files+=" ${prefix}/extra.hpp" ;;
            gui) gui_files="${prefix}/extra.hpp" ;;
        esac
    fi
    printf 'aide_generate_export_header(\n  AideCore\n  BASE_NAME AideCore\n  HEADER aide/aidecore_export.h\n)\ntarget_sources(AideCore PUBLIC FILE_SET HEADERS FILES %s)\n' \
        "${core_files}" >"${dir}/core/CMakeLists.txt"
    printf 'target_sources(AideGui PUBLIC FILE_SET HEADERS FILES %s)\n' \
        "${gui_files}" >"${dir}/gui/CMakeLists.txt"
    echo "${dir}"
}

expect_exit 0 "clean source tree" "$(make_tree clean '')"
expect_exit 0 "shipped source tree" "${script_dir}/../aide/src"
expect_exit 2 "missing source directory" "${work_dir}/does-not-exist"

violations=(
    "Q_OBJECT class without macro|core|namespace aide
{
    class Widget : public QObject
    {
        Q_OBJECT
    };
}"
    "declared-only member without macro|core|namespace aide
{
    class Value
    {
    public:
        explicit Value(int value);
    };
}"
    "out-of-line destructor without macro|core|namespace aide
{
    class Base
    {
    public:
        virtual ~Base();
    };
}"
    "free function without macro|core|namespace aide
{
    [[nodiscard]] const int&
    builtInId();
}"
    "macro of another library|core|namespace aide
{
    class AIDEWIDGETS_EXPORT Value
    {
    public:
        explicit Value(int value);
    };
}"
    "library without export header|gui|namespace aide
{
    class Value
    {
    public:
        explicit Value(int value);
    };
}"
    "header in no FILE_SET|none|namespace aide
{
    enum class Placement
    {
        Left
    };
}"
)

for violation in "${violations[@]}"; do
    description="${violation%%|*}"
    rest="${violation#*|}"
    owner="${rest%%|*}"
    body="${rest#*|}"
    expect_exit 1 "${description}" "$(make_tree "${description// /-}" "${body}" "${owner}")"
done

if [[ ${failures} -gt 0 ]]; then
    echo "${failures} test(s) failed"
    exit 1
fi
echo "all tests passed"
