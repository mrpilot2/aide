# The crash handler build component (ADR 0008): the part inside the application,
# which starts Crashpad's handler, and the Crash Reporter, a program of its own
# that Crashpad's handler starts after a Crash.
set(application AideQt${QT_VERSION_MAJOR}Application)

target_sources(${application} PRIVATE crashhandler.cpp debugger.hpp)
if(WIN32)
  target_sources(${application} PRIVATE debugger_win.cpp)
  # Crashpad's headers include windows.h, whose min and max macros break them.
  target_compile_definitions(${application} PRIVATE NOMINMAX)
elseif(APPLE)
  target_sources(${application} PRIVATE debugger_mac.cpp)
else()
  target_sources(${application} PRIVATE debugger_lin.cpp)
endif()
target_link_libraries(${application} PRIVATE crashpad::client)
target_compile_definitions(
  ${application}
  PRIVATE
    AIDE_HAS_CRASH_HANDLER
    $<$<BOOL:${AIDE_SANITIZER_BUILD}>:AIDE_SANITIZER_BUILD>
)

# Apart from the Crash Reporter so that the unit tests can link it. Not part of
# the installed aIDE.
add_library(AideCrashFile STATIC reporter/crashfile.cpp)
target_include_directories(
  AideCrashFile
  PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/reporter
)
target_link_libraries(
  AideCrashFile
  PUBLIC Qt::Core
  PRIVATE
    $<TARGET_NAME_IF_EXISTS:aide_coverage>
    $<TARGET_NAME_IF_EXISTS:aide_options>
    $<TARGET_NAME_IF_EXISTS:aide_warnings>
)

add_executable(aide_crash_reporter reporter/main.cpp)
target_link_libraries(
  aide_crash_reporter
  PRIVATE
    AideCrashFile
    $<TARGET_NAME_IF_EXISTS:aide_coverage>
    $<TARGET_NAME_IF_EXISTS:aide_options>
    $<TARGET_NAME_IF_EXISTS:aide_warnings>
)
if(APPLE)
  add_custom_command(
    TARGET aide_crash_reporter
    POST_BUILD
    COMMAND
      ${CMAKE_INSTALL_NAME_TOOL} -add_rpath "${Qt6_DIR}/../../"
      $<TARGET_FILE:aide_crash_reporter>
  )
endif()
