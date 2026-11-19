# Host tests of the port's own code; they need no game data and build on any host.
add_executable(tww_audio_wave_tests audio_wave_tests.cpp "${CMAKE_SOURCE_DIR}/src/platform/audio_wave.cpp")
target_include_directories(tww_audio_wave_tests PRIVATE "${CMAKE_SOURCE_DIR}/src")
add_test(NAME tww_audio_wave COMMAND tww_audio_wave_tests)
set_tests_properties(tww_audio_wave PROPERTIES TIMEOUT 30)
