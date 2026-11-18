# The game executable needs the target's SDL2 and OpenGL ES 3.1 (Linux only).
if(NOT TWW_GLES OR APPLE)
  return()
endif()
find_path(TWW_SDL_INCLUDE_DIR SDL.h PATH_SUFFIXES SDL2 REQUIRED)
find_library(TWW_SDL_LIBRARY SDL2 REQUIRED)
add_custom_target(tww_version_source
  COMMAND "${CMAKE_COMMAND}" "-DSOURCE_DIR=${CMAKE_SOURCE_DIR}" "-DVERSION=${PROJECT_VERSION}"
    "-DOUTPUT=${CMAKE_BINARY_DIR}/tww_version.cpp" -P "${CMAKE_CURRENT_LIST_DIR}/WriteVersion.cmake"
  BYPRODUCTS "${CMAKE_BINARY_DIR}/tww_version.cpp")
add_library(tww_host_app STATIC src/application/host_app.cpp)
target_include_directories(tww_host_app PRIVATE "${TWW_SDL_INCLUDE_DIR}" "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(tww_host_app PUBLIC tww_platform starlet::gx_gles starlet::gx_fifo starlet::ai
  starlet::card_sdk starlet::dvd starlet::pad starlet::host "${TWW_SDL_LIBRARY}" ${CMAKE_DL_LIBS})
add_executable(windwaker src/application/main.cpp "${CMAKE_BINARY_DIR}/tww_version.cpp")
add_dependencies(windwaker tww_version_source)
target_include_directories(windwaker PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(windwaker PRIVATE tww_host_app tww_platform tww_game starlet::gx_gles
  "${TWW_SDL_LIBRARY}" ${CMAKE_DL_LIBS})
# The image links above the game's memory at 0x80000000 (src/platform/memory.cpp), so its physical
# addresses take no part of the GX's window. Fatal-signal reports name the build ID.
target_link_options(windwaker PRIVATE -no-pie -Wl,--image-base=0x90000000 -Wl,--build-id=sha1 -Wl,--gc-sections
  -Wl,--error-limit=0)
set_target_properties(windwaker PROPERTIES POSITION_INDEPENDENT_CODE OFF)
