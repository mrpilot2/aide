#!/usr/bin/env bash
# Checks that aIDE's public headers carry the right export macro (see
# "Public classes carry their library's export macro" in CODING_STANDARDS.md):
#   - a class with Q_OBJECT/Q_GADGET or a member declared but not defined in
#     the header, and every free function declaration, carries an export
#     macro;
#   - the macro is the one of the library whose FILE_SET HEADERS lists the
#     header (aide_generate_export_header(<target> BASE_NAME <Name> ...) in
#     the same CMakeLists.txt gives <NAME>_EXPORT);
#   - every public header is in some library's FILE_SET HEADERS.
# Header-only types (templates, aggregates, pure or inline interfaces) need
# no macro. On Linux a missing macro builds fine, so only Windows shared CI
# would catch it otherwise.
#
# Usage: tools/check-public-exports.sh [src-dir]   (default: aide/src)
# Exit codes: 0 = clean, 1 = violation found, 2 = usage error.

set -u

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
src_dir="${1:-${script_dir}/../aide/src}"

if [[ ! -d "${src_dir}/include/aide" ]]; then
    echo "error: '${src_dir}' has no include/aide directory" >&2
    exit 2
fi

# Header (aide/...) -> expected macro; empty when the owning library has no
# export header.
declare -A owner_macro
declare -A owner_cmake
while IFS= read -r cmake_file; do
    base_name="$(awk '/aide_generate_export_header\(/ { found = 1 }
        found && /BASE_NAME/ { for (i = 1; i < NF; i++) if ($i == "BASE_NAME") { print $(i + 1); exit } }' \
        "${cmake_file}")"
    macro=""
    if [[ -n "${base_name}" ]]; then
        macro="$(tr '[:lower:]' '[:upper:]' <<<"${base_name}")_EXPORT"
    fi
    while IFS= read -r header; do
        owner_macro["${header}"]="${macro}"
        owner_cmake["${header}"]="${cmake_file}"
    done < <(grep -o 'include/aide/[^ )"]*\.hpp' "${cmake_file}" | sed 's|^include/||')
done < <(find "${src_dir}" -name CMakeLists.txt | sort)

status=0
while IFS= read -r header_path; do
    header="${header_path#"${src_dir}/include/"}"
    if [[ -z "${owner_cmake[${header}]+set}" ]]; then
        echo "${header_path}: not listed in any library's FILE_SET HEADERS"
        status=1
        continue
    fi
    awk -v file="${header_path}" -v expected="${owner_macro[${header}]}" '
        function trim(s) { sub(/^[ \t]+/, "", s); sub(/[ \t]+$/, "", s); return s }
        function report(where, msg) { printf "%s:%d: %s\n", file, where, msg; bad = 1 }
        function wanted() {
            return expected == "" ? "an export macro, but its library has no export header (add aide_generate_export_header)" : expected
        }
        function macro_in(s,    n, i, parts) {
            n = split(s, parts, /[^A-Za-z0-9_]+/)
            for (i = 1; i <= n; i++) if (parts[i] ~ /_EXPORT$/) return parts[i]
            return ""
        }
        function check_macro(where, found) {
            if (found != "" && found != expected)
                report(where, "uses " found ", but the header belongs to the library exporting with " (expected == "" ? "no macro" : expected))
        }
        function statement(s, ctx,    found) {
            s = trim(s)
            # A declaration: ")" followed only by qualifiers, so that
            # std::function<void()> member; is not taken for one.
            if (s !~ /\)([ \t]*(const|volatile|noexcept|override|final|&&?|=[ \t]*(0|default|delete)))*[ \t]*;$/) return
            if (s ~ /^(using|typedef|friend|static_assert|return|Q_[A-Z_]+)[ \t(]/) return
            if (ctx == "class") {
                if (s ~ /=[ \t]*(0|default|delete)[ \t]*;$/) return
                need[depth] = 1
            } else if (ctx == "ns") {
                if (s ~ /^(class|struct|enum|union)[ \t]/ || s ~ /=/) return
                found = macro_in(s)
                if (found == "") report(stmt_line, "free function needs " wanted())
                else check_macro(stmt_line, found)
            }
        }
        BEGIN { depth = 0; pending = ""; acc = ""; incomment = 0; cont = 0 }
        {
            line = $0
            if (cont) { cont = (line ~ /\\[ \t]*$/); next }
            if (!incomment && line ~ /^[ \t]*#/) { cont = (line ~ /\\[ \t]*$/); next }
            out = ""
            while (line != "") {
                if (incomment) {
                    p = index(line, "*/")
                    if (p == 0) { line = ""; break }
                    line = substr(line, p + 2); incomment = 0
                } else {
                    p = index(line, "/*"); q = index(line, "//")
                    if (q > 0 && (p == 0 || q < p)) { out = out substr(line, 1, q - 1); line = ""; break }
                    if (p > 0) { out = out substr(line, 1, p - 1); line = substr(line, p + 2); incomment = 1 }
                    else { out = out line; line = "" }
                }
            }
            line = out
            gsub(/"([^"\\]|\\.)*"/, "\"\"", line)
            gsub(/'"'"'([^'"'"'\\]|\\.)*'"'"'/, "0", line)
            t = trim(line)
            if (t == "") next
            ctx = depth > 0 ? kind[depth] : "ns"

            if (t ~ /^Q_(OBJECT|GADGET)$/) { if (ctx == "class") need[depth] = 1; next }
            if (t ~ /^Q_[A-Z_]+\(.*\)$/) { acc = ""; next }
            if (t ~ /^((public|protected|private)([ \t]+(slots|Q_SLOTS))?|signals|Q_SIGNALS)[ \t]*:$/) { acc = ""; next }

            if (t ~ /^namespace([ \t]|$)/ && t !~ /;/) pending = "ns"
            if (t ~ /^(class|struct)[ \t]+[A-Za-z_]/ && t !~ /;[ \t]*$/) {
                pending = "class"
                header_line = NR
                header_macro = macro_in(t)
                header_name = t
                sub(/^(class|struct)[ \t]+/, "", header_name)
                sub(/^[A-Z0-9_]+_EXPORT[ \t]+/, "", header_name)
                sub(/[^A-Za-z0-9_].*$/, "", header_name)
                header_template = (acc ~ /^[ \t]*template/)
                acc = ""
            }

            if (acc == "") stmt_line = NR
            acc = acc " " t
            opens = gsub(/\{/, "{", t); closes = gsub(/\}/, "}", t)
            if (opens > closes) {
                depth++
                kind[depth] = pending == "" ? "other" : pending
                if (kind[depth] == "class") {
                    name[depth] = header_name; line_of[depth] = header_line
                    macro[depth] = header_macro; tmpl[depth] = header_template
                    need[depth] = 0
                    check_macro(header_line, header_macro)
                }
                pending = ""; acc = ""
            } else if (closes > opens) {
                for (i = closes - opens; i > 0 && depth > 0; i--) {
                    if (kind[depth] == "class" && need[depth] && !tmpl[depth] && macro[depth] == "")
                        report(line_of[depth], "class " name[depth] " needs " wanted())
                    depth--
                }
                acc = ""
            } else if (opens > 0) {
                acc = ""
            } else if (t ~ /;[ \t]*$/) {
                statement(acc, ctx); acc = ""
            }
        }
        END { exit bad }
    ' "${header_path}" || status=1
done < <(find "${src_dir}/include/aide" -name '*.hpp' | sort)

exit "${status}"
