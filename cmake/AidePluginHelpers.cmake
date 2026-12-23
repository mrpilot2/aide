# Creates a Plugin: a shared library that aIDE finds in an Install Location and
# loads at run time.
#
#   aide_add_plugin(
#     <target>
#     DESCRIPTOR <plugin.json>
#     CLASS <C++ class>
#     HEADER <header>
#     SOURCES <source>...
#   )
#
# DESCRIPTOR is the Plugin Descriptor, a JSON object with the texts "id",
# "name", "version" (major.minor.patch) and "vendor". CLASS is the class that
# implements aide::PluginInterface, with its namespace, and HEADER the header
# that defines it. The entry point of the library is generated.
#
# The library is named after the Plugin ID and written to
# ${CMAKE_BINARY_DIR}/plugins/<Plugin ID>/, so ${CMAKE_BINARY_DIR}/plugins can
# be used as an Install Location. Use target_link_libraries() and the like on
# <target> as usual.
#
# Plugins need a shared aIDE (ADR 0005): with a static one this is an error.
function(aide_add_plugin target)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "DESCRIPTOR;CLASS;HEADER" "SOURCES")
  if(arg_UNPARSED_ARGUMENTS)
    message(
      FATAL_ERROR
      "aide_add_plugin(${target}): unknown arguments ${arg_UNPARSED_ARGUMENTS}"
    )
  endif()
  foreach(required IN ITEMS DESCRIPTOR CLASS HEADER SOURCES)
    if(NOT arg_${required})
      message(FATAL_ERROR "aide_add_plugin(${target}) needs ${required}")
    endif()
  endforeach()

  get_target_property(aide_type Aide::AideCore TYPE)
  if(NOT aide_type STREQUAL "SHARED_LIBRARY")
    message(
      FATAL_ERROR
      "aide_add_plugin(${target}): plugins need a shared aIDE, but this one is "
      "static. Build aIDE with BUILD_SHARED_LIBS=ON."
    )
  endif()

  # The descriptor gives the library its name, so configure again when it
  # changes.
  cmake_path(ABSOLUTE_PATH arg_DESCRIPTOR OUTPUT_VARIABLE descriptor_file)
  set_property(
    DIRECTORY
    APPEND
    PROPERTY CMAKE_CONFIGURE_DEPENDS "${descriptor_file}"
  )
  file(READ "${descriptor_file}" descriptor)
  string(JSON plugin_id ERROR_VARIABLE json_error GET "${descriptor}" id)
  if(json_error OR plugin_id STREQUAL "")
    message(
      FATAL_ERROR
      "aide_add_plugin(${target}): no Plugin ID in ${descriptor_file}: "
      "${json_error}"
    )
  endif()

  string(MAKE_C_IDENTIFIER "${plugin_id}" plugin_identifier)
  # Named after the plugin, so no two plugins define the same symbols.
  set(factory_class "AidePluginFactory_${plugin_identifier}")
  set(factory_name "${target}_pluginfactory")
  set(generated_dir "${CMAKE_CURRENT_BINARY_DIR}/${target}_plugin")
  set(metadata_file "${generated_dir}/metadata.json")
  cmake_path(ABSOLUTE_PATH arg_HEADER OUTPUT_VARIABLE plugin_header)

  # aIDE reads this back in readPluginDescriptor().
  string(JSON metadata SET "{}" descriptor "${descriptor}")
  file(CONFIGURE OUTPUT "${metadata_file}" CONTENT "${metadata}" @ONLY)
  configure_file(
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/pluginfactory.cpp.in"
    "${generated_dir}/${factory_name}.cpp"
    @ONLY
  )

  qt6_add_plugin(${target} SHARED CLASS_NAME ${factory_class})
  target_sources(
    ${target}
    PRIVATE
      ${arg_SOURCES}
      "${plugin_header}"
      "${generated_dir}/${factory_name}.cpp"
  )
  target_link_libraries(${target} PRIVATE Aide::AideCore Qt6::Core)

  # The generator expression keeps multi-config generators from appending a
  # folder per configuration, in which aIDE would not find the library.
  set(output_dir "$<1:${CMAKE_BINARY_DIR}/plugins/${plugin_id}>")
  set_target_properties(
    ${target}
    PROPERTIES
      AUTOMOC ON
      OUTPUT_NAME "${plugin_id}"
      LIBRARY_OUTPUT_DIRECTORY "${output_dir}"
      RUNTIME_OUTPUT_DIRECTORY "${output_dir}"
  )
  foreach(config IN LISTS CMAKE_CONFIGURATION_TYPES CMAKE_BUILD_TYPE)
    string(TOUPPER "${config}" config)
    # Otherwise set from the project's CMAKE_..._<CONFIG> variables.
    set_target_properties(
      ${target}
      PROPERTIES
        ${config}_POSTFIX ""
        LIBRARY_OUTPUT_DIRECTORY_${config} "${output_dir}"
        RUNTIME_OUTPUT_DIRECTORY_${config} "${output_dir}"
    )
  endforeach()
endfunction()
