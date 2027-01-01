# Creates a Plugin: a shared library that aIDE finds in an Install Location and
# loads at run time.
#
#   aide_add_plugin(
#     <target>
#     SDK <Plugin SDK target>
#     DESCRIPTOR <plugin.json>
#     CLASS <C++ class>
#     HEADER <header>
#     SOURCES <source>...
#     [TS_FILES <Plugin ID>_<language>.ts...]
#     [OUTPUT_DIRECTORY <directory>]
#   )
#
# SDK is the target the client application created with aide_add_plugin_sdk(),
# e.g. MyApplication::PluginSdk. It is linked, and the library records its
# application ID and Plugin API Version: the plugin only runs in an application
# with the same ones.
#
# DESCRIPTOR is the Plugin Descriptor, a JSON object whose values are texts,
# except dependencies and requiresRestart:
#   id           the Plugin ID: at least two segments of a-z, 0-9, _ and -,
#                separated by dots. The prefix "aide." is reserved
#   name
#   version      major.minor.patch, by default PROJECT_VERSION
#   vendor
#   description, group, copyright, license   optional
#   projectUrl, docsUrl                      optional, http or https
#   helpBaseUrl  optional, http or https without ? or #: the plugin's help
#                site, where its Help Topic <Plugin ID>/<rest> opens on
#                <helpBaseUrl>/<rest>/. Without it, the plugin's Help Topics
#                open on the client's help site
#   dependencies optional, an array of the Plugins it needs, e.g.
#                [{"id": "com.acme.core", "version": "1.2.0"},
#                 {"id": "com.acme.charts", "optional": true}]
#                "version" (optional) asks for the same major version and at
#                least that one; "optional": true lets the plugin run without
#                it. A plugin can't depend on itself or list a Plugin ID twice
#   requiresRestart optional, true if enabling or disabling the plugin takes
#                effect only after a restart of the application
# name[<language>] and description[<language>] are translations, e.g.
# "name[de]". Anything missing, malformed or unknown is an error.
#
# CLASS is the class that implements aide::PluginInterface, with its namespace,
# and HEADER the header that defines it. The entry point of the library is
# generated.
#
# TS_FILES are the plugin's Qt Linguist translations, e.g. com.acme.charts_de.ts:
# each must be named after the Plugin ID and a language, else it is an error.
# They are compiled into the library under
# :/aide/plugins/<Plugin ID>/translations/, from which aIDE installs the one
# for the application's language before start() and removes it after stop(). A
# missing language is no error: the texts stay untranslated. The plugin's
# languages aren't offered as languages of the application. The files are
# passed to qt_add_translations(), which creates its usual lupdate target to
# update them from the sources; it needs Qt's LinguistTools.
#
# The library is named after the Plugin ID and written to
# <directory>/<Plugin ID>/, so <directory> can be used as an Install Location.
# OUTPUT_DIRECTORY is <directory>, by default ${CMAKE_BINARY_DIR}/plugins; a
# relative one is below CMAKE_CURRENT_BINARY_DIR. Use target_link_libraries() and the like on
# <target> as usual.
#
# Plugins need a shared aIDE (ADR 0005): with a static one this is an error.
#
# aIDE refuses a plugin that was built with other versions of aIDE, Qt, spdlog or
# fmt, or with another C++ ABI, standard library or MSVC runtime. This function
# records those of aIDE in the library. It is an error if Qt has another version
# than the one aIDE was built with, and the library doesn't compile if anything
# else differs.
function(aide_add_plugin target)
  cmake_parse_arguments(
    PARSE_ARGV 1
    arg
    ""
    "SDK;DESCRIPTOR;CLASS;HEADER;OUTPUT_DIRECTORY"
    "SOURCES;TS_FILES"
  )
  if(arg_UNPARSED_ARGUMENTS)
    message(
      FATAL_ERROR
      "aide_add_plugin(${target}): unknown arguments ${arg_UNPARSED_ARGUMENTS}"
    )
  endif()
  foreach(
    required
    IN
    ITEMS SDK DESCRIPTOR CLASS HEADER SOURCES
  )
    if(NOT arg_${required})
      message(FATAL_ERROR "aide_add_plugin(${target}) needs ${required}")
    endif()
  endforeach()

  _aide_require_shared_aide("aide_add_plugin(${target})")

  if(NOT TARGET "${arg_SDK}")
    message(
      FATAL_ERROR
      "aide_add_plugin(${target}): there is no target ${arg_SDK}. Find the "
      "client application's Plugin SDK package first."
    )
  endif()
  get_target_property(application_id "${arg_SDK}" AIDE_APPLICATION_ID)
  get_target_property(plugin_api_version "${arg_SDK}" AIDE_PLUGIN_API_VERSION)
  if(NOT application_id OR plugin_api_version MATCHES "-NOTFOUND$")
    message(
      FATAL_ERROR
      "aide_add_plugin(${target}): ${arg_SDK} is no Plugin SDK created with "
      "aide_add_plugin_sdk()"
    )
  endif()

  _aide_build_configs(configs config_dir)
  _aide_check_qt_version("${target}")

  # The descriptor is checked here and gives the library its name, so configure
  # again when it changes.
  cmake_path(ABSOLUTE_PATH arg_DESCRIPTOR OUTPUT_VARIABLE descriptor_file)
  set_property(
    DIRECTORY
    APPEND
    PROPERTY CMAKE_CONFIGURE_DEPENDS "${descriptor_file}"
  )
  _aide_read_plugin_descriptor(
    "aide_add_plugin(${target})"
    "${descriptor_file}"
    descriptor
    plugin_id
  )

  _aide_check_plugin_translation_files(
    "aide_add_plugin(${target})"
    "${plugin_id}"
    "${arg_TS_FILES}"
  )

  string(MAKE_C_IDENTIFIER "${plugin_id}" plugin_identifier)
  # Named after the plugin, so no two plugins define the same symbols.
  set(factory_class "AidePluginFactory_${plugin_identifier}")
  set(factory_name "${target}_pluginfactory")
  set(generated_dir "${CMAKE_CURRENT_BINARY_DIR}/${target}_plugin")
  # One per build configuration, in the include path of its own.
  set(metadata_file "${target}_metadata.json")
  set(checks_file "${target}_buildvaluechecks.hpp")
  cmake_path(ABSOLUTE_PATH arg_HEADER OUTPUT_VARIABLE plugin_header)

  foreach(config IN LISTS configs)
    _aide_build_values("${config}" build_values)
    _aide_build_value_checks("${build_values}" checks)
    file(
      CONFIGURE
      OUTPUT "${generated_dir}/${config}/${checks_file}"
      CONTENT
        "// Generated by aide_add_plugin().
${checks}"
      @ONLY
    )

    string(
      JSON build_values
      SET "${build_values}"
      applicationId
      "\"${application_id}\""
    )
    string(
      JSON build_values
      SET "${build_values}"
      pluginApiVersion
      "\"${plugin_api_version}\""
    )

    # For aIDE's own tests only: a JSON object whose texts replace the recorded
    # ones, for a plugin that seems to be built with something else.
    if(DEFINED _AIDE_TEST_PLUGIN_BUILD_VALUES)
      _aide_json_keys("${_AIDE_TEST_PLUGIN_BUILD_VALUES}" names)
      foreach(name IN LISTS names)
        string(JSON value GET "${_AIDE_TEST_PLUGIN_BUILD_VALUES}" "${name}")
        string(JSON build_values SET "${build_values}" "${name}" "\"${value}\"")
      endforeach()
    endif()

    # aIDE reads this back in PluginManager. The format is
    # PLUGIN_DESCRIPTOR_FORMAT in plugindescriptorreader.hpp. In every format
    # the ID, name, version, vendor and build values stay where they are.
    string(JSON metadata SET "{}" format 1)
    string(JSON metadata SET "${metadata}" descriptor "${descriptor}")
    string(JSON metadata SET "${metadata}" buildValues "${build_values}")
    # Not file(CONFIGURE), which would replace an @word@ in the author's texts.
    set(metadata_path "${generated_dir}/${config}/${metadata_file}")
    set(old_metadata "")
    if(EXISTS "${metadata_path}")
      file(READ "${metadata_path}" old_metadata)
    endif()
    if(NOT "${metadata}" STREQUAL "${old_metadata}")
      file(WRITE "${metadata_path}" "${metadata}")
    endif()
  endforeach()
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
  target_include_directories(${target} PRIVATE "${generated_dir}/${config_dir}")
  target_link_libraries(${target} PRIVATE "${arg_SDK}" Aide::AideCore Qt6::Core)

  set_target_properties(
    ${target}
    PROPERTIES
      AUTOMOC ON
      # aide_install_plugin() and aide_add_plugin_test() read them.
      AIDE_PLUGIN_ID "${plugin_id}"
      AIDE_PLUGIN_SDK "${arg_SDK}"
  )
  if(arg_OUTPUT_DIRECTORY)
    cmake_path(
      ABSOLUTE_PATH arg_OUTPUT_DIRECTORY
      BASE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
      NORMALIZE
    )
    _aide_set_plugin_output(${target} "${plugin_id}" "${arg_OUTPUT_DIRECTORY}")
  else()
    _aide_set_plugin_output(${target} "${plugin_id}")
  endif()

  if(arg_TS_FILES)
    # Its targets are imported per directory, its commands everywhere.
    if(NOT TARGET Qt6::lrelease)
      find_package(Qt6 REQUIRED COMPONENTS LinguistTools)
    endif()
    # The prefix is pluginTranslationsFolder() in applicationbuilder.cpp.
    qt6_add_translations(
      ${target}
      TS_FILES ${arg_TS_FILES}
      RESOURCE_PREFIX "/aide/plugins/${plugin_id}/translations"
      LUPDATE_OPTIONS -locations none
    )
  endif()
endfunction()

# Installs a Plugin created with aide_add_plugin() into a folder of its own.
#
#   aide_install_plugin(
#     <target>
#     DESTINATION <directory>
#     [LIBRARIES <shared library target>...]
#   )
#
# Installs the plugin into <directory>/<Plugin ID>/, so <directory> is the
# Install Location. A relative one is below CMAKE_INSTALL_PREFIX.
#
# LIBRARIES are shared libraries of this project that the plugin needs. They are
# installed next to it, and it finds them there on every platform. Install
# prebuilt ones with install(FILES) into the same folder. What the plugin needs
# besides these is not collected.
#
# Installed, the plugin and LIBRARIES look for libraries in their own folder
# only. Qt, aIDE, spdlog and fmt are the ones the application has loaded, so
# they can't be LIBRARIES.
function(aide_install_plugin target)
  set(caller "aide_install_plugin(${target})")
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "DESTINATION" "LIBRARIES")
  if(arg_UNPARSED_ARGUMENTS)
    message(
      FATAL_ERROR
      "${caller}: unknown arguments ${arg_UNPARSED_ARGUMENTS}"
    )
  endif()
  if(arg_KEYWORDS_MISSING_VALUES)
    message(
      FATAL_ERROR
      "${caller}: no value for ${arg_KEYWORDS_MISSING_VALUES}"
    )
  endif()
  if(NOT arg_DESTINATION)
    message(FATAL_ERROR "${caller} needs DESTINATION")
  endif()

  _aide_require_plugin("${caller}" "${target}" plugin_id)

  _aide_shared_libraries("${caller}" "${arg_LIBRARIES}" libraries)
  foreach(library IN LISTS libraries)
    # Targets of this project if it builds aIDE itself, e.g. with FetchContent.
    # applicationlibraries.cpp recognises the same ones at run time.
    if(
      library
        MATCHES
        "^(Aide(BuildInformation|Core|Gui|Logger|PluginTesting|Utils|Qt6Application|Qt6CoreApplication|Qt6Widgets)|spdlog|fmt)$"
    )
      message(
        FATAL_ERROR
        "${caller}: ${library} must not be installed with a plugin, which uses "
        "the application's"
      )
    endif()
  endforeach()

  if(APPLE)
    set(own_folder "@loader_path")
  else()
    set(own_folder "$ORIGIN")
  endif()
  set_target_properties(
    ${target}
    ${libraries}
    PROPERTIES
      INSTALL_RPATH "${own_folder}"
      INSTALL_RPATH_USE_LINK_PATH OFF
      INSTALL_REMOVE_ENVIRONMENT_RPATH ON
      # Install names on macOS.
      MACOSX_RPATH ON
      INSTALL_NAME_DIR "@rpath"
  )
  # No ARCHIVE: a plugin folder needs no import libraries.
  set(folder "${arg_DESTINATION}/${plugin_id}")
  install(
    TARGETS ${target} ${libraries}
    LIBRARY DESTINATION "${folder}" NAMELINK_SKIP
    RUNTIME DESTINATION "${folder}"
  )
endfunction()

# Sets up a test executable to start real Plugins with the Plugin Test Host,
# the class aide::PluginTestHost from <aide/plugintesthost.hpp>.
#
#   aide_add_plugin_test(<test> PLUGINS <plugin target>...)
#
# <test> is an executable target. PLUGINS are the Plugins under test, created
# with aide_add_plugin() in this project. The function links the library
# Aide::AidePluginTesting and the Plugins' Plugin SDKs to <test>, builds the
# Plugins before it, and defines aide::pluginsUnderTest() in it: the folders
# aide_add_plugin() writes the Plugins to, to pass to the Plugin Test Host. It
# doesn't register a test with CTest, so use any test framework.
#
# Needs a shared aIDE, like aide_add_plugin().
function(aide_add_plugin_test test)
  set(caller "aide_add_plugin_test(${test})")
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "PLUGINS")
  if(arg_UNPARSED_ARGUMENTS)
    message(
      FATAL_ERROR
      "${caller}: unknown arguments ${arg_UNPARSED_ARGUMENTS}"
    )
  endif()
  if(NOT arg_PLUGINS)
    message(FATAL_ERROR "${caller} needs PLUGINS")
  endif()
  set(type "")
  if(TARGET "${test}")
    get_target_property(type "${test}" TYPE)
  endif()
  if(NOT type STREQUAL "EXECUTABLE")
    message(FATAL_ERROR "${caller}: ${test} is no executable target")
  endif()
  _aide_require_shared_aide("${caller}")

  set(folders "")
  set(sdks "")
  foreach(plugin IN LISTS arg_PLUGINS)
    _aide_require_plugin("${caller}" "${plugin}" plugin_id)
    get_target_property(sdk "${plugin}" AIDE_PLUGIN_SDK)
    list(APPEND sdks "${sdk}")
    list(APPEND folders "\"$<TARGET_FILE_DIR:${plugin}>\"")
  endforeach()
  list(REMOVE_DUPLICATES sdks)
  # String literals separated by commas, which plugintesthost.hpp puts into a
  # QStringList.
  list(JOIN folders "," folder_literals)

  target_compile_definitions(
    ${test}
    PRIVATE "AIDE_PLUGINS_UNDER_TEST=${folder_literals}"
  )
  target_link_libraries(${test} PRIVATE Aide::AidePluginTesting ${sdks})
  add_dependencies(${test} ${arg_PLUGINS})
endfunction()

# Creates a client application's Plugin SDK: what plugins for it are built with.
#
#   aide_add_plugin_sdk(
#     <target>
#     NAMESPACE <namespace>::
#     PACKAGE <package>
#     APPLICATION_ID <id>
#     [PLUGIN_API_VERSION <version>]
#     [HEADERS [BASE_DIRS <directory>...] FILES <header>...]
#     [LIBRARIES <shared library target>...]
#     [DEPENDENCIES <package>...]
#   )
#
# <target> is an INTERFACE library, also available as <namespace>::<target>.
# Link it to the application too, so that both sides use the same headers.
#
# APPLICATION_ID identifies the application and has the syntax of a Plugin ID:
# at least two segments of a-z, 0-9, _ and -, separated by dots.
# PLUGIN_API_VERSION is the version of what the application offers to plugins,
# by default PROJECT_VERSION. It consists of letters, digits and . _ + - and is
# compared as a text: a plugin built for another one doesn't run.
#
# HEADERS are the headers of the application's Services, given like a file set
# in target_sources(). LIBRARIES are the shared libraries of this project that
# the Services need; they and their file sets of headers are linked, installed
# and exported with <target>, so don't export them elsewhere.
#
# The generated header <<package>/pluginsdkinfo.hpp> defines pluginSdkInfo() in
# the C++ namespace <namespace> in lower case. The application passes its result
# to aide::ApplicationConfig::setPluginSdk().
#
# Installing the project installs the CMake package <package>. Its version is
# PROJECT_VERSION, and only that exact version is compatible. It requires
# exactly this aIDE and provides aide_add_plugin(), aide_install_plugin() and
# aide_add_plugin_test() with the library Aide::AidePluginTesting.
#
# aIDE's package finds Qt6::Core, Qt6::Widgets, spdlog and fmt. If LIBRARIES or
# HEADERS need more, such as Qt6::Network or a third-party package, list it in
# DEPENDENCIES: one quoted text per package with the arguments of
# find_dependency(), e.g. "Qt6 COMPONENTS Network Sql" "OpenSSL 3", separated
# by spaces, not semicolons. The package finds them in this order after aIDE,
# so plugin authors only find <package>.
#
# Needs a shared aIDE, like aide_add_plugin().
function(aide_add_plugin_sdk target)
  set(caller "aide_add_plugin_sdk(${target})")
  cmake_parse_arguments(
    PARSE_ARGV 1
    arg
    ""
    "NAMESPACE;PACKAGE;APPLICATION_ID;PLUGIN_API_VERSION"
    "HEADERS;LIBRARIES;DEPENDENCIES"
  )
  if(arg_UNPARSED_ARGUMENTS)
    message(
      FATAL_ERROR
      "${caller}: unknown arguments ${arg_UNPARSED_ARGUMENTS}"
    )
  endif()
  if(arg_KEYWORDS_MISSING_VALUES)
    message(
      FATAL_ERROR
      "${caller}: no value for ${arg_KEYWORDS_MISSING_VALUES}"
    )
  endif()
  foreach(required IN ITEMS NAMESPACE PACKAGE APPLICATION_ID)
    if(NOT arg_${required})
      message(FATAL_ERROR "${caller} needs ${required}")
    endif()
  endforeach()
  if("${PROJECT_VERSION}" STREQUAL "")
    message(
      FATAL_ERROR
      "${caller}: the package gets the version of the project, but project() "
      "has none"
    )
  endif()
  if(NOT DEFINED arg_PLUGIN_API_VERSION)
    set(arg_PLUGIN_API_VERSION "${PROJECT_VERSION}")
  endif()

  if(NOT arg_NAMESPACE MATCHES "^([A-Za-z_][A-Za-z0-9_]*::)+$")
    message(
      FATAL_ERROR
      "${caller}: NAMESPACE must be a C++ namespace followed by ::, not "
      "'${arg_NAMESPACE}'"
    )
  endif()
  if(NOT arg_PACKAGE MATCHES "^[A-Za-z][A-Za-z0-9_-]*$")
    message(FATAL_ERROR "${caller}: '${arg_PACKAGE}' is no valid PACKAGE name")
  endif()
  if(NOT arg_APPLICATION_ID MATCHES "^[a-z0-9_-]+(\\.[a-z0-9_-]+)+$")
    message(
      FATAL_ERROR
      "${caller}: APPLICATION_ID must be at least two segments of a-z, 0-9, _ "
      "and -, separated by dots, e.g. com.acme.app, not '${arg_APPLICATION_ID}'"
    )
  endif()
  if(NOT arg_PLUGIN_API_VERSION MATCHES "^[A-Za-z0-9._+-]+$")
    message(
      FATAL_ERROR
      "${caller}: PLUGIN_API_VERSION may only have letters, digits and . _ + -, "
      "not '${arg_PLUGIN_API_VERSION}'"
    )
  endif()
  if(arg_HEADERS)
    cmake_parse_arguments(headers "" "" "BASE_DIRS;FILES" ${arg_HEADERS})
    if(headers_UNPARSED_ARGUMENTS OR NOT headers_FILES)
      message(
        FATAL_ERROR
        "${caller}: HEADERS must be [BASE_DIRS <directory>...] FILES "
        "<header>..., not '${arg_HEADERS}'"
      )
    endif()
  endif()
  # find_dependency() calls for the package config, one per entry.
  set(find_dependencies "")
  # DEPENDENCIES "" makes an empty list, which the loop doesn't see.
  set(dependencies "${arg_DEPENDENCIES}")
  if(DEFINED arg_DEPENDENCIES AND dependencies STREQUAL "")
    set(dependencies ";")
  endif()
  foreach(dependency IN LISTS dependencies)
    string(STRIP "${dependency}" dependency)
    if(dependency STREQUAL "")
      message(
        FATAL_ERROR
        "${caller}: DEPENDENCIES has an empty entry; each one is the "
        "arguments of find_dependency(), e.g. \"Qt6 COMPONENTS Network\""
      )
    endif()
    string(APPEND find_dependencies "find_dependency(${dependency})\n")
  endforeach()
  # The application and each plugin would have their own copy of a static one.
  _aide_shared_libraries("${caller}" "${arg_LIBRARIES}" libraries)
  _aide_require_shared_aide("${caller}")

  string(TOLOWER "${arg_NAMESPACE}" cpp_namespace)
  string(REGEX REPLACE "::$" "" cpp_namespace "${cpp_namespace}")
  string(MAKE_C_IDENTIFIER "${arg_PACKAGE}_PLUGINSDKINFO_HPP" include_guard)
  string(TOUPPER "${include_guard}" include_guard)
  set(generated_dir "${CMAKE_CURRENT_BINARY_DIR}/${target}_sdk")
  set(info_header "${generated_dir}/include/${arg_PACKAGE}/pluginsdkinfo.hpp")
  configure_file(
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/pluginsdkinfo.hpp.in"
    "${info_header}"
    @ONLY
  )

  add_library(${target} INTERFACE)
  add_library(${arg_NAMESPACE}${target} ALIAS ${target})
  # aide_add_plugin() reads these, also from the installed package.
  set_target_properties(
    ${target}
    PROPERTIES
      AIDE_APPLICATION_ID "${arg_APPLICATION_ID}"
      AIDE_PLUGIN_API_VERSION "${arg_PLUGIN_API_VERSION}"
      EXPORT_PROPERTIES "AIDE_APPLICATION_ID;AIDE_PLUGIN_API_VERSION"
  )
  target_link_libraries(${target} INTERFACE Aide::AideCore ${libraries})
  target_sources(
    ${target}
    INTERFACE
      FILE_SET aide_plugin_sdk_info
        TYPE HEADERS
        BASE_DIRS "${generated_dir}/include"
        FILES "${info_header}"
  )
  if(arg_HEADERS)
    if(NOT headers_BASE_DIRS)
      set(headers_BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}")
    endif()
    target_sources(
      ${target}
      INTERFACE
        FILE_SET HEADERS BASE_DIRS ${headers_BASE_DIRS} FILES ${headers_FILES}
    )
  endif()

  _aide_install_plugin_sdk(
    "${arg_PACKAGE}"
    "${arg_NAMESPACE}"
    "${generated_dir}"
    "${find_dependencies}"
    ${target}
    ${libraries}
  )
endfunction()

# Installs the targets given last as the CMake package <package>, whose files
# are generated in <generated_dir>. Its config runs <find_dependencies>, CMake
# code, after finding aIDE.
function(
  _aide_install_plugin_sdk
  package
  namespace
  generated_dir
  find_dependencies
)
  include(GNUInstallDirs)
  include(CMakePackageConfigHelpers)

  set(package_dir "${CMAKE_INSTALL_LIBDIR}/cmake/${package}")
  foreach(installed IN LISTS ARGN)
    get_target_property(file_sets ${installed} INTERFACE_HEADER_SETS)
    set(file_set_rules "")
    if(file_sets)
      foreach(file_set IN LISTS file_sets)
        list(
          APPEND file_set_rules
          FILE_SET
          ${file_set}
          DESTINATION
          "${CMAKE_INSTALL_INCLUDEDIR}/${package}"
        )
      endforeach()
    endif()
    install(TARGETS ${installed} EXPORT ${package}Targets ${file_set_rules})
  endforeach()
  install(
    EXPORT ${package}Targets
    DESTINATION "${package_dir}"
    NAMESPACE ${namespace}
  )

  get_property(aide_configs GLOBAL PROPERTY AIDE_BUILD_VALUES_CONFIGS)
  list(GET aide_configs 0 config)
  _aide_build_values("${config}" values)
  string(JSON aide_version GET "${values}" aide)
  configure_package_config_file(
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/PluginSdkConfig.cmake.in"
    "${generated_dir}/${package}Config.cmake"
    INSTALL_DESTINATION "${package_dir}"
    NO_SET_AND_CHECK_MACRO
    NO_CHECK_REQUIRED_COMPONENTS_MACRO
  )
  write_basic_package_version_file(
    "${generated_dir}/${package}ConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY ExactVersion
  )
  install(
    FILES
      "${generated_dir}/${package}Config.cmake"
      "${generated_dir}/${package}ConfigVersion.cmake"
    DESTINATION "${package_dir}"
  )
endfunction()

# Sets <out_libraries> to the real names of the targets <names>. Stops <caller>
# unless they are shared libraries built by this project, which is what can be
# installed and shared.
function(_aide_shared_libraries caller names out_libraries)
  set(libraries "")
  foreach(library IN LISTS names)
    if(NOT TARGET "${library}")
      message(FATAL_ERROR "${caller}: LIBRARIES: there is no target ${library}")
    endif()
    get_target_property(aliased "${library}" ALIASED_TARGET)
    if(aliased)
      set(library "${aliased}")
    endif()
    get_target_property(type "${library}" TYPE)
    get_target_property(imported "${library}" IMPORTED)
    if(imported OR NOT type STREQUAL "SHARED_LIBRARY")
      message(
        FATAL_ERROR
        "${caller}: LIBRARIES must be shared libraries built by this project, "
        "but ${library} isn't one"
      )
    endif()
    list(APPEND libraries "${library}")
  endforeach()
  set(${out_libraries} "${libraries}" PARENT_SCOPE)
endfunction()

# Stops <caller> unless every file in <files> is named
# <plugin_id>_<language>.ts.
function(_aide_check_plugin_translation_files caller plugin_id files)
  string(LENGTH "${plugin_id}_" prefix_length)
  foreach(file IN LISTS files)
    cmake_path(GET file FILENAME name)
    string(FIND "${name}" "${plugin_id}_" prefix_at)
    set(language "")
    if(prefix_at EQUAL 0)
      string(SUBSTRING "${name}" ${prefix_length} -1 language)
    endif()
    if(NOT language MATCHES "^[A-Za-z0-9]+(_[A-Za-z0-9]+)*\\.ts$")
      message(
        FATAL_ERROR
        "${caller}: ${name} must be named ${plugin_id}_<language>.ts"
      )
    endif()
  endforeach()
endfunction()

# Sets <out_plugin_id> to the Plugin ID of <target>. Stops <caller> unless it is
# a plugin created with aide_add_plugin().
function(_aide_require_plugin caller target out_plugin_id)
  set(plugin_id "")
  if(TARGET "${target}")
    get_target_property(plugin_id "${target}" AIDE_PLUGIN_ID)
  endif()
  if(NOT plugin_id)
    message(
      FATAL_ERROR
      "${caller}: ${target} is no plugin created with aide_add_plugin()"
    )
  endif()
  set(${out_plugin_id} "${plugin_id}" PARENT_SCOPE)
endfunction()

# Stops <caller> if aIDE is static: plugins need a shared one (ADR 0005).
function(_aide_require_shared_aide caller)
  get_target_property(aide_type Aide::AideCore TYPE)
  if(NOT aide_type STREQUAL "SHARED_LIBRARY")
    message(
      FATAL_ERROR
      "${caller}: plugins need a shared aIDE, but this one is static. Build "
      "aIDE with BUILD_SHARED_LIBS=ON."
    )
  endif()
endfunction()

# Names the library after the Plugin ID and writes it to
# <directory>/<Plugin ID>/, where <directory> is the optional argument after
# <plugin_id>, by default ${CMAKE_BINARY_DIR}/plugins.
function(_aide_set_plugin_output target plugin_id)
  set(plugins_dir "${CMAKE_BINARY_DIR}/plugins")
  if(ARGC GREATER 2)
    set(plugins_dir "${ARGV2}")
  endif()
  # The generator expression keeps multi-config generators from appending a
  # folder per configuration, in which aIDE would not find the library.
  set(output_dir "$<1:${plugins_dir}/${plugin_id}>")
  set_target_properties(
    ${target}
    PROPERTIES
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

# Reads the plugin.json <file>: sets <out_descriptor> to its content, with the
# version added if it has none, and <out_plugin_id> to the Plugin ID. Stops with
# everything that is wrong with it. aIDE checks the same rules at run time, in
# plugindescriptorreader.cpp.
function(_aide_read_plugin_descriptor caller file out_descriptor out_plugin_id)
  file(READ "${file}" descriptor)

  # An indented line of a message isn't wrapped.
  set(error_intro "${caller}: broken Plugin Descriptor\n  ${file}:")
  string(JSON count ERROR_VARIABLE json_error LENGTH "${descriptor}")
  if(NOT json_error AND count GREATER 0)
    # An array has a length too, but no member names.
    string(JSON ignored ERROR_VARIABLE json_error MEMBER "${descriptor}" 0)
  endif()
  if(json_error)
    message(FATAL_ERROR "${error_intro}\n  no JSON object: ${json_error}")
  endif()

  set(version_origin "")
  string(JSON type ERROR_VARIABLE missing TYPE "${descriptor}" version)
  if(missing AND NOT "${PROJECT_VERSION}" STREQUAL "")
    set(version_origin " (PROJECT_VERSION)")
    string(JSON descriptor SET "${descriptor}" version "\"${PROJECT_VERSION}\"")
  endif()

  set(problems "")
  foreach(required IN ITEMS id name version vendor)
    string(JSON type ERROR_VARIABLE missing TYPE "${descriptor}" ${required})
    if(missing)
      string(APPEND problems "\n  \"${required}\" is missing")
    endif()
  endforeach()

  string(JSON count LENGTH "${descriptor}")
  if(count GREATER 0)
    math(EXPR last "${count} - 1")
    foreach(index RANGE ${last})
      string(JSON field MEMBER "${descriptor}" ${index})
      string(JSON type TYPE "${descriptor}" "${field}")
      string(JSON value GET "${descriptor}" "${field}")
      if(field STREQUAL "dependencies")
        _aide_check_plugin_dependencies("${descriptor}" problem)
      else()
        _aide_check_plugin_descriptor_field(
          "${field}"
          "${type}"
          "${value}"
          problem
        )
      endif()
      if(problem)
        if(field STREQUAL "version")
          string(APPEND problem "${version_origin}")
        endif()
        string(APPEND problems "\n  \"${field}\" ${problem}")
      endif()
    endforeach()
  endif()
  if(problems)
    message(FATAL_ERROR "${error_intro}${problems}")
  endif()

  string(JSON plugin_id GET "${descriptor}" id)
  set(${out_descriptor} "${descriptor}" PARENT_SCOPE)
  set(${out_plugin_id} "${plugin_id}" PARENT_SCOPE)
endfunction()

# Sets <out_problem> to what is wrong with the "dependencies" of the plugin.json
# <descriptor>, or to an empty text.
function(_aide_check_plugin_dependencies descriptor out_problem)
  string(JSON type TYPE "${descriptor}" dependencies)
  if(NOT type STREQUAL "ARRAY")
    set(
      ${out_problem}
      "must be an array of objects such as {\"id\": \"com.acme.core\", \"version\": \"1.2.0\", \"optional\": true}"
      PARENT_SCOPE
    )
    return()
  endif()

  string(JSON own_id ERROR_VARIABLE no_id GET "${descriptor}" id)
  # aIDE reads the numbers as int, so allow nine digits.
  set(number "[0-9][0-9]?[0-9]?[0-9]?[0-9]?[0-9]?[0-9]?[0-9]?[0-9]?")
  set(problems "")
  set(seen "")
  string(JSON count LENGTH "${descriptor}" dependencies)
  if(count GREATER 0)
    math(EXPR last "${count} - 1")
    foreach(index RANGE ${last})
      string(JSON entry_type TYPE "${descriptor}" dependencies ${index})
      if(NOT entry_type STREQUAL "OBJECT")
        list(APPEND problems "entry ${index} must be an object")
        continue()
      endif()
      string(JSON entry GET "${descriptor}" dependencies ${index})

      string(JSON keys LENGTH "${entry}")
      if(keys GREATER 0)
        math(EXPR last_key "${keys} - 1")
        foreach(key_index RANGE ${last_key})
          string(JSON key MEMBER "${entry}" ${key_index})
          if(NOT key MATCHES "^(id|version|optional)$")
            list(APPEND problems "entry ${index}: \"${key}\" is unknown")
          endif()
        endforeach()
      endif()

      string(JSON id_type ERROR_VARIABLE missing TYPE "${entry}" id)
      if(missing)
        list(APPEND problems "entry ${index}: \"id\" is missing")
      else()
        string(JSON id GET "${entry}" id)
        if(
          NOT id_type STREQUAL "STRING"
          OR NOT id MATCHES "^[a-z0-9_-]+(\\.[a-z0-9_-]+)+$"
        )
          list(
            APPEND problems
            "entry ${index}: \"id\" must be a Plugin ID such as com.acme.core, not '${id}'"
          )
        elseif(NOT no_id AND id STREQUAL own_id)
          list(
            APPEND problems
            "entry ${index}: a plugin can't depend on itself"
          )
        elseif(id IN_LIST seen)
          list(APPEND problems "entry ${index}: ${id} is listed twice")
        else()
          list(APPEND seen "${id}")
        endif()
      endif()

      string(JSON version_type ERROR_VARIABLE missing TYPE "${entry}" version)
      if(NOT missing)
        string(JSON version GET "${entry}" version)
        if(
          NOT version_type STREQUAL "STRING"
          OR NOT version MATCHES "^${number}\\.${number}\\.${number}$"
        )
          list(
            APPEND problems
            "entry ${index}: \"version\" must be major.minor.patch, not '${version}'"
          )
        endif()
      endif()

      string(JSON optional_type ERROR_VARIABLE missing TYPE "${entry}" optional)
      if(NOT missing AND NOT optional_type STREQUAL "BOOLEAN")
        list(
          APPEND problems
          "entry ${index}: \"optional\" must be true or false"
        )
      endif()
    endforeach()
  endif()
  list(JOIN problems "; " problem)
  set(${out_problem} "${problem}" PARENT_SCOPE)
endfunction()

# Sets <out_problem> to what is wrong with the field of a plugin.json, whose
# value has the JSON type <type>, or to an empty text.
function(_aide_check_plugin_descriptor_field field type value out_problem)
  set(problem "")
  if(field MATCHES "^(name|description)\\[")
    if(NOT field MATCHES "^[a-z]+\\[[a-z][a-z][a-z]?([_-][A-Za-z0-9]+)*\\]$")
      set(problem "must have a language such as [de] or [pt_BR]")
    endif()
  elseif(
    NOT
      field
        MATCHES
        "^(id|name|version|vendor|description|group|projectUrl|docsUrl|helpBaseUrl|copyright|license|requiresRestart)$"
  )
    set(problem "is unknown")
  endif()

  if(problem)
    # Its value doesn't matter.
  elseif(field STREQUAL "requiresRestart")
    if(NOT type STREQUAL "BOOLEAN")
      set(problem "must be true or false")
    endif()
  elseif(NOT type STREQUAL "STRING" OR NOT value MATCHES "[^ \t\r\n]")
    set(problem "must be a text")
  elseif(field STREQUAL "id")
    if(NOT value MATCHES "^[a-z0-9_-]+(\\.[a-z0-9_-]+)+$")
      set(
        problem
        "must be at least two segments of a-z, 0-9, _ and -, separated by dots, e.g. com.acme.myplugin, not '${value}'"
      )
    elseif(value MATCHES "^aide\\.")
      set(problem "must not start with 'aide.', which is reserved")
    endif()
  elseif(field STREQUAL "version")
    # aIDE reads the numbers as int, so allow nine digits.
    set(number "[0-9][0-9]?[0-9]?[0-9]?[0-9]?[0-9]?[0-9]?[0-9]?[0-9]?")
    if(NOT value MATCHES "^${number}\\.${number}\\.${number}$")
      set(problem "must be major.minor.patch, not '${value}'")
    endif()
  elseif(field MATCHES "Url$")
    # A host, a port and the rest, without what QUrl refuses in strict mode.
    set(host [=[[^]/?#:@[ "<>\^`{|}]+]=])
    set(rest [=[[/?#][^ "<>\^`{|}]*]=])
    set(port 0)
    if(value MATCHES "^https?://${host}:([0-9]+)")
      set(port "${CMAKE_MATCH_1}")
    endif()
    if(
      NOT value MATCHES "^https?://${host}(:[0-9]+)?(${rest})?$"
      OR port GREATER 65535
      OR value MATCHES "%([^0-9A-Fa-f]|.[^0-9A-Fa-f]|.?$)"
      OR value MATCHES "[\t\r\n]"
    )
      set(problem "must be an http or https URL, not '${value}'")
    elseif(field STREQUAL "helpBaseUrl" AND value MATCHES "[?#]")
      set(
        problem
        "must be an http or https URL without a query or fragment, not '${value}'"
      )
    endif()
  endif()
  set(${out_problem} "${problem}" PARENT_SCOPE)
endfunction()

# Sets <out_configs> to the build configurations of this build, and
# <out_directory> to a directory name that is the one of the configuration being
# built: a generator expression if there are several.
function(_aide_build_configs out_configs out_directory)
  get_property(multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
  if(multi_config)
    set(${out_configs} "${CMAKE_CONFIGURATION_TYPES}" PARENT_SCOPE)
    set(${out_directory} "$<CONFIG>" PARENT_SCOPE)
    return()
  endif()

  set(config "${CMAKE_BUILD_TYPE}")
  if(config STREQUAL "")
    set(config "NoConfig")
  endif()
  set(${out_configs} "${config}" PARENT_SCOPE)
  set(${out_directory} "${config}" PARENT_SCOPE)
endfunction()

# Sets <out_values> to what the aIDE that a plugin links in the build
# configuration <config> was built with, a JSON object of texts. An aIDE package
# without that configuration is linked in another one, as CMake does.
function(_aide_build_values config out_values)
  string(TOUPPER "${config}" config)
  get_property(aide_configs GLOBAL PROPERTY AIDE_BUILD_VALUES_CONFIGS)
  if(NOT aide_configs)
    message(FATAL_ERROR "aIDE's package has no AideBuildValues-<config>.cmake")
  endif()

  list(GET aide_configs 0 linked_config)
  foreach(
    candidate
    IN
    LISTS CMAKE_MAP_IMPORTED_CONFIG_${config}
    ITEMS ${config}
  )
    string(TOUPPER "${candidate}" candidate)
    if(candidate IN_LIST aide_configs)
      set(linked_config "${candidate}")
      break()
    endif()
  endforeach()
  get_property(values GLOBAL PROPERTY AIDE_BUILD_VALUES_${linked_config})
  set(${out_values} "${values}" PARENT_SCOPE)
endfunction()

# Stops if Qt isn't exactly the version aIDE was built with.
function(_aide_check_qt_version target)
  get_property(aide_configs GLOBAL PROPERTY AIDE_BUILD_VALUES_CONFIGS)
  list(GET aide_configs 0 config)
  _aide_build_values("${config}" values)
  string(JSON aide_qt_version GET "${values}" qt)

  # The variable may not be visible in the calling directory.
  find_package(Qt6 QUIET REQUIRED COMPONENTS Core)
  if(NOT Qt6_VERSION STREQUAL aide_qt_version)
    message(
      FATAL_ERROR
      "aide_add_plugin(${target}): aIDE was built with Qt ${aide_qt_version}, "
      "but this is Qt ${Qt6_VERSION} in ${Qt6_DIR}. aIDE only loads plugins "
      "built with exactly its own Qt version."
    )
  endif()
endfunction()

# Sets <out_keys> to the names in the JSON object <json>.
function(_aide_json_keys json out_keys)
  string(JSON count LENGTH "${json}")
  set(keys "")
  if(count GREATER 0)
    math(EXPR last "${count} - 1")
    foreach(index RANGE ${last})
      string(JSON key MEMBER "${json}" ${index})
      list(APPEND keys "${key}")
    endforeach()
  endif()
  set(${out_keys} "${keys}" PARENT_SCOPE)
endfunction()

# Sets <out_code> to C++ code that compiles only with the build values <values>.
function(_aide_build_value_checks values out_code)
  set(
    code
    "#include <QtGlobal>
#include <fmt/format.h>
#include <spdlog/version.h>

#include \"${CMAKE_CURRENT_FUNCTION_LIST_DIR}/buildsettings.hpp\"

// NOLINTBEGIN(*-magic-numbers)
"
  )
  _aide_json_keys("${values}" names)
  foreach(name IN LISTS names)
    string(JSON value GET "${values}" "${name}")
    if(name MATCHES "^(aide|aideRevision|compiler)$")
      # The version is the one of the linked package; the others may differ.
      continue()
    elseif(name MATCHES "^(qt|spdlog|fmt)$")
      if(NOT value MATCHES "^([0-9]+)\\.([0-9]+)\\.([0-9]+)")
        message(FATAL_ERROR "No version number of ${name}: '${value}'")
      endif()
      set(major ${CMAKE_MATCH_1})
      set(minor ${CMAKE_MATCH_2})
      set(patch ${CMAKE_MATCH_3})
      math(EXPR number "${major} * 10000 + ${minor} * 100 + ${patch}")
      if(name STREQUAL "qt")
        set(
          condition
          "QT_VERSION == QT_VERSION_CHECK(${major}, ${minor}, ${patch})"
        )
      elseif(name STREQUAL "spdlog")
        set(condition "SPDLOG_VERSION == ${number}")
      else()
        set(condition "FMT_VERSION == ${number}")
      endif()
    else()
      set(condition "aide::build_settings::contain(\"|${name}=${value}|\")")
    endif()
    string(
      APPEND code
      "static_assert(${condition},
              \"aIDE was built with ${name} ${value}\");
"
    )
  endforeach()
  string(APPEND code "// NOLINTEND(*-magic-numbers)\n")
  set(${out_code} "${code}" PARENT_SCOPE)
endfunction()
