# The console underneath the game. Starlet's SDK modules provide the OS, disc, controllers, ARAM,
# audio interface, memory card, THP decoding and the GX hardware layer; this port binds them
# (src/platform, src/graphics).
find_package(Threads REQUIRED)
file(GLOB tww_platform_sources CONFIGURE_DEPENDS
  "${CMAKE_SOURCE_DIR}/src/platform/*.cpp" "${CMAKE_SOURCE_DIR}/src/platform/*.c"
  "${CMAKE_SOURCE_DIR}/src/graphics/*.cpp" "${CMAKE_SOURCE_DIR}/src/graphics/*.c")
add_library(tww_platform STATIC ${tww_platform_sources})
target_include_directories(tww_platform PUBLIC "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(tww_platform PUBLIC tww_headers starlet::os starlet::dvd starlet::pad starlet::ar
  starlet::card_sdk starlet::thp_sdk starlet::gx_fifo starlet::disc starlet::gx starlet::ai starlet::dsp
  starlet::dsp_recording Threads::Threads ${CMAKE_DL_LIBS})
target_compile_options(tww_platform PRIVATE -ffunction-sections -fdata-sections -ffp-contract=off -fno-pie -fno-strict-aliasing -w)
