include(GenerateExportHeader)

# Generates the export header of an aIDE library and adds it to the target's
# public header file set.
#
#   aide_generate_export_header(<target> BASE_NAME <name> HEADER <path>)
#
# The header defines <NAME>_EXPORT (e.g. AIDECORE_EXPORT for BASE_NAME
# AideCore), which marks a public class or free function as part of the
# shared library's interface. <path> is the header's include path, e.g.
# aide/aidecore_export.h. All aIDE libraries share one generated include
# root, as they share aide/src/include. For a static library <NAME>_STATIC_DEFINE is set,
# which makes the macro expand to nothing.
#
# Like Qt (qcompilerdetection.h), the header turns off MSVC warnings C4251
# and C4275: exported classes hold std:: members and derive from header-only
# interfaces, which is safe because aIDE and its users must use the same
# compiler and standard library anyway (ADR 0005).
function(aide_generate_export_header target)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "BASE_NAME;HEADER" "")
  if(NOT arg_BASE_NAME OR NOT arg_HEADER)
    message(
      FATAL_ERROR
      "aide_generate_export_header(${target}) needs BASE_NAME and HEADER"
    )
  endif()

  set(include_dir ${PROJECT_BINARY_DIR}/generated_include)

  set(
    msvc_warnings
    "#if defined(_MSC_VER) && !defined(__clang__)
#  pragma warning(disable : 4251 4275)
#endif"
  )

  generate_export_header(
    ${target}
    BASE_NAME ${arg_BASE_NAME}
    EXPORT_FILE_NAME ${include_dir}/${arg_HEADER}
    CUSTOM_CONTENT_FROM_VARIABLE msvc_warnings
  )

  target_sources(
    ${target}
    PUBLIC
      FILE_SET HEADERS
        BASE_DIRS ${include_dir}
        FILES ${include_dir}/${arg_HEADER}
  )

  get_target_property(type ${target} TYPE)
  if(type STREQUAL "STATIC_LIBRARY")
    string(TOUPPER "${arg_BASE_NAME}" upper_base_name)
    target_compile_definitions(
      ${target}
      PUBLIC ${upper_base_name}_STATIC_DEFINE
    )
  endif()
endfunction()
