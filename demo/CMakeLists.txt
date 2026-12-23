cmake_minimum_required(VERSION 3.26)

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_LIST_DIR}/../cmake)

include(StandardProjectSettings)

project(aide_demo LANGUAGES CXX VERSION 0.1.0)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

find_package(Qt6LinguistTools)

# In standalone mode we need to find our library
if(NOT TARGET Aide::AideApplication)
  find_package(AideQt6 CONFIG REQUIRED)
endif()

add_subdirectory(src)

if(TARGET aide_catch_main)
  add_subdirectory(tests)
endif()
