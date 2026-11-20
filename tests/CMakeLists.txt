# Host tests of the port's own code; they need no game data and build on any host.
add_executable(tww_audio_wave_tests audio_wave_tests.cpp "${CMAKE_SOURCE_DIR}/src/platform/audio_wave.cpp")
target_include_directories(tww_audio_wave_tests PRIVATE "${CMAKE_SOURCE_DIR}/src")
add_test(NAME tww_audio_wave COMMAND tww_audio_wave_tests)
set_tests_properties(tww_audio_wave PROPERTIES TIMEOUT 30)

add_executable(tww_gx_arrays_tests gx_arrays_tests.cpp "${CMAKE_SOURCE_DIR}/src/graphics/gx_arrays.cpp")
target_include_directories(tww_gx_arrays_tests BEFORE PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/fakes")
add_test(NAME tww_gx_arrays COMMAND tww_gx_arrays_tests)
set_tests_properties(tww_gx_arrays PROPERTIES TIMEOUT 30)

add_executable(tww_button_prompts_tests button_prompts_tests.cpp "${CMAKE_SOURCE_DIR}/src/game/button_prompts.cpp"
  "${CMAKE_SOURCE_DIR}/src/game/player_options.cpp")
target_include_directories(tww_button_prompts_tests BEFORE PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/fakes"
  "${CMAKE_SOURCE_DIR}/src" "${CMAKE_SOURCE_DIR}/src/compat/include" "${CMAKE_BINARY_DIR}/generated")
add_dependencies(tww_button_prompts_tests tww_prompt_icons)
add_test(NAME tww_button_prompts COMMAND tww_button_prompts_tests)
set_tests_properties(tww_button_prompts PROPERTIES TIMEOUT 30)
