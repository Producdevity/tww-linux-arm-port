# Host tests of the port's own code; they need no game data and build on any host.
add_executable(tww_gx_arrays_tests gx_arrays_tests.cpp "${CMAKE_SOURCE_DIR}/src/graphics/gx_arrays.cpp")
target_include_directories(tww_gx_arrays_tests BEFORE PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/fakes")
add_test(NAME tww_gx_arrays COMMAND tww_gx_arrays_tests)
set_tests_properties(tww_gx_arrays PROPERTIES TIMEOUT 30)
