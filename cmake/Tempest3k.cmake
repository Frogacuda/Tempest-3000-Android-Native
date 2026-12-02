# The reconstructed game is ordinary native C++ and uses the collection's GPU
# renderer. The disc supplies original data; no Nuance DLL or BIOS is loaded.
set(T3K_SOURCES src/t3k_main.cpp
  src/t3k_runtime/native_frame_integration.cpp src/t3k_runtime/native_frame_platform.cpp
  src/t3k_runtime/native_renderer_bridge.cpp src/t3k_runtime/disc_image.cpp
  src/t3k_runtime/stb_vorbis.c
  src/t3k_native.cpp src/t3k_scores.cpp src/t3k_menu.cpp
  src/volume.cpp src/runlog.cpp src/settings.cpp src/menu.cpp src/pixfont.cpp
  src/controls.cpp src/pads.cpp src/crt_menu.cpp)
if(ANDROID)
  add_library(t3k SHARED ${T3K_SOURCES} src/android/no_crt.cpp src/android/android_main.cpp)
  set_target_properties(t3k PROPERTIES OUTPUT_NAME main)
  target_link_libraries(t3k PRIVATE SDL3::SDL3-shared)
else()
  add_executable(t3k WIN32 ${T3K_SOURCES} src/crt.cpp)
  if(WIN32)
    target_sources(t3k PRIVATE res/t2k.rc)
  endif()
  target_link_libraries(t3k PRIVATE SDL3::SDL3-static)
endif()
target_compile_definitions(t3k PRIVATE _CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES)
if(WIN32)
  target_link_libraries(t3k PRIVATE winmm)
endif()

include(CTest)
if(BUILD_TESTING)
  add_executable(t3k_presentation_test tests/t3k_presentation.cpp)
  add_test(NAME t3k_presentation COMMAND t3k_presentation_test)
  add_executable(t3k_touch_test tests/t3k_touch.cpp)
  target_include_directories(t3k_touch_test PRIVATE src)
  target_link_libraries(t3k_touch_test PRIVATE SDL3::SDL3)
  add_test(NAME t3k_touch COMMAND t3k_touch_test)
  add_executable(t3k_checkpoint_test tests/t3k_checkpoint.cpp)
  target_include_directories(t3k_checkpoint_test PRIVATE src)
  target_compile_definitions(t3k_checkpoint_test PRIVATE _CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES)
  target_link_libraries(t3k_checkpoint_test PRIVATE SDL3-static)
  add_test(NAME t3k_checkpoint COMMAND t3k_checkpoint_test)
endif()

option(TEMPEST_T3K_REFERENCE_TESTS "Build external original-reference replay tools (no game data included)" OFF)
if(ANDROID OR TEMPEST_T3K_REFERENCE_TESTS)
  include(cmake/TempestVorbis.cmake)
  add_library(t3k_asset_import STATIC src/android/asset_import.cpp)
  set_target_properties(t3k_asset_import PROPERTIES POSITION_INDEPENDENT_CODE ON)
  target_link_libraries(t3k_asset_import PUBLIC t3k_vorbis SDL3::SDL3)
  set(T3K_WIDGETS "${CMAKE_SOURCE_DIR}/third_party/openminotaur_widgets")
  add_library(t3k_mobile_ui STATIC src/android/widget_sdl.cpp src/android/mobile_ui.cpp
    "${T3K_WIDGETS}/value.cpp" "${T3K_WIDGETS}/widget_runtime.cpp"
    "${T3K_WIDGETS}/widgetml_layout.cpp" "${T3K_WIDGETS}/vector/vector_font.cpp")
  set_target_properties(t3k_mobile_ui PROPERTIES POSITION_INDEPENDENT_CODE ON)
  target_link_libraries(t3k_mobile_ui PUBLIC SDL3::SDL3)
  if(ANDROID)
    target_link_libraries(t3k PRIVATE t3k_mobile_ui t3k_asset_import)
  else()
    add_executable(t3k_mobile_ui_test tests/t3k_mobile_ui.cpp src/settings.cpp)
    target_link_libraries(t3k_mobile_ui_test PRIVATE t3k_mobile_ui)
    add_executable(t3k_mobile_profile_test tests/t3k_mobile_profile.cpp src/settings.cpp)
    target_link_libraries(t3k_mobile_profile_test PRIVATE SDL3::SDL3)
    if(BUILD_TESTING)
      add_test(NAME t3k_mobile_profile COMMAND t3k_mobile_profile_test "${CMAKE_CURRENT_BINARY_DIR}/mobile-profile-test")
    endif()
    add_executable(t3k_mobile_lifecycle_test tests/t3k_mobile_lifecycle.cpp src/t3k_native.cpp
      src/t3k_runtime/native_renderer_bridge.cpp src/settings.cpp)
    target_link_libraries(t3k_mobile_lifecycle_test PRIVATE t3k_mobile_ui)
    add_executable(t3k_asset_import_test tests/t3k_asset_import.cpp
      src/t3k_runtime/native_frame_platform.cpp src/t3k_runtime/stb_vorbis.c
      src/t3k_runtime/disc_image.cpp)
    target_link_libraries(t3k_asset_import_test PRIVATE t3k_asset_import)
    target_compile_definitions(t3k_asset_import_test PRIVATE _CRT_SECURE_NO_WARNINGS)
  endif()
endif()
if(TEMPEST_T3K_REFERENCE_TESTS)
  add_executable(t3k_idle_benchmark tests/native_idle_benchmark.cpp src/settings.cpp
    src/t3k_runtime/native_renderer_bridge.cpp src/t3k_runtime/native_frame_integration.cpp
    src/t3k_runtime/native_frame_platform.cpp src/t3k_runtime/disc_image.cpp
    src/t3k_runtime/stb_vorbis.c src/t3k_native.cpp)
  target_include_directories(t3k_idle_benchmark PRIVATE src/t3k_runtime)
  target_compile_definitions(t3k_idle_benchmark PRIVATE _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS)
  target_link_libraries(t3k_idle_benchmark PRIVATE SDL3::SDL3-static)
  add_executable(t3k_renderer_replay tests/native_renderer_replay.cpp src/t3k_runtime/native_renderer_bridge.cpp src/t3k_native.cpp)
  target_include_directories(t3k_renderer_replay PRIVATE src/t3k_runtime)
  target_compile_definitions(t3k_renderer_replay PRIVATE _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS)
  target_link_libraries(t3k_renderer_replay PRIVATE SDL3::SDL3-static)
  foreach(kind jump whole_frame)
    add_executable(t3k_${kind}_replay tests/native_${kind}_replay.cpp
      src/t3k_runtime/native_renderer_bridge.cpp src/t3k_runtime/native_frame_integration.cpp
      src/t3k_runtime/native_frame_platform.cpp src/t3k_runtime/disc_image.cpp
      src/t3k_runtime/stb_vorbis.c src/t3k_native.cpp)
    target_include_directories(t3k_${kind}_replay PRIVATE src/t3k_runtime)
    target_compile_definitions(t3k_${kind}_replay PRIVATE _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS)
    target_link_libraries(t3k_${kind}_replay PRIVATE SDL3::SDL3-static)
  endforeach()
endif()

if(BUILD_TESTING)
  add_executable(t3k_controls_test tests/t3k_controls.cpp src/t3k_menu.cpp src/settings.cpp
    src/menu.cpp src/controls.cpp src/pads.cpp src/pixfont.cpp src/crt.cpp src/crt_menu.cpp)
  target_include_directories(t3k_controls_test PRIVATE src)
  target_compile_definitions(t3k_controls_test PRIVATE _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS)
  target_link_libraries(t3k_controls_test PRIVATE SDL3::SDL3-static)
  add_test(NAME t3k_controls COMMAND t3k_controls_test)
endif()

# The legacy cache name is retained for existing build configurations.
# Normal builds now ship the validated scene profile and framerate selector.
option(TEMPEST_T3K_TIMING_RESEARCH "Native scene timing and framerate selection (no interpolation)" ON)
if(TEMPEST_T3K_TIMING_RESEARCH)
  target_compile_definitions(t3k PRIVATE TEMPEST_T3K_TIMING_RESEARCH=1)
endif()

if(TEMPEST_T3K_REFERENCE_TESTS)
  add_executable(t3k_timing_render_test tests/t3k_timing_render.cpp
    src/t3k_runtime/native_renderer_bridge.cpp src/t3k_native.cpp)
  target_include_directories(t3k_timing_render_test PRIVATE src/t3k_runtime)
  target_compile_definitions(t3k_timing_render_test PRIVATE _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS)
  target_link_libraries(t3k_timing_render_test PRIVATE SDL3::SDL3-static)
endif()

if(BUILD_TESTING)
  add_executable(t3k_fractional_motion_test tests/t3k_fractional_motion.cpp)
  target_include_directories(t3k_fractional_motion_test PRIVATE src)
  add_test(NAME t3k_fractional_motion COMMAND t3k_fractional_motion_test)
  add_executable(t3k_cycle_contracts_test tests/t3k_cycle_contracts.cpp)
  target_include_directories(t3k_cycle_contracts_test PRIVATE src)
  target_compile_definitions(t3k_cycle_contracts_test PRIVATE _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS)
  target_link_libraries(t3k_cycle_contracts_test PRIVATE SDL3::SDL3-static)
  add_test(NAME t3k_cycle_contracts COMMAND t3k_cycle_contracts_test)
endif()
