# The game: the decompilation's game, JSystem, JAudio and the SDK's GX, GD, GF and MTX, compiled
# natively. The other SDK libraries, MSL and the runtime come from Starlet, the host C library and
# src/platform.
function(tww_glob out)
  cmake_parse_arguments(G "" "" "DIRS;RECURSE" ${ARGN})
  set(all)
  foreach(dir IN LISTS G_DIRS)
    file(GLOB found CONFIGURE_DEPENDS "${TWW_GAME}/src/${dir}/*.cpp" "${TWW_GAME}/src/${dir}/*.c")
    list(APPEND all ${found})
  endforeach()
  foreach(dir IN LISTS G_RECURSE)
    file(GLOB_RECURSE found CONFIGURE_DEPENDS "${TWW_GAME}/src/${dir}/*.cpp" "${TWW_GAME}/src/${dir}/*.c")
    list(APPEND all ${found})
  endforeach()
  list(SORT all)
  set(${out} ${all} PARENT_SCOPE)
endfunction()

tww_glob(tww_game_sources
  RECURSE SSystem JSystem/JStudio
  DIRS JSystem/JKernel JSystem/JSupport JSystem/JUtility JSystem/JMath JSystem/JGadget JSystem/JFramework
       JSystem/JRenderer JSystem/J3DGraphBase JSystem/J3DGraphAnimator JSystem/J3DGraphLoader JSystem/J3DU
       JSystem/J2DGraph JSystem/JParticle JSystem/JStage JSystem/JMessage JSystem/JAudio JAZelAudio
       f_pc f_op f_ap c m_Do d d/actor)
list(APPEND tww_game_sources "${TWW_GAME}/src/DynamicLink.cpp")
# JAudio's DSP driver is C++ (its symbols carry C++ mangling) in .c files.
set(tww_jaudio_driver ${tww_game_sources})
list(FILTER tww_jaudio_driver INCLUDE REGEX "/JSystem/JAudio/(dspproc|dsptask|osdsp|osdsp_task)\\.c$")
set_source_files_properties(${tww_jaudio_driver} PROPERTIES LANGUAGE CXX)

# The SDK's GX: register encoding over Starlet's write-gather pipe. GXFifo.c and GXPerf.c program
# the hardware FIFO and counters; starlet::gx_fifo and src/graphics replace them and GXMisc.c's
# hardware half.
tww_glob(tww_sdk_sources DIRS dolphin/gx dolphin/gd dolphin/gf dolphin/mtx)
list(FILTER tww_sdk_sources EXCLUDE REGEX "/(GXFifo|GXMisc|GXPerf)\\.c$")
# The SDK's heap allocator, which JKRHeap reserves its table from.
list(APPEND tww_sdk_sources "${TWW_GAME}/src/dolphin/os/OSAlloc.c")

add_library(tww_headers INTERFACE)
target_include_directories(tww_headers BEFORE INTERFACE
  "${CMAKE_SOURCE_DIR}/src/compat/include"
  "${TWW_SWITCHWAKER}/include"
  "${TWW_GAME}/include"
  "${TWW_ASSETS}/include"
  "${TWW_ASSETS}"
  "${TWW_GAME}/src"
  "${TWW_SWITCHWAKER}/include/pc/msl"
  "${TWW_STARLET_DIR}/include")
target_compile_definitions(tww_headers INTERFACE TARGET_PC=1 VERSION=2 COS_GAME_ID_STR="GZLE01" NDEBUG=1)
target_compile_options(tww_headers INTERFACE
  "SHELL:-include ${TWW_SWITCHWAKER}/include/pc/cos_pc_config.h"
  "SHELL:-include ${CMAKE_SOURCE_DIR}/src/compat/include/tww_compat.h"
  "$<$<COMPILE_LANGUAGE:CXX>:-Wno-register>")

add_library(tww_game STATIC ${tww_game_sources} ${tww_sdk_sources})
target_link_libraries(tww_game PUBLIC tww_headers)
# Decompiled code is written for MWCC: its warnings are not actionable here. It reinterprets memory
# through casts, relies on wrapping signed arithmetic, and the Gekko never fuses a multiply-add the
# compiler did not write.
target_compile_options(tww_game PRIVATE
  -w -fno-strict-aliasing -fwrapv -fno-omit-frame-pointer -ffp-contract=off -fsigned-char
  -fno-stack-protector -fno-pie -ffunction-sections -fdata-sections -ftrivial-auto-var-init=zero
  -ferror-limit=0 -Wno-c++11-narrowing
  "$<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions;-fno-rtti;-fcheck-new;-fno-threadsafe-statics;-fno-lifetime-dse>"
  "$<$<COMPILE_LANGUAGE:C>:-std=gnu11;-fcommon>")

# The hooks SwitchWaker's game tree calls: its game logic moved out of game/ (SwitchWaker, MIT) and
# this port's own (src/game).
set(tww_switchwaker_hooks pc_j3d_hooks pc_j3d_transform pc_jkr_hooks pc_c_bg_s pc_meter_hooks
  pc_audio_hooks)
list(TRANSFORM tww_switchwaker_hooks PREPEND "${TWW_SWITCHWAKER}/src/pc/game_hooks/")
list(TRANSFORM tww_switchwaker_hooks APPEND ".cpp")
file(GLOB tww_port_hooks CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/game/*.cpp")
target_include_directories(tww_game PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_link_libraries(tww_game PUBLIC starlet::os)
target_sources(tww_game PRIVATE ${tww_switchwaker_hooks} ${tww_port_hooks}
  "${TWW_SWITCHWAKER}/src/helpers/offset_ptr.cpp" "${CMAKE_SOURCE_DIR}/src/compat/sdk_layout_game.cpp")

# The button prompt icons src/game/button_prompts.cpp draws: Kenney's PNGs (CC0) as GX textures.
set(tww_prompt_dir "${CMAKE_SOURCE_DIR}/third_party/kenney-input-prompts")
file(GLOB tww_prompt_pngs CONFIGURE_DEPENDS "${tww_prompt_dir}/*.png")
set(tww_prompt_icons "${CMAKE_BINARY_DIR}/generated/prompt_icons.inc")
add_custom_command(OUTPUT "${tww_prompt_icons}"
  COMMAND "${Python3_EXECUTABLE}" -I "${CMAKE_SOURCE_DIR}/tools/make_prompt_icons.py"
    --icons "${tww_prompt_dir}" --output "${tww_prompt_icons}"
  DEPENDS "${CMAKE_SOURCE_DIR}/tools/make_prompt_icons.py" ${tww_prompt_pngs}
  COMMENT "Converting the button prompt icons" VERBATIM)
add_custom_target(tww_prompt_icons DEPENDS "${tww_prompt_icons}")
add_dependencies(tww_game tww_prompt_icons)
target_include_directories(tww_game PRIVATE "${CMAKE_BINARY_DIR}/generated")
