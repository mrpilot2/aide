# Qt-Advanced-Docking-System (ADS) for the Tool Windows build component.
# The repository's conan_provider.cmake prefers an installed
# qtadvanceddocking-qt6 package; without one it builds the local Conan recipe
# in conan/recipes/qt-advanced-docking-system against the system Qt. Other
# builds provide their own qtadvanceddocking-qt6 package.
find_package(qtadvanceddocking-qt6 REQUIRED GLOBAL)

# ADS is LGPL-2.1: link it dynamically so end users can swap the library
# (ADR 0003). Consumers who accept the LGPL relinking obligations may opt out.
option(
  AIDE_ALLOW_STATIC_ADS
  "Allow linking against a static Qt-Advanced-Docking-System build"
  OFF
)

# A Conan CMakeDeps target is an INTERFACE wrapper, so its TYPE does not tell
# static from shared. Both Conan and ADS's own CMake export put ADS_STATIC
# into the usage requirements of a static ADS.
get_target_property(
  _aide_ads_definitions
  ads::qtadvanceddocking-qt6
  INTERFACE_COMPILE_DEFINITIONS
)
get_target_property(_aide_ads_type ads::qtadvanceddocking-qt6 TYPE)
if(
  (
    "${_aide_ads_definitions}" MATCHES "ADS_STATIC"
    OR _aide_ads_type STREQUAL "STATIC_LIBRARY"
  )
  AND NOT AIDE_ALLOW_STATIC_ADS
)
  message(
    FATAL_ERROR
    "Qt-Advanced-Docking-System is a static library. aIDE requires a shared "
    "ADS build to comply with the ADS LGPL-2.1 license. Set "
    "AIDE_ALLOW_STATIC_ADS=ON to override (you then take on the LGPL "
    "relinking obligations)."
  )
endif()
unset(_aide_ads_definitions)
unset(_aide_ads_type)
