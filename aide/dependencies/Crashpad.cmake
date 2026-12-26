# Sentry's fork of Crashpad for the crash handler build component. The
# repository's conan_provider.cmake builds the local Conan recipe in
# conan/recipes/sentry-crashpad. Other builds provide their own crashpad package,
# built with CRASHPAD_ENABLE_STACKTRACE.
find_package(crashpad REQUIRED GLOBAL)

# Crashpad's handler is a program of its own, which must lie next to the
# application. A Conan CMakeDeps package has no target for it, only the package
# folder in variables named after the Conan package. The handler's build
# configuration doesn't matter to the application.
set(_aide_crashpad_bin_dirs "${crashpad_DIR}/../../../bin")
foreach(_config IN ITEMS RELEASE RELWITHDEBINFO MINSIZEREL DEBUG)
  if(sentry-crashpad_PACKAGE_FOLDER_${_config})
    list(
      APPEND _aide_crashpad_bin_dirs
      "${sentry-crashpad_PACKAGE_FOLDER_${_config}}/bin"
    )
  endif()
endforeach()
# Not cached: the Conan package's folder changes with its recipe.
find_program(
  _aide_crashpad_handler
  crashpad_handler
  PATHS ${_aide_crashpad_bin_dirs}
  NO_DEFAULT_PATH
  NO_CACHE
  REQUIRED
)
unset(_aide_crashpad_bin_dirs)

# Lets the tests run the handler from the build tree.
if(CMAKE_RUNTIME_OUTPUT_DIRECTORY)
  add_custom_target(
    aide_crashpad_handler
    COMMAND
      ${CMAKE_COMMAND} -E make_directory "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}"
    COMMAND
      ${CMAKE_COMMAND} -E copy_if_different "${_aide_crashpad_handler}"
      "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}"
    COMMENT "Copying Crashpad's handler to the runtime output directory"
    VERBATIM
  )
endif()
