cmake_minimum_required(VERSION 3.24)
project(WindWakerLinuxArm VERSION 0.1.2 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
add_compile_options("-fmacro-prefix-map=${CMAKE_SOURCE_DIR}/=")
include(CTest)
find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)

# The generated game tree: SwitchWaker's game/ with patches/tww applied, and the asset headers.
# TWW_GAME_DIR overrides it with a working tree during patch development.
set(TWW_GAME_DIR "" CACHE PATH "Use this prepared tree (game/, assets/) instead of preparing the pinned one")
if(TWW_GAME_DIR)
  set(TWW_PREPARED "${TWW_GAME_DIR}")
else()
  set(TWW_PREPARED "${CMAKE_BINARY_DIR}/tww")
  execute_process(
    COMMAND "${Python3_EXECUTABLE}" -I "${CMAKE_SOURCE_DIR}/tools/prepare_tww.py" --output "${TWW_PREPARED}"
    RESULT_VARIABLE prepare_result)
  if(NOT prepare_result EQUAL 0)
    message(FATAL_ERROR "Could not prepare the game tree (PyYAML is needed: pip install pyyaml)")
  endif()
  file(GLOB tww_patches CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/patches/tww/*.patch")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/tools/prepare_tww.py" "${CMAKE_SOURCE_DIR}/patches/tww/series" ${tww_patches})
endif()
set(TWW_GAME "${TWW_PREPARED}/game")
set(TWW_ASSETS "${TWW_PREPARED}/assets")
# SwitchWaker (MIT): the native build's configuration header, MSL header shims and the
# declarations of the hooks its game tree calls.
set(TWW_SWITCHWAKER "${CMAKE_SOURCE_DIR}/third_party/switchwaker/native")

foreach(module Profile Starlet Game Platform Setup Application)
  include("${CMAKE_SOURCE_DIR}/cmake/${module}.cmake")
endforeach()

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
