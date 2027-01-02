if(BUILD_TESTING)
    # The runtime has it in a full build.
    if(NOT TARGET miniz)
        add_subdirectory("${N64MR}/thirdparty/miniz" "${CMAKE_CURRENT_BINARY_DIR}/miniz")
    endif()
    add_executable(wdc_launch_options_tests tests/test_launch_options.cpp src/launch_options.cpp)
    target_include_directories(wdc_launch_options_tests PRIVATE src)
    add_test(NAME wdc_launch_options COMMAND wdc_launch_options_tests)

    add_executable(wdc_rom_path_tests tests/test_rom_path.cpp)
    target_include_directories(wdc_rom_path_tests PRIVATE src)
    add_test(NAME wdc_rom_path COMMAND wdc_rom_path_tests)

    set(palette_pin "${CMAKE_CURRENT_BINARY_DIR}/rt64-palette-pin.txt")
    set(palette_header "${CMAKE_CURRENT_BINARY_DIR}/pinned_tmem_hasher.h")
    set(palette_script "${CMAKE_CURRENT_LIST_DIR}/PinnedPaletteHeader.cmake")
    add_custom_target(wdc_palette_pin
        COMMAND "${CMAKE_COMMAND}" "-DROOT=${CMAKE_SOURCE_DIR}" "-DSTAMP=${palette_pin}" -P "${palette_script}"
        BYPRODUCTS "${palette_pin}" VERBATIM)
    add_custom_command(OUTPUT "${palette_header}"
        COMMAND "${CMAKE_COMMAND}" "-DROOT=${CMAKE_SOURCE_DIR}" "-DSTAMP=${palette_pin}"
            "-DHEADER=${palette_header}" -P "${palette_script}"
        DEPENDS wdc_palette_pin "${palette_pin}" "${palette_script}" VERBATIM)
    add_executable(wdc_palette_hash_tests tests/test_palette_hash.cpp "${palette_header}")
    target_include_directories(wdc_palette_hash_tests PRIVATE "${CMAKE_CURRENT_BINARY_DIR}"
        lib/rt64/src lib/rt64/src/contrib)
    add_test(NAME wdc_palette_hash COMMAND wdc_palette_hash_tests)
    add_executable(wdc_tmem_load_tests tests/test_tmem_load.cpp)
    target_include_directories(wdc_tmem_load_tests PRIVATE lib/rt64/src lib/rt64/src/contrib)
    add_test(NAME wdc_tmem_load COMMAND wdc_tmem_load_tests)

    add_executable(wdc_race_clock_tests tests/test_race_clock.cpp)
    target_include_directories(wdc_race_clock_tests PRIVATE src)
    add_test(NAME wdc_race_clock COMMAND wdc_race_clock_tests)
    add_executable(wdc_picture_readback_tests tests/test_picture_readback.cpp)
    target_include_directories(wdc_picture_readback_tests PRIVATE src)
    add_test(NAME wdc_picture_readback COMMAND wdc_picture_readback_tests)
    # Online races without a game: docs/reference/netplay.md.
    add_executable(wdc_netplay_tests tests/test_netplay.cpp src/netplay_protocol.cpp src/netplay_rollback.cpp src/netplay_session.cpp src/netplay_socket.cpp)
    target_include_directories(wdc_netplay_tests PRIVATE src)
    if(WIN32)
        target_link_libraries(wdc_netplay_tests PRIVATE ws2_32)
    endif()
    foreach(CASE addresses lobby departures fuzz presses races)
        add_test(NAME wdc_netplay_${CASE} COMMAND wdc_netplay_tests ${CASE})
    endforeach()
    add_executable(wdc_netplay_service_tests tests/test_netplay_service.cpp src/netplay.cpp src/netplay_protocol.cpp src/netplay_session.cpp src/netplay_rollback.cpp src/netplay_socket.cpp)
    target_include_directories(wdc_netplay_service_tests PRIVATE src "${N64MR}/thirdparty" "${N64MR}/N64Recomp/include")
    target_compile_definitions(wdc_netplay_service_tests PRIVATE NOMINMAX WDC_VERSION="test")
    target_link_libraries(wdc_netplay_service_tests PRIVATE Threads::Threads)
    if(WIN32)
        target_link_libraries(wdc_netplay_service_tests PRIVATE ws2_32)
    endif()
    add_test(NAME wdc_netplay_service COMMAND wdc_netplay_service_tests)

    add_executable(wdc_race_motion_tests tests/test_race_motion.cpp src/race_motion.cpp)
    target_include_directories(wdc_race_motion_tests PRIVATE src "${N64MR}/N64Recomp/include")
    target_compile_options(wdc_race_motion_tests PRIVATE -fno-strict-aliasing)
    add_test(NAME wdc_race_motion COMMAND wdc_race_motion_tests)
    add_executable(wdc_savestate_tests tests/test_savestate.cpp src/savestate.cpp)
    target_include_directories(wdc_savestate_tests PRIVATE src
        "${N64MR}/N64Recomp/include" "${N64MR}/ultramodern/include")
    target_compile_options(wdc_savestate_tests PRIVATE -fno-strict-aliasing)
    target_link_libraries(wdc_savestate_tests PRIVATE Threads::Threads)
    add_test(NAME wdc_savestate COMMAND wdc_savestate_tests)
    add_test(NAME wdc_savestate_automatic COMMAND wdc_savestate_tests automatic)
    add_test(NAME wdc_savestate_automatic_load COMMAND wdc_savestate_tests load)
    add_test(NAME wdc_savestate_invalid_config COMMAND wdc_savestate_tests invalid)
    add_executable(wdc_photo_mode_tests tests/test_photo_mode.cpp src/photo_mode.cpp src/picture_export.cpp)
    target_include_directories(wdc_photo_mode_tests PRIVATE src)
    target_link_libraries(wdc_photo_mode_tests PRIVATE miniz Threads::Threads)
    add_test(NAME wdc_photo_mode COMMAND wdc_photo_mode_tests)
    add_executable(wdc_replay_director_tests tests/test_replay_director.cpp src/replay_director.cpp)
    target_include_directories(wdc_replay_director_tests PRIVATE src)
    target_link_libraries(wdc_replay_director_tests PRIVATE miniz Threads::Threads)
    add_test(NAME wdc_replay_director COMMAND wdc_replay_director_tests)
    add_executable(wdc_warp_tests tests/test_warp.cpp tests/test_warp_selection_stubs.cpp src/game_warp.cpp src/game_laps.cpp src/ghost_format.cpp)
    target_include_directories(wdc_warp_tests PRIVATE src "${N64MR}/thirdparty" "${N64MR}/N64Recomp/include")
    add_test(NAME wdc_warp COMMAND wdc_warp_tests)
    add_executable(wdc_menu_modern_tests tests/test_menu_modern.cpp src/game_menu_modern.cpp src/race_hub.cpp)
    target_include_directories(wdc_menu_modern_tests PRIVATE src "${N64MR}/thirdparty" "${N64MR}/N64Recomp/include")
    target_link_libraries(wdc_menu_modern_tests PRIVATE miniz Threads::Threads)
    add_test(NAME wdc_menu_modern COMMAND wdc_menu_modern_tests)
    add_executable(wdc_quick_race_laps_tests tests/test_game_laps.cpp tests/test_warp_selection_stubs.cpp src/game_laps.cpp src/game_warp.cpp src/ghost_format.cpp)
    target_include_directories(wdc_quick_race_laps_tests PRIVATE src "${N64MR}/thirdparty" "${N64MR}/N64Recomp/include")
    add_test(NAME wdc_quick_race_laps COMMAND wdc_quick_race_laps_tests)
    add_executable(wdc_grid_tests tests/test_grid.cpp src/game_grid.cpp)
    target_include_directories(wdc_grid_tests PRIVATE src "${N64MR}/N64Recomp/include")
    target_link_libraries(wdc_grid_tests PRIVATE Threads::Threads)
    add_test(NAME wdc_grid COMMAND wdc_grid_tests)
    add_executable(wdc_rumble_tests tests/test_rumble.cpp src/rumble.cpp)
    target_include_directories(wdc_rumble_tests PRIVATE src "${N64MR}/N64Recomp/include")
    target_link_libraries(wdc_rumble_tests PRIVATE Threads::Threads)
    add_test(NAME wdc_rumble COMMAND wdc_rumble_tests)
    add_executable(wdc_haptics_modern_tests tests/test_haptics_modern.cpp src/haptics_modern.cpp)
    target_include_directories(wdc_haptics_modern_tests PRIVATE src)
    target_link_libraries(wdc_haptics_modern_tests PRIVATE Threads::Threads)
    add_test(NAME wdc_haptics_modern COMMAND wdc_haptics_modern_tests)
    add_executable(wdc_wheel_ffb_tests tests/test_wheel_ffb.cpp src/wheel_ffb.cpp)
    target_include_directories(wdc_wheel_ffb_tests PRIVATE src "${N64MR}/thirdparty")
    add_test(NAME wdc_wheel_ffb COMMAND wdc_wheel_ffb_tests)
    add_executable(wdc_driving_tests tests/test_driving.cpp src/game_driving.cpp)
    target_include_directories(wdc_driving_tests PRIVATE src "${N64MR}/N64Recomp/include")
    add_test(NAME wdc_driving COMMAND wdc_driving_tests)
    add_executable(wdc_frame_rates_tests tests/test_frame_rates.cpp src/game_race_frame.cpp src/game_race_sample.cpp
        src/game_replay_controls.cpp src/game_input_recording.cpp src/game_countdown.cpp src/game_race_hud.cpp src/game_framerate.cpp
        src/race_rules.cpp src/game_tuning.cpp src/game_race_config.cpp src/game_camera_modern.cpp src/race_telemetry.cpp src/perf_metrics.cpp
        src/game_driving.cpp src/game_cheats.cpp src/game_cheat_camera.cpp src/replay_director.cpp)
    target_link_libraries(wdc_frame_rates_tests PRIVATE miniz)
    target_include_directories(wdc_frame_rates_tests PRIVATE src "${N64MR}/thirdparty" "${N64MR}/N64Recomp/include")
    target_compile_options(wdc_frame_rates_tests PRIVATE -fno-strict-aliasing)
    add_test(NAME wdc_frame_rates COMMAND wdc_frame_rates_tests)
    add_executable(wdc_cheats_tests tests/test_cheats.cpp src/game_cheats.cpp)
    target_include_directories(wdc_cheats_tests PRIVATE src "${N64MR}/N64Recomp/include")
    add_test(NAME wdc_cheats COMMAND wdc_cheats_tests)
    add_executable(wdc_cheat_camera_tests tests/test_cheat_camera.cpp src/game_cheat_camera.cpp src/game_cheats.cpp)
    target_include_directories(wdc_cheat_camera_tests PRIVATE src "${N64MR}/N64Recomp/include")
    add_test(NAME wdc_cheat_camera COMMAND wdc_cheat_camera_tests)
    add_executable(wdc_hud_stream_tests tests/test_hud_stream.cpp)
    target_include_directories(wdc_hud_stream_tests PRIVATE src)
    add_test(NAME wdc_hud_stream COMMAND wdc_hud_stream_tests)
    add_executable(wdc_hud_triangle_tests tests/test_hud_triangle.cpp src/game_camera.cpp src/game_hud.cpp)
    target_include_directories(wdc_hud_triangle_tests PRIVATE src "${N64MR}/N64Recomp/include")
    add_test(NAME wdc_hud_triangle COMMAND wdc_hud_triangle_tests)
    add_executable(wdc_hud_intro_tests tests/test_hud_intro.cpp src/game_camera.cpp src/game_hud.cpp)
    target_include_directories(wdc_hud_intro_tests PRIVATE src "${N64MR}/N64Recomp/include")
    add_test(NAME wdc_hud_intro COMMAND wdc_hud_intro_tests)
    add_executable(wdc_rdp_triangle_clip_tests tests/test_rdp_triangle_clip.cpp)
    target_include_directories(wdc_rdp_triangle_clip_tests PRIVATE lib/rt64/src)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_definitions(wdc_rdp_triangle_clip_tests PRIVATE _GLIBCXX_ASSERTIONS)
    endif()
    add_test(NAME wdc_rdp_triangle_clip COMMAND wdc_rdp_triangle_clip_tests)
    add_executable(wdc_rdp_triangle_edge_tests tests/test_rdp_triangle_edges.cpp)
    target_include_directories(wdc_rdp_triangle_edge_tests PRIVATE lib/rt64/src)
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_definitions(wdc_rdp_triangle_edge_tests PRIVATE _GLIBCXX_ASSERTIONS)
    endif()
    add_test(NAME wdc_rdp_triangle_edges COMMAND wdc_rdp_triangle_edge_tests)
    add_executable(wdc_rdp_blender_tests tests/test_rdp_blender.cpp)
    target_compile_definitions(wdc_rdp_blender_tests PRIVATE HLSL_CPU)
    target_include_directories(wdc_rdp_blender_tests PRIVATE lib/rt64/src lib/rt64/src/contrib/hlslpp/include)
    add_test(NAME wdc_rdp_blender COMMAND wdc_rdp_blender_tests)
    # Needs the real renderer, a Vulkan device and a window, so host-test builds
    # leave it out and a machine without a display skips it.
    if(TARGET rt64 AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
        foreach(gpu_test missing_texture texture_replacement)
            add_executable(wdc_rt64_${gpu_test}_tests tests/test_rt64_${gpu_test}.cpp)
            target_compile_definitions(wdc_rt64_${gpu_test}_tests PRIVATE SDL_MAIN_HANDLED)
            target_include_directories(wdc_rt64_${gpu_test}_tests PRIVATE lib/rt64/src
                lib/rt64/src/contrib/hlslpp/include lib/rt64/src/contrib
                lib/rt64/src/contrib/nativefiledialog-extended/src/include ${SDL2_INCLUDE_DIRS})
            target_link_libraries(wdc_rt64_${gpu_test}_tests PRIVATE rt64 nfd ${SDL2_LIBRARIES})
        endforeach()
        foreach(case undefined regrown evicted lod reused grown farthest)
            add_test(NAME wdc_rt64_missing_texture_${case} COMMAND wdc_rt64_missing_texture_tests ${case})
            set_tests_properties(wdc_rt64_missing_texture_${case} PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
        endforeach()
        foreach(case exact database corrupt palette order anisotropy)
            add_test(NAME wdc_rt64_texture_replacement_${case} COMMAND wdc_rt64_texture_replacement_tests ${case})
            set_tests_properties(wdc_rt64_texture_replacement_${case} PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
        endforeach()
    endif()
    add_executable(wdc_rsp_packed_load_tests tests/test_rsp_packed_loads.cpp)
    # Match the aliasing contract used to compile the generated BOSS vector helpers.
    target_compile_options(wdc_rsp_packed_load_tests PRIVATE -fno-strict-aliasing)
    target_include_directories(wdc_rsp_packed_load_tests PRIVATE
        "${N64MR}/N64Recomp/include" "${N64MR}/librecomp/include" "${N64MR}/ultramodern/include")
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "AMD64|amd64|x86_64")
        target_compile_options(wdc_rsp_packed_load_tests PRIVATE -msse4.1)
    endif()
    add_test(NAME wdc_rsp_packed_loads COMMAND wdc_rsp_packed_load_tests)
    add_executable(wdc_rsp_dma_tests tests/test_rsp_dma.cpp)
    target_include_directories(wdc_rsp_dma_tests PRIVATE src
        "${N64MR}/N64Recomp/include" "${N64MR}/librecomp/include" "${N64MR}/ultramodern/include")
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "AMD64|amd64|x86_64")
        target_compile_options(wdc_rsp_dma_tests PRIVATE -msse4.1)
    endif()
    add_test(NAME wdc_rsp_dma COMMAND wdc_rsp_dma_tests)
    # The generated BOSS unit is compiled with src/boss_dma.h force-included;
    # this test is compiled the same way so it checks the override the seam
    # depends on. It stands in for the generated unit, which is not tracked.
    add_executable(wdc_boss_dma_seam_tests tests/test_boss_dma_seam.cpp)
    target_include_directories(wdc_boss_dma_seam_tests PRIVATE
        "${N64MR}/N64Recomp/include" "${N64MR}/librecomp/include" "${N64MR}/ultramodern/include")
    target_compile_options(wdc_boss_dma_seam_tests PRIVATE -include "${WDC_BOSS_DMA_INCLUDE}")
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "AMD64|amd64|x86_64")
        target_compile_options(wdc_boss_dma_seam_tests PRIVATE -msse4.1)
    endif()
    add_test(NAME wdc_boss_dma_seam COMMAND wdc_boss_dma_seam_tests)
    add_executable(wdc_rdp_worker_tests tests/test_rdp_worker.cpp)
    target_include_directories(wdc_rdp_worker_tests PRIVATE src)
    target_link_libraries(wdc_rdp_worker_tests PRIVATE Threads::Threads)
    add_test(NAME wdc_rdp_worker COMMAND wdc_rdp_worker_tests)
    add_executable(wdc_boss_capture_tests tests/test_boss_capture.cpp src/boss_capture.cpp)
    target_include_directories(wdc_boss_capture_tests PRIVATE src)
    add_test(NAME wdc_boss_capture COMMAND wdc_boss_capture_tests)
    # The replay contract, with a scripted stand-in for the generated
    # microcode, so it needs no ROM and no generated code.
    add_executable(wdc_boss_replay_tests tests/test_boss_replay.cpp
        src/boss_rsp.cpp src/boss_native.cpp src/boss_kernels.cpp src/boss_capture.cpp "${N64MR}/librecomp/src/rsp.cpp")
    target_include_directories(wdc_boss_replay_tests PRIVATE src
        "${N64MR}/N64Recomp/include" "${N64MR}/librecomp/include" "${N64MR}/librecomp/include/librecomp"
        "${N64MR}/ultramodern/include")
    target_compile_options(wdc_boss_replay_tests PRIVATE -fno-strict-aliasing -ggdb)
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "AMD64|amd64|x86_64")
        target_compile_options(wdc_boss_replay_tests PRIVATE -msse4.1)
    endif()
    target_link_libraries(wdc_boss_replay_tests PRIVATE Threads::Threads)
    add_test(NAME wdc_boss_replay COMMAND wdc_boss_replay_tests)
    # The native BOSS against the translated one, which a ROM makes. Made-up
    # tasks, and the captures in artifacts/boss when there are any.
    if(TARGET WdcBoss)
        add_executable(wdc_boss_native_diff_tests tests/test_boss_native_diff.cpp src/boss_rsp.cpp
            src/boss_native.cpp src/boss_kernels.cpp src/boss_capture.cpp "${N64MR}/librecomp/src/rsp.cpp" $<TARGET_OBJECTS:WdcBoss>)
        target_include_directories(wdc_boss_native_diff_tests PRIVATE src
            "${N64MR}/N64Recomp/include" "${N64MR}/librecomp/include" "${N64MR}/librecomp/include/librecomp"
            "${N64MR}/ultramodern/include")
        target_compile_options(wdc_boss_native_diff_tests PRIVATE -fno-strict-aliasing)
        target_link_libraries(wdc_boss_native_diff_tests PRIVATE Threads::Threads)
        add_test(NAME wdc_boss_native_diff COMMAND wdc_boss_native_diff_tests "${CMAKE_CURRENT_SOURCE_DIR}/artifacts/boss")
    endif()
    # The bench needs a capture file to do anything, so its argument
    # handling is in a header and checked here instead.
    add_executable(wdc_boss_bench_args_tests tests/test_boss_bench_args.cpp)
    target_include_directories(wdc_boss_bench_args_tests PRIVATE tools/boss)
    add_test(NAME wdc_boss_bench_args COMMAND wdc_boss_bench_args_tests)
    add_executable(wdc_audio_dma_tests tests/test_audio_dma.cpp src/audio_dma.cpp)
    target_include_directories(wdc_audio_dma_tests PRIVATE src)
    add_test(NAME wdc_audio_dma COMMAND wdc_audio_dma_tests)
    add_executable(wdc_audio_tests tests/test_audio.cpp src/audio.cpp src/audio_config.cpp src/audio_dma.cpp)
    target_include_directories(wdc_audio_tests PRIVATE tests/audio_sdl src)
    target_link_libraries(wdc_audio_tests PRIVATE Threads::Threads)
    add_test(NAME wdc_audio_output COMMAND wdc_audio_tests)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/lib/rt64/src/contrib/stb/stb_vorbis.c")
        add_executable(wdc_audio_modern_tests tests/test_audio_modern.cpp src/audio.cpp ${WDC_AUDIO_SOURCES})
        target_include_directories(wdc_audio_modern_tests PRIVATE tests/audio_sdl src ${WDC_AUDIO_INCLUDES} "${N64MR}/thirdparty")
        target_link_libraries(wdc_audio_modern_tests PRIVATE Threads::Threads)
        add_test(NAME wdc_audio_modern COMMAND wdc_audio_modern_tests "${CMAKE_CURRENT_BINARY_DIR}/audio-modern-test" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
    endif()
    add_executable(wdc_controller_pak_tests tests/test_controller_pak.cpp src/controller_pak.cpp)
    target_include_directories(wdc_controller_pak_tests PRIVATE src
        "${N64MR}/N64Recomp/include" "${N64MR}/ultramodern/include")
    target_link_libraries(wdc_controller_pak_tests PRIVATE Threads::Threads)
    add_test(NAME wdc_controller_pak COMMAND wdc_controller_pak_tests)
    add_executable(wdc_race_telemetry_tests tests/test_race_telemetry.cpp src/race_telemetry.cpp src/perf_metrics.cpp src/game_driving.cpp)
    target_include_directories(wdc_race_telemetry_tests PRIVATE src "${N64MR}/N64Recomp/include")
    target_compile_options(wdc_race_telemetry_tests PRIVATE -fno-strict-aliasing)
    add_test(NAME wdc_race_telemetry COMMAND wdc_race_telemetry_tests)
    add_executable(wdc_camera_modern_tests tests/test_camera_modern.cpp src/game_camera_modern.cpp src/game_cheats.cpp src/game_cheat_camera.cpp)
    target_include_directories(wdc_camera_modern_tests PRIVATE src "${N64MR}/N64Recomp/include")
    target_compile_options(wdc_camera_modern_tests PRIVATE -fno-strict-aliasing)
    add_test(NAME wdc_camera_modern COMMAND wdc_camera_modern_tests)
    add_executable(wdc_assists_tests tests/test_assists.cpp)
    target_include_directories(wdc_assists_tests PRIVATE src)
    add_test(NAME wdc_assists COMMAND wdc_assists_tests)
    add_executable(wdc_race_config_tests tests/test_race_config.cpp src/race_rules.cpp src/game_tuning.cpp src/game_race_config.cpp)
    target_include_directories(wdc_race_config_tests PRIVATE src "${N64MR}/thirdparty" "${N64MR}/N64Recomp/include")
    target_compile_options(wdc_race_config_tests PRIVATE -fno-strict-aliasing)
    add_test(NAME wdc_race_config COMMAND wdc_race_config_tests)
    add_executable(wdc_car_tuning_tests tests/test_car_tuning.cpp src/game_tuning.cpp)
    target_include_directories(wdc_car_tuning_tests PRIVATE src "${N64MR}/thirdparty")
    target_compile_definitions(wdc_car_tuning_tests PRIVATE NOMINMAX)
    add_test(NAME wdc_car_tuning COMMAND wdc_car_tuning_tests "${CMAKE_CURRENT_BINARY_DIR}/car-tuning-test")
    add_executable(wdc_drs_tests tests/test_drs.cpp)
    target_include_directories(wdc_drs_tests PRIVATE src)
    add_test(NAME wdc_drs COMMAND wdc_drs_tests)
    add_executable(wdc_perf_metrics_tests tests/test_perf_metrics.cpp src/perf_metrics.cpp)
    target_include_directories(wdc_perf_metrics_tests PRIVATE src)
    target_link_libraries(wdc_perf_metrics_tests PRIVATE Threads::Threads)
    add_test(NAME wdc_perf_metrics COMMAND wdc_perf_metrics_tests)
    add_executable(wdc_native_saves_tests tests/test_native_saves.cpp src/native_saves.cpp src/ghost_format.cpp)
    target_include_directories(wdc_native_saves_tests PRIVATE src "${N64MR}/thirdparty" "${N64MR}/N64Recomp/include")
    target_compile_definitions(wdc_native_saves_tests PRIVATE NOMINMAX)
    target_link_libraries(wdc_native_saves_tests PRIVATE Threads::Threads)
    add_test(NAME wdc_native_saves COMMAND wdc_native_saves_tests "${CMAKE_CURRENT_BINARY_DIR}/native-saves-test")
    add_executable(wdc_ghost_format_tests tests/test_ghost_format.cpp src/ghost_format.cpp)
    target_include_directories(wdc_ghost_format_tests PRIVATE src "${N64MR}/thirdparty" "${N64MR}/N64Recomp/include")
    add_test(NAME wdc_ghost_format COMMAND wdc_ghost_format_tests)
    # tests/test_leaderboard_client.py is its server.
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_executable(wdc_leaderboard_tests tests/test_leaderboard.cpp src/leaderboard_client.cpp src/http_client.cpp src/native_saves.cpp src/ghost_format.cpp)
    target_include_directories(wdc_leaderboard_tests PRIVATE src "${N64MR}/thirdparty" "${N64MR}/N64Recomp/include")
    target_compile_definitions(wdc_leaderboard_tests PRIVATE NOMINMAX)
    target_link_libraries(wdc_leaderboard_tests PRIVATE Threads::Threads ${WDC_HTTP_LIBRARIES})
    add_test(NAME wdc_leaderboard COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_leaderboard_client.py")
    set_tests_properties(wdc_leaderboard PROPERTIES ENVIRONMENT "WDC_LEADERBOARD_TESTS=$<TARGET_FILE:wdc_leaderboard_tests>")
    add_executable(wdc_experience_preset_tests tests/test_experience_preset.cpp src/experience_preset.cpp src/graphics_config.cpp src/game_menu_modern.cpp src/audio_config.cpp
        src/game_race_config.cpp src/game_visibility.cpp src/game_framerate.cpp src/game_laps.cpp)
    target_include_directories(wdc_experience_preset_tests PRIVATE src "${N64MR}/thirdparty" "${N64MR}/N64Recomp/include")
    target_compile_definitions(wdc_experience_preset_tests PRIVATE NOMINMAX)
    target_link_libraries(wdc_experience_preset_tests PRIVATE Threads::Threads)
    add_test(NAME wdc_experience_preset COMMAND wdc_experience_preset_tests)
    add_executable(wdc_render3d_tests tests/test_render3d.cpp src/render3d_scene.cpp src/render3d_texture.cpp src/render3d_dds.cpp)
    target_include_directories(wdc_render3d_tests PRIVATE src lib/rt64/src/contrib)
    add_test(NAME wdc_render3d COMMAND wdc_render3d_tests)
    add_executable(wdc_vfx_particles_tests tests/test_vfx_particles.cpp src/vfx_particles.cpp src/vfx_rain.cpp)
    target_include_directories(wdc_vfx_particles_tests PRIVATE src)
    add_test(NAME wdc_vfx_particles COMMAND wdc_vfx_particles_tests)
    add_executable(wdc_postfx_config_tests tests/test_postfx_config.cpp src/graphics_config.cpp src/game_menu_modern.cpp src/audio_config.cpp
        src/game_race_config.cpp src/game_visibility.cpp src/game_framerate.cpp src/game_laps.cpp)
    target_include_directories(wdc_postfx_config_tests PRIVATE src "${N64MR}/thirdparty" "${N64MR}/N64Recomp/include")
    target_compile_definitions(wdc_postfx_config_tests PRIVATE NOMINMAX)
    target_link_libraries(wdc_postfx_config_tests PRIVATE Threads::Threads)
    add_test(NAME wdc_postfx_config COMMAND wdc_postfx_config_tests)
    add_executable(wdc_texture_packs_tests tests/test_texture_packs.cpp src/texture_packs.cpp src/graphics_config.cpp src/game_menu_modern.cpp src/audio_config.cpp
        src/game_race_config.cpp src/game_visibility.cpp src/game_framerate.cpp src/game_laps.cpp
        lib/rt64/src/common/rt64_user_configuration.cpp)
    target_include_directories(wdc_texture_packs_tests PRIVATE src lib/rt64/src lib/rt64/src/contrib
        lib/rt64/src/contrib/hlslpp/include "${N64MR}/thirdparty" "${N64MR}/N64Recomp/include")
    target_compile_definitions(wdc_texture_packs_tests PRIVATE NOMINMAX)
    target_link_libraries(wdc_texture_packs_tests PRIVATE Threads::Threads)
    add_test(NAME wdc_texture_packs COMMAND wdc_texture_packs_tests)
    # Models that players add and the mods they come in.
    add_executable(wdc_asset_mod_tests tests/test_asset_mods.cpp src/asset_mesh_loader.cpp src/mod_manager.cpp src/mod_packs.cpp src/game_tuning.cpp
        src/texture_packs.cpp ${WDC_AUDIO_SOURCES})
    target_include_directories(wdc_asset_mod_tests PRIVATE src lib/rt64/src/contrib ${WDC_AUDIO_INCLUDES})
    target_compile_definitions(wdc_asset_mod_tests PRIVATE NOMINMAX)
    target_link_libraries(wdc_asset_mod_tests PRIVATE Threads::Threads)
    add_test(NAME wdc_asset_mods COMMAND wdc_asset_mod_tests)
    add_executable(wdc_graphics_config_tests tests/test_graphics_config.cpp src/graphics_config.cpp src/game_menu_modern.cpp src/audio_config.cpp src/game_race_config.cpp src/game_visibility.cpp src/game_framerate.cpp src/game_laps.cpp)
    target_include_directories(wdc_graphics_config_tests PRIVATE src "${N64MR}/thirdparty" "${N64MR}/N64Recomp/include")
    target_compile_definitions(wdc_graphics_config_tests PRIVATE NOMINMAX)
    target_link_libraries(wdc_graphics_config_tests PRIVATE Threads::Threads)
    add_test(NAME wdc_graphics_config COMMAND wdc_graphics_config_tests)
    add_executable(wdc_guest_math_tests tests/test_guest_math.cpp src/guest_math.cpp)
    target_include_directories(wdc_guest_math_tests PRIVATE src "${N64MR}/N64Recomp/include")
    add_test(NAME wdc_guest_math COMMAND wdc_guest_math_tests)
    find_package(Python3 COMPONENTS Interpreter)
    # Range checks of recovered physics. Needs no ROM, so it runs on every system.
    add_executable(wdc_physics_guard_tests tests/test_physics_guards.cpp
        src/game_vector.cpp src/game_wall_window.cpp src/game_race_progress.cpp)
    target_include_directories(wdc_physics_guard_tests PRIVATE src "${N64MR}/N64Recomp/include")
    target_compile_options(wdc_physics_guard_tests PRIVATE -fno-strict-aliasing -UNDEBUG)
    add_test(NAME wdc_physics_guard_accepts COMMAND wdc_physics_guard_tests)
    # The driving aids in the recovered physics on flat ground. Also needs no ROM.
    add_executable(wdc_driving_aids_tests tests/test_driving_aids.cpp src/game_vector.cpp src/game_tires.cpp
        src/game_car_forces.cpp src/game_steering.cpp)
    target_include_directories(wdc_driving_aids_tests PRIVATE src "${N64MR}/N64Recomp/include")
    target_compile_options(wdc_driving_aids_tests PRIVATE -fno-strict-aliasing -UNDEBUG)
    add_test(NAME wdc_driving_aids COMMAND wdc_driving_aids_tests)
    # Rivals, catching up, weather and fog as the race settings change them. Also needs no ROM.
    add_executable(wdc_race_tuning_tests tests/test_race_tuning.cpp src/game_drivers.cpp src/game_scene_fog.cpp src/game_vector.cpp)
    target_include_directories(wdc_race_tuning_tests PRIVATE src "${N64MR}/N64Recomp/include")
    target_compile_options(wdc_race_tuning_tests PRIVATE -fno-strict-aliasing -UNDEBUG)
    add_test(NAME wdc_race_tuning COMMAND wdc_race_tuning_tests)
    # Also needs no ROM.
    add_executable(wdc_polygon_room_tests tests/test_polygon_room.cpp src/track_joins.cpp src/game_track_seams.cpp src/game_polygon_draw.cpp src/game_polygon_clip.cpp
        src/game_visibility.cpp)
    target_include_directories(wdc_polygon_room_tests PRIVATE src "${N64MR}/N64Recomp/include")
    target_compile_options(wdc_polygon_room_tests PRIVATE -fno-strict-aliasing)
    add_test(NAME wdc_polygon_room COMMAND wdc_polygon_room_tests)
    # Nor does this.
    add_executable(wdc_track_seams_tests tests/test_track_seams.cpp src/track_joins.cpp src/game_track_seams.cpp
        src/game_polygon_draw.cpp src/game_visibility.cpp)
    target_include_directories(wdc_track_seams_tests PRIVATE src "${N64MR}/N64Recomp/include")
    target_compile_options(wdc_track_seams_tests PRIVATE -fno-strict-aliasing)
    add_test(NAME wdc_track_seams COMMAND wdc_track_seams_tests)
    # Nor does this.
    add_executable(wdc_scene_room_tests tests/test_scene_room.cpp src/track_joins.cpp src/game_track_seams.cpp
        src/game_frame_memory.cpp src/game_scene_points.cpp src/game_matrix.cpp src/game_vector.cpp src/game_visibility.cpp src/game_cheats.cpp
        src/render3d_none.cpp src/game_car_draw.cpp src/game_car_faces.cpp src/game_track_section.cpp src/game_scene_objects.cpp src/game_scene_sky.cpp
        src/game_smoke_draw.cpp src/game_polygon_draw.cpp src/game_car_parts.cpp src/game_reflection_draw.cpp src/game_polygon_packets.cpp
        src/game_framerate.cpp)
    target_include_directories(wdc_scene_room_tests PRIVATE src "${N64MR}/N64Recomp/include")
    target_compile_options(wdc_scene_room_tests PRIVATE -fno-strict-aliasing)
    add_test(NAME wdc_scene_room COMMAND wdc_scene_room_tests)
    if(Python3_Interpreter_FOUND)
        add_test(NAME wdc_physics_guards COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_physics_guards.py" "$<TARGET_FILE:wdc_physics_guard_tests>")
        set_tests_properties(wdc_physics_guards PROPERTIES TIMEOUT 60)
    endif()
    if(Python3_Interpreter_FOUND)
        if(NOT WDC_TESTS_ONLY AND TARGET WdcRecompiledFuncs AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            # The ROM's own bodies for the closures below; see tests/translate_rom.py.
            set(WDC_ROM_TRANSLATION "${CMAKE_CURRENT_BINARY_DIR}/rom-translation")
            set(WDC_ROM_FUNCTIONS "${WDC_ROM_TRANSLATION}/functions")
            set(WDC_ROM_TRANSLATED "${WDC_ROM_TRANSLATION}/complete")
            add_custom_command(OUTPUT "${WDC_ROM_TRANSLATED}"
                COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/translate_rom.py"
                    "${CMAKE_CURRENT_SOURCE_DIR}" "$<TARGET_FILE:N64RecompCLI>" "${WDC_ROM_TRANSLATION}"
                DEPENDS tests/translate_rom.py tests/native_entries.py tests/extract_recovered_reference.py
                    tests/extract_projection_reference.py src/native_functions.h decompilation.toml
                    rom-analysis.toml "World Driver Championship (USA).z64"
                    worlddriverchampionship.syms.toml worlddriverchampionship.us.toml N64RecompCLI
                VERBATIM)
            add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/warp_test_funcs.c"
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_warp_test.py"
                    "${WDC_ROM_FUNCTIONS}" "${CMAKE_CURRENT_BINARY_DIR}/warp_test_funcs.c"
                DEPENDS tests/extract_warp_test.py src/game_boot.cpp src/blank_screen.h "${WDC_ROM_TRANSLATED}"
                VERBATIM)
            add_executable(wdc_warp_rom_tests tests/test_warp_rom.cpp src/race_hub.cpp src/game_race_config.cpp src/game_boot.cpp src/game_race_setup.cpp src/game_warp.cpp src/game_laps.cpp src/ghost_format.cpp
                "${CMAKE_CURRENT_BINARY_DIR}/warp_test_funcs.c")
            target_include_directories(wdc_warp_rom_tests PRIVATE src "${N64MR}/thirdparty" "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_warp_rom_tests PRIVATE -fno-strict-aliasing)
            target_link_libraries(wdc_warp_rom_tests PRIVATE miniz)
            add_test(NAME wdc_warp_rom COMMAND wdc_warp_rom_tests
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_warp_rom PROPERTIES TIMEOUT 30)
            add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/warp_exit_test_funcs.c"
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_warp_exit_test.py"
                    "${WDC_ROM_FUNCTIONS}" "${CMAKE_CURRENT_BINARY_DIR}/warp_exit_test_funcs.c"
                DEPENDS tests/extract_warp_exit_test.py src/game_menu.h src/game_menu_frame.cpp src/game_menu_pages.cpp "${WDC_ROM_TRANSLATED}"
                VERBATIM)
            add_executable(wdc_warp_exit_rom_tests tests/test_warp_exit_rom.cpp src/game_race_config.cpp src/game_framerate.cpp src/game_menu_frame.cpp src/game_menu_pages.cpp src/game_race_setup.cpp src/game_career.cpp src/game_cheats.cpp src/game_warp.cpp src/game_laps.cpp src/ghost_format.cpp
                "${CMAKE_CURRENT_BINARY_DIR}/warp_exit_test_funcs.c")
            target_include_directories(wdc_warp_exit_rom_tests PRIVATE src "${N64MR}/thirdparty" "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_warp_exit_rom_tests PRIVATE -fno-strict-aliasing)
            add_test(NAME wdc_warp_exit_rom COMMAND wdc_warp_exit_rom_tests
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_warp_exit_rom PROPERTIES TIMEOUT 30)

            add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/audio_voice_test_funcs.c"
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_audio_voice_test.py"
                    "${WDC_ROM_FUNCTIONS}" "${CMAKE_CURRENT_BINARY_DIR}/audio_voice_test_funcs.c"
                DEPENDS tests/extract_audio_voice_test.py "${WDC_ROM_TRANSLATED}"
                VERBATIM)
            add_executable(wdc_audio_voice_rom_tests tests/test_audio_voice_rom.cpp src/game_audio.cpp src/game_audio_build.cpp src/game_framerate.cpp
                "${CMAKE_CURRENT_BINARY_DIR}/audio_voice_test_funcs.c")
            target_include_directories(wdc_audio_voice_rom_tests PRIVATE src "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_audio_voice_rom_tests PRIVATE -fno-strict-aliasing)
            add_test(NAME wdc_audio_voice_rom COMMAND wdc_audio_voice_rom_tests)
            add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/render_boundary_test_funcs.c"
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_render_boundary_test.py"
                    "${WDC_ROM_FUNCTIONS}" "${CMAKE_CURRENT_BINARY_DIR}/render_boundary_test_funcs.c"
                DEPENDS tests/extract_render_boundary_test.py "${WDC_ROM_TRANSLATED}"
                VERBATIM)
            add_executable(wdc_render_boundary_rom_tests tests/test_render_boundary_rom.cpp src/game_sound_list.cpp src/game_framerate.cpp
                "${CMAKE_CURRENT_BINARY_DIR}/render_boundary_test_funcs.c")
            target_include_directories(wdc_render_boundary_rom_tests PRIVATE src "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_render_boundary_rom_tests PRIVATE -fno-strict-aliasing)
            add_test(NAME wdc_render_boundary_rom COMMAND wdc_render_boundary_rom_tests)
            set_tests_properties(wdc_render_boundary_rom PROPERTIES TIMEOUT 30)
            add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/framerate_test_funcs.c"
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_framerate_test.py"
                    "${WDC_ROM_FUNCTIONS}" "${CMAKE_CURRENT_BINARY_DIR}/framerate_test_funcs.c"
                DEPENDS tests/extract_framerate_test.py "${WDC_ROM_TRANSLATED}"
                VERBATIM)
            add_executable(wdc_framerate_rom_tests tests/test_framerate_rom.cpp src/game_integrator.cpp src/game_swap.cpp src/game_input.cpp src/game_wheels.cpp src/game_driving.cpp src/game_framerate.cpp tests/race_display_stubs.cpp
                "${CMAKE_CURRENT_BINARY_DIR}/framerate_test_funcs.c")
            target_include_directories(wdc_framerate_rom_tests PRIVATE src "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_framerate_rom_tests PRIVATE -fno-strict-aliasing)
            add_test(NAME wdc_framerate_rom COMMAND wdc_framerate_rom_tests
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_framerate_rom PROPERTIES TIMEOUT 30)
            set(WDC_CAMERA_UPDATE_SOURCES "${CMAKE_CURRENT_BINARY_DIR}/camera_update_production.c"
                "${CMAKE_CURRENT_BINARY_DIR}/camera_update_reference.c")
            add_custom_command(OUTPUT ${WDC_CAMERA_UPDATE_SOURCES}
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_camera_update_test.py"
                    "${CMAKE_CURRENT_SOURCE_DIR}" "$<TARGET_FILE:N64RecompCLI>" "${CMAKE_CURRENT_BINARY_DIR}" "${WDC_ROM_FUNCTIONS}"
                DEPENDS tests/extract_camera_update_test.py src/game_camera_follow.cpp rom-analysis.toml
                    worlddriverchampionship.us.toml worlddriverchampionship.syms.toml
                    "World Driver Championship (USA).z64" "${WDC_ROM_TRANSLATED}" N64RecompCLI
                VERBATIM)
            add_executable(wdc_camera_update_rom_tests tests/test_camera_update_rom.cpp src/game_camera_follow.cpp
                src/game_cheat_camera.cpp src/game_cheats.cpp ${WDC_CAMERA_UPDATE_SOURCES})
            target_include_directories(wdc_camera_update_rom_tests PRIVATE src "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_camera_update_rom_tests PRIVATE -fno-strict-aliasing)
            add_test(NAME wdc_camera_update_rom COMMAND wdc_camera_update_rom_tests
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_camera_update_rom PROPERTIES TIMEOUT 30)
            add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/cheats_test_funcs.c"
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_cheats_test.py"
                    "${WDC_ROM_FUNCTIONS}" "${CMAKE_CURRENT_BINARY_DIR}/cheats_test_funcs.c"
                DEPENDS tests/extract_cheats_test.py "${WDC_ROM_TRANSLATED}"
                VERBATIM)
            add_executable(wdc_cheats_rom_tests tests/test_cheats_rom.cpp src/game_career.cpp src/game_cheats.cpp
                "${CMAKE_CURRENT_BINARY_DIR}/cheats_test_funcs.c")
            target_include_directories(wdc_cheats_rom_tests PRIVATE src "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_cheats_rom_tests PRIVATE -fno-strict-aliasing)
            add_test(NAME wdc_cheats_rom COMMAND wdc_cheats_rom_tests)
            set_tests_properties(wdc_cheats_rom PROPERTIES TIMEOUT 30)
            add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/rumble_test_funcs.c"
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_rumble_test.py"
                    "${WDC_ROM_FUNCTIONS}" "${CMAKE_CURRENT_BINARY_DIR}/rumble_test_funcs.c"
                DEPENDS tests/extract_rumble_test.py "${WDC_ROM_TRANSLATED}"
                VERBATIM)
            add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/motor_reference_funcs.c"
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_motor_reference.py"
                    "${CMAKE_CURRENT_SOURCE_DIR}" "$<TARGET_FILE:N64RecompCLI>"
                    "${CMAKE_CURRENT_BINARY_DIR}/motor_reference_funcs.c"
                DEPENDS tests/extract_motor_reference.py rom-analysis.toml
                    worlddriverchampionship.syms.toml N64RecompCLI
                VERBATIM)
            add_executable(wdc_rumble_rom_tests tests/test_rumble_rom.cpp src/game_framerate.cpp src/game_rumble.cpp src/rumble.cpp src/controller_pak.cpp
                "${N64MR}/ultramodern/src/input.cpp"
                "${CMAKE_CURRENT_BINARY_DIR}/rumble_test_funcs.c"
                "${CMAKE_CURRENT_BINARY_DIR}/motor_reference_funcs.c")
            target_include_directories(wdc_rumble_rom_tests PRIVATE src "${N64MR}/N64Recomp/include"
                "${N64MR}/ultramodern/include" "${N64MR}/librecomp/include"
                "${N64MR}/thirdparty" "${N64MR}/thirdparty/concurrentqueue")
            target_compile_options(wdc_rumble_rom_tests PRIVATE -fno-strict-aliasing)
            target_link_libraries(wdc_rumble_rom_tests PRIVATE Threads::Threads)
            add_test(NAME wdc_rumble_rom COMMAND wdc_rumble_rom_tests
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_rumble_rom PROPERTIES TIMEOUT 30)
            add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/driving_test_funcs.c"
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_driving_test.py"
                    "${WDC_ROM_FUNCTIONS}" "${CMAKE_CURRENT_BINARY_DIR}/driving_test_funcs.c"
                DEPENDS tests/extract_driving_test.py "${WDC_ROM_TRANSLATED}"
                VERBATIM)
            add_executable(wdc_driving_rom_tests tests/test_driving_rom.cpp src/game_drivetrain.cpp src/game_engine.cpp src/game_steering.cpp src/game_input.cpp tests/race_display_stubs.cpp src/game_driving.cpp
                "${CMAKE_CURRENT_BINARY_DIR}/driving_test_funcs.c")
            target_include_directories(wdc_driving_rom_tests PRIVATE src "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_driving_rom_tests PRIVATE -fno-strict-aliasing)
            add_test(NAME wdc_driving_rom COMMAND wdc_driving_rom_tests
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_driving_rom PROPERTIES TIMEOUT 30)
            add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/camera_test_funcs.c"
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_camera_test.py"
                    "${WDC_ROM_FUNCTIONS}" "${CMAKE_CURRENT_BINARY_DIR}/camera_test_funcs.c"
                DEPENDS tests/extract_camera_test.py "${WDC_ROM_TRANSLATED}"
                VERBATIM)
            set(WDC_VI_PRESENTER "${CMAKE_CURRENT_SOURCE_DIR}/lib/rt64/src/render/rt64_vi_renderer.cpp")
            add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/vi_presentation_funcs.inc"
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_vi_presentation_test.py"
                    "${WDC_VI_PRESENTER}" "${CMAKE_CURRENT_BINARY_DIR}/vi_presentation_funcs.inc"
                DEPENDS tests/extract_vi_presentation_test.py "${WDC_VI_PRESENTER}"
                VERBATIM)
            add_executable(wdc_camera_rom_tests tests/test_camera_rom.cpp src/game_scene_layout.cpp src/game_hud_needle.cpp tests/vi_presentation.cpp
                src/game_camera.cpp src/game_projection.cpp src/game_hud.cpp src/game_visibility.cpp lib/rt64/src/hle/rt64_vi.cpp
                "${CMAKE_CURRENT_BINARY_DIR}/camera_test_funcs.c"
                "${CMAKE_CURRENT_BINARY_DIR}/vi_presentation_funcs.inc")
            target_include_directories(wdc_camera_rom_tests PRIVATE src "${N64MR}/N64Recomp/include"
                "${CMAKE_CURRENT_BINARY_DIR}")
            target_include_directories(wdc_camera_rom_tests SYSTEM PRIVATE
                lib/rt64/src lib/rt64/src/contrib/hlslpp/include)
            target_compile_options(wdc_camera_rom_tests PRIVATE -fno-strict-aliasing)
            add_test(NAME wdc_camera_rom COMMAND wdc_camera_rom_tests
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_camera_rom PROPERTIES TIMEOUT 30)
            set(WDC_PROJECTION_REFERENCE "${CMAKE_CURRENT_BINARY_DIR}/projection-reference")
            add_custom_command(
                OUTPUT "${WDC_PROJECTION_REFERENCE}/reference.c" "${WDC_PROJECTION_REFERENCE}/candidate_helpers.c"
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_projection_reference.py"
                    "${CMAKE_CURRENT_SOURCE_DIR}" "$<TARGET_FILE:N64RecompCLI>" "${WDC_PROJECTION_REFERENCE}" "${WDC_ROM_FUNCTIONS}"
                DEPENDS tests/extract_projection_reference.py rom-analysis.toml
                    "World Driver Championship (USA).z64" worlddriverchampionship.syms.toml
                    worlddriverchampionship.us.toml N64RecompCLI "${WDC_ROM_TRANSLATED}"
                VERBATIM)
            add_executable(wdc_projection_rom_tests tests/test_projection_rom.cpp tests/native_function_stubs.cpp tests/test_projection_runtime.cpp
                src/game_projection.cpp src/game_scene_layout.cpp src/game_camera.cpp src/game_depth_sort.cpp src/game_hud.cpp src/game_visibility.cpp
                src/register_overlays.cpp
                "${WDC_PROJECTION_REFERENCE}/reference.c" "${WDC_PROJECTION_REFERENCE}/candidate_helpers.c")
            target_include_directories(wdc_projection_rom_tests PRIVATE src tests/fixtures/projection_runtime
                "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_projection_rom_tests PRIVATE -fno-strict-aliasing -ffp-contract=off)
            target_link_libraries(wdc_projection_rom_tests PRIVATE librecomp ultramodern)
            add_test(NAME wdc_projection_rom COMMAND wdc_projection_rom_tests
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            add_test(NAME wdc_projection_descriptor_guard COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_projection_guard.py" "$<TARGET_FILE:wdc_projection_rom_tests>"
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_projection_rom PROPERTIES TIMEOUT 60)
            set_tests_properties(wdc_projection_descriptor_guard PROPERTIES TIMEOUT 30)
            add_test(NAME wdc_projection_runtime COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_projection_runtime.py" "$<TARGET_FILE:wdc_projection_rom_tests>"
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_projection_runtime PROPERTIES TIMEOUT 60)
            add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/visibility_test_funcs.c"
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_visibility_test.py"
                    "${WDC_ROM_FUNCTIONS}" "${CMAKE_CURRENT_BINARY_DIR}/visibility_test_funcs.c"
                DEPENDS tests/extract_visibility_test.py "${WDC_ROM_TRANSLATED}"
                VERBATIM)
            add_executable(wdc_visibility_rom_tests tests/test_visibility_rom.cpp src/game_car_draw.cpp src/game_track_list.cpp src/game_track_section.cpp src/game_scene_objects.cpp src/game_arena.cpp src/game_visibility.cpp src/game_depth_sort.cpp src/game_cheats.cpp
                src/game_polygon_draw.cpp src/track_joins.cpp src/game_track_seams.cpp src/render3d_none.cpp
                "${CMAKE_CURRENT_BINARY_DIR}/visibility_test_funcs.c")
            target_include_directories(wdc_visibility_rom_tests PRIVATE src "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_visibility_rom_tests PRIVATE -fno-strict-aliasing)
            add_test(NAME wdc_visibility_rom COMMAND wdc_visibility_rom_tests
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_visibility_rom PROPERTIES TIMEOUT 30)
            add_test(NAME wdc_visibility_guard COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_visibility_guard.py" "$<TARGET_FILE:wdc_visibility_rom_tests>"
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_visibility_guard PROPERTIES TIMEOUT 30)
            set(WDC_DEPTH_SORT_REFERENCE "${CMAKE_CURRENT_BINARY_DIR}/depth-sort-reference")
            add_custom_command(OUTPUT "${WDC_DEPTH_SORT_REFERENCE}/depth_sort.c"
                COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_depth_sort_reference.py"
                    "${CMAKE_CURRENT_SOURCE_DIR}" "$<TARGET_FILE:N64RecompCLI>" "${WDC_DEPTH_SORT_REFERENCE}" "${WDC_ROM_FUNCTIONS}"
                DEPENDS tests/extract_depth_sort_reference.py tests/extract_projection_reference.py
                    rom-analysis.toml "World Driver Championship (USA).z64"
                    worlddriverchampionship.syms.toml worlddriverchampionship.us.toml N64RecompCLI "${WDC_ROM_TRANSLATED}"
                VERBATIM)
            add_executable(wdc_depth_sort_rom_tests tests/test_depth_sort_rom.cpp tests/native_function_stubs.cpp tests/test_depth_sort_runtime.cpp
                src/game_visibility.cpp src/game_depth_sort.cpp src/register_overlays.cpp
                "${WDC_DEPTH_SORT_REFERENCE}/depth_sort.c")
            target_include_directories(wdc_depth_sort_rom_tests PRIVATE src tests/fixtures/projection_runtime "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_depth_sort_rom_tests PRIVATE -fno-strict-aliasing)
            target_link_libraries(wdc_depth_sort_rom_tests PRIVATE librecomp ultramodern)
            add_test(NAME wdc_depth_sort_rom COMMAND wdc_depth_sort_rom_tests)
            add_test(NAME wdc_depth_sort_guard COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_depth_sort_guard.py" "$<TARGET_FILE:wdc_depth_sort_rom_tests>")
            add_test(NAME wdc_depth_sort_runtime COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/check_depth_sort_runtime.py" "$<TARGET_FILE:wdc_depth_sort_rom_tests>"
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_depth_sort_rom wdc_depth_sort_guard wdc_depth_sort_runtime PROPERTIES TIMEOUT 60)
            set(WDC_RECOVERED_REFERENCE "${CMAKE_CURRENT_BINARY_DIR}/recovered-reference")
            add_custom_command(OUTPUT "${WDC_RECOVERED_REFERENCE}/recovered.c" "${WDC_RECOVERED_REFERENCE}/recovered_entries.inc"
                COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_recovered_reference.py"
                    "${CMAKE_CURRENT_SOURCE_DIR}" "$<TARGET_FILE:N64RecompCLI>" "${WDC_RECOVERED_REFERENCE}"
                DEPENDS tests/extract_recovered_reference.py tests/native_entries.py tests/extract_projection_reference.py
                    tests/fixtures/recovered_hooks.toml src/native_functions.h decompilation.toml
                    rom-analysis.toml "World Driver Championship (USA).z64"
                    worlddriverchampionship.syms.toml worlddriverchampionship.us.toml N64RecompCLI
                VERBATIM)
            add_executable(wdc_recovered_rom_tests tests/test_recovered_rom.cpp src/race_rules.cpp src/game_tuning.cpp src/game_race_config.cpp src/game_camera_modern.cpp src/race_telemetry.cpp src/perf_metrics.cpp src/render3d_none.cpp src/game_vfx.cpp src/vfx_particles.cpp ${WDC_RECOVERED_SOURCES}
                src/game_camera.cpp src/game_cheats.cpp src/game_driving.cpp src/game_framerate.cpp src/game_hud.cpp
                src/game_audio.cpp src/game_cheat_camera.cpp src/game_laps.cpp src/game_visibility.cpp tests/race_display_stubs.cpp
                "${WDC_RECOVERED_REFERENCE}/recovered.c" "${WDC_RECOVERED_REFERENCE}/recovered_entries.inc")
            target_include_directories(wdc_recovered_rom_tests PRIVATE "${N64MR}/thirdparty" src "${WDC_RECOVERED_REFERENCE}"
                "${N64MR}/N64Recomp/include")
            # The recorder leaves the dispatcher's endless loop by throwing
            # through the translated C frame.
            target_compile_options(wdc_recovered_rom_tests PRIVATE -fno-strict-aliasing -ffp-contract=off -fexceptions)
            add_test(NAME wdc_recovered_rom COMMAND wdc_recovered_rom_tests
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_recovered_rom PROPERTIES TIMEOUT 120)
            # Car setups on the ROM's cars, and the cars on a synthetic road.
            add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/tuning_test_funcs.c"
                COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_tuning_test.py"
                    "${WDC_RECOVERED_REFERENCE}/stock/functions" "${CMAKE_CURRENT_BINARY_DIR}/tuning_test_funcs.c"
                DEPENDS tests/extract_tuning_test.py "${WDC_RECOVERED_REFERENCE}/recovered.c"
                VERBATIM)
            add_executable(wdc_tuning_rom_tests tests/test_tuning_rom.cpp src/game_car_setup.cpp src/game_car_step.cpp src/game_car_forces.cpp
                src/game_tires.cpp src/game_steering.cpp src/game_engine.cpp src/game_drivetrain.cpp src/game_integrator.cpp src/game_vector.cpp
                src/game_ground_contact.cpp src/game_cheats.cpp src/game_driving.cpp src/game_tuning.cpp src/game_vfx.cpp src/vfx_particles.cpp
                "${CMAKE_CURRENT_BINARY_DIR}/tuning_test_funcs.c")
            target_include_directories(wdc_tuning_rom_tests PRIVATE src "${N64MR}/thirdparty" "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_tuning_rom_tests PRIVATE -fno-strict-aliasing -ffp-contract=off)
            add_test(NAME wdc_tuning_rom COMMAND wdc_tuning_rom_tests
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_tuning_rom PROPERTIES TIMEOUT 120)
            # Where cars touch walls and each other, by the ROM's boxes.
            add_executable(wdc_vfx_rom_tests tests/test_vfx_rom.cpp src/game_wall_contact.cpp src/game_car_contact.cpp src/game_vector.cpp
                src/game_matrix.cpp src/game_vfx.cpp src/vfx_particles.cpp)
            target_include_directories(wdc_vfx_rom_tests PRIVATE src "${N64MR}/thirdparty" "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_vfx_rom_tests PRIVATE -fno-strict-aliasing -ffp-contract=off)
            add_test(NAME wdc_vfx_rom COMMAND wdc_vfx_rom_tests "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set(WDC_TRACK_SECTIONS "${CMAKE_CURRENT_BINARY_DIR}/track-sections.bin")
            add_custom_command(OUTPUT "${WDC_TRACK_SECTIONS}"
                COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_track_sections.py"
                    "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64" "${WDC_TRACK_SECTIONS}"
                DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_track_sections.py"
                    "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64"
                VERBATIM)
            add_custom_target(wdc_track_sections DEPENDS "${WDC_TRACK_SECTIONS}")
            add_dependencies(wdc_recovered_rom_tests wdc_track_sections)
            add_test(NAME wdc_course_sections_rom COMMAND wdc_recovered_rom_tests
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64" --courses "${WDC_TRACK_SECTIONS}")
            set_tests_properties(wdc_course_sections_rom PROPERTIES TIMEOUT 120)
            # The oracle finds a body's bad accesses and endless loops with mmap,
            # POSIX signals and interval timers. Other systems do not build it, so
            # there the sources in WDC_ORACLE_SOURCES have no ROM comparison.
            if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
                # Runs drafts, and recovered sources that need no fixture, against the
                # ROM one function at a time. No other target builds drafts.
                file(GLOB WDC_DRAFT_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/drafts/*.cpp")
                set(WDC_DRAFT_TABLE "${CMAKE_CURRENT_BINARY_DIR}/draft-oracle/oracle_functions.inc")
                add_custom_command(OUTPUT "${WDC_DRAFT_TABLE}"
                    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/draft-oracle"
                    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tools/decomp/signatures.py"
                        --output "${WDC_DRAFT_TABLE}" ${WDC_DRAFT_SOURCES} ${WDC_ORACLE_SOURCES}
                    DEPENDS tools/decomp/signatures.py tools/decomp/drafts.py ${WDC_DRAFT_SOURCES}
                        ${WDC_ORACLE_SOURCES}
                        worlddriverchampionship.syms.toml "World Driver Championship (USA).z64"
                    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
                    VERBATIM)
                add_executable(wdc_draft_oracle tests/oracle/oracle.cpp ${WDC_DRAFT_SOURCES} ${WDC_ORACLE_SOURCES}
                    src/game_visibility.cpp "${WDC_DRAFT_TABLE}")
                target_include_directories(wdc_draft_oracle PRIVATE src "${CMAKE_CURRENT_BINARY_DIR}/draft-oracle"
                    "${N64MR}/N64Recomp/include")
                target_compile_definitions(wdc_draft_oracle PRIVATE WDC_ORACLE)
                # Guest integers wrap and guest floats are never fused.
                target_compile_options(wdc_draft_oracle PRIVATE -fwrapv -fno-strict-aliasing -ffp-contract=off
                    -Wno-parentheses)
                add_test(NAME wdc_draft_oracle COMMAND wdc_draft_oracle
                    "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64" --trials 20 --seconds 0.1)
                set_tests_properties(wdc_draft_oracle PROPERTIES TIMEOUT 300)
                foreach(SHARD RANGE 15)
                    add_test(NAME wdc_rom_oracle_${SHARD} COMMAND wdc_draft_oracle
                        "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64"
                        --recovered --trials 2000 --seconds 0.5 --shard ${SHARD}/16)
                    set_tests_properties(wdc_rom_oracle_${SHARD} PROPERTIES TIMEOUT 600)
                endforeach()
            else()
                message(STATUS "wdc_draft_oracle and wdc_rom_oracle need Linux: "
                    "recovered source is not compared with the ROM in this build")
            endif()
            add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/pfs_test_funcs.c"
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_pfs_test.py"
                    "${WDC_ROM_FUNCTIONS}" "${CMAKE_CURRENT_BINARY_DIR}/pfs_test_funcs.c"
                DEPENDS tests/extract_pfs_test.py "${WDC_ROM_TRANSLATED}"
                VERBATIM)
            add_executable(wdc_pfs_rom_tests tests/test_pfs_rom.cpp src/controller_pak.cpp src/native_saves.cpp src/ghost_format.cpp
                "${CMAKE_CURRENT_BINARY_DIR}/pfs_test_funcs.c")
            target_include_directories(wdc_pfs_rom_tests PRIVATE src "${N64MR}/N64Recomp/include" "${N64MR}/thirdparty"
                "${N64MR}/ultramodern/include")
            target_compile_options(wdc_pfs_rom_tests PRIVATE -fno-strict-aliasing)
            target_link_libraries(wdc_pfs_rom_tests PRIVATE Threads::Threads)
            add_test(NAME wdc_pfs_rom COMMAND wdc_pfs_rom_tests
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_pfs_rom PROPERTIES TIMEOUT 30)
            add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/menu_test_funcs.c"
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_menu_test.py"
                    "${WDC_ROM_FUNCTIONS}" "${CMAKE_CURRENT_BINARY_DIR}/menu_test_funcs.c"
                DEPENDS tests/extract_menu_test.py "${WDC_ROM_TRANSLATED}"
                VERBATIM)
            add_executable(wdc_menu_rom_tests tests/test_menu_rom.cpp src/game_menu_art.cpp src/game_hud.cpp src/game_camera.cpp
                "${CMAKE_CURRENT_BINARY_DIR}/menu_test_funcs.c")
            target_include_directories(wdc_menu_rom_tests PRIVATE src "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_menu_rom_tests PRIVATE -fno-strict-aliasing)
            add_test(NAME wdc_menu_rom COMMAND wdc_menu_rom_tests)
            set_tests_properties(wdc_menu_rom PROPERTIES TIMEOUT 30)
            add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/menu_speed_test_funcs.c"
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_menu_speed_test.py"
                    "${WDC_ROM_FUNCTIONS}" "${CMAKE_CURRENT_BINARY_DIR}/menu_speed_test_funcs.c"
                DEPENDS tests/extract_menu_speed_test.py "${WDC_ROM_TRANSLATED}"
                VERBATIM)
            add_executable(wdc_menu_speed_rom_tests tests/test_menu_speed_rom.cpp src/game_menu_modern.cpp
                "${CMAKE_CURRENT_BINARY_DIR}/menu_speed_test_funcs.c")
            target_include_directories(wdc_menu_speed_rom_tests PRIVATE src "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_menu_speed_rom_tests PRIVATE -fno-strict-aliasing)
            add_test(NAME wdc_menu_speed_rom COMMAND wdc_menu_speed_rom_tests)
            set_tests_properties(wdc_menu_speed_rom PROPERTIES TIMEOUT 30)
            add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/results_test_funcs.c"
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_results_test.py"
                    "${WDC_ROM_FUNCTIONS}" "${CMAKE_CURRENT_BINARY_DIR}/results_test_funcs.c"
                DEPENDS tests/extract_results_test.py "${WDC_ROM_TRANSLATED}"
                VERBATIM)
            add_executable(wdc_results_rom_tests tests/test_results_rom.cpp src/game_framerate.cpp src/game_text.cpp src/game_race_text.cpp src/game_hud.cpp src/game_camera.cpp
                "${CMAKE_CURRENT_BINARY_DIR}/results_test_funcs.c")
            target_include_directories(wdc_results_rom_tests PRIVATE src "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_results_rom_tests PRIVATE -fno-strict-aliasing)
            add_test(NAME wdc_results_rom COMMAND wdc_results_rom_tests
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_results_rom PROPERTIES TIMEOUT 30)
            # The pages themselves, with the ROM's texts and tables.
            add_executable(wdc_results_pages_rom_tests tests/test_results_pages_rom.cpp src/game_race_results.cpp src/game_race_result_pages.cpp
                src/game_race_after.cpp src/game_career_events.cpp src/game_career_state.cpp src/sdk_printf.cpp src/sdk_printf_float.cpp
                src/sdk_library.cpp src/game_vector.cpp)
            target_include_directories(wdc_results_pages_rom_tests PRIVATE src "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_results_pages_rom_tests PRIVATE -fno-strict-aliasing -ffp-contract=off)
            add_test(NAME wdc_results_rom_pages COMMAND wdc_results_pages_rom_tests
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_results_rom_pages PROPERTIES TIMEOUT 30)
            add_executable(wdc_hud_intro_rom_tests tests/test_hud_intro_rom.cpp src/game_framerate.cpp src/game_text.cpp src/game_race_text.cpp src/game_hud.cpp src/game_camera.cpp
                "${CMAKE_CURRENT_BINARY_DIR}/results_test_funcs.c")
            target_include_directories(wdc_hud_intro_rom_tests PRIVATE src "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_hud_intro_rom_tests PRIVATE -fno-strict-aliasing)
            add_test(NAME wdc_hud_intro_rom COMMAND wdc_hud_intro_rom_tests
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_hud_intro_rom PROPERTIES TIMEOUT 30)
            add_executable(wdc_hres_layout_rom_tests tests/test_hres_layout_rom.cpp tests/native_function_stubs.cpp
                src/game_countdown.cpp src/game_framerate.cpp src/game_pause_panel.cpp src/game_race_text.cpp src/game_text.cpp
                src/game_image.cpp src/game_hud_sprites.cpp src/game_hud.cpp src/game_camera.cpp)
            target_include_directories(wdc_hres_layout_rom_tests PRIVATE src "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_hres_layout_rom_tests PRIVATE -fno-strict-aliasing)
            add_test(NAME wdc_hres_layout_rom COMMAND wdc_hres_layout_rom_tests
                "${CMAKE_CURRENT_SOURCE_DIR}/World Driver Championship (USA).z64")
            set_tests_properties(wdc_hres_layout_rom PROPERTIES TIMEOUT 30)
            add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/startup_test_funcs.c"
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/extract_startup_test.py"
                    "${WDC_ROM_FUNCTIONS}" "${CMAKE_CURRENT_BINARY_DIR}/startup_test_funcs.c"
                DEPENDS tests/extract_startup_test.py "${WDC_ROM_TRANSLATED}"
                VERBATIM)
            add_executable(wdc_startup_rom_tests tests/test_startup_rom.cpp src/game_worker.cpp
                src/game_framerate.cpp
                "${CMAKE_CURRENT_BINARY_DIR}/startup_test_funcs.c")
            target_include_directories(wdc_startup_rom_tests PRIVATE src "${N64MR}/N64Recomp/include")
            target_compile_options(wdc_startup_rom_tests PRIVATE -fno-strict-aliasing)
            add_test(NAME wdc_startup_rom COMMAND wdc_startup_rom_tests)
            set_tests_properties(wdc_startup_rom PROPERTIES TIMEOUT 30)
        endif()
        add_test(NAME wdc_rom_transforms
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_rom_transforms.py")
        add_test(NAME wdc_rdp_seams
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_rdp_seams.py")
        add_test(NAME wdc_boss_seam
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_boss_seam.py")
        add_test(NAME wdc_profile_report
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_profile_report.py")
        add_test(NAME wdc_bootstrap_structure
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_bootstrap.py"
                    "${CMAKE_CURRENT_SOURCE_DIR}")
    endif()
endif()
