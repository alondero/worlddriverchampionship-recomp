cmake_minimum_required(VERSION 3.20)

# World Driver Championship: Recompiled. This top-level file owns the seams
# between generated ROM code, the shared runtime/renderer, and the port.
# BUILDING.md documents the two-pass configure/recompile/build sequence.

project(worlddriverchampionship_modern VERSION 1.0.0 LANGUAGES C CXX)
# What src/http_client.cpp needs. Linux looks for libcurl when it runs.
if(WIN32)
    set(WDC_HTTP_LIBRARIES winhttp)
else()
    set(WDC_HTTP_LIBRARIES ${CMAKE_DL_LIBS})
endif()

include(CTest)
find_package(Threads REQUIRED)

set(CMAKE_C_STANDARD 17)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(WDC_ENABLE_FRONTEND "Build the RecompFrontend settings overlay" ON)
option(WDC_ENABLE_ANDROID "Build the Android-specific native bridge" OFF)
option(WDC_HEADLESS "Build the bounded CPU startup diagnostic without RT64" OFF)

set(N64MR "${CMAKE_CURRENT_SOURCE_DIR}/lib/N64ModernRuntime")
# The generated BOSS unit is compiled with src/boss_dma.h force-included, so
# its RDRAM writes pass through the capture journal in src/boss_rsp.cpp.
# cmake/Tests.cmake compiles the seam's host test the same way; the path is
# shared so the test cannot drift from the unit it stands in for.
set(WDC_BOSS_DMA_INCLUDE "${CMAKE_CURRENT_SOURCE_DIR}/src/boss_dma.h")
# The port's own mixer and the decoders of its audio packs.
set(WDC_AUDIO_SOURCES src/audio_config.cpp src/audio_mixer_modern.cpp src/audio_files.cpp src/audio_packs.cpp src/audio_decoders.c)
set(WDC_AUDIO_INCLUDES "${CMAKE_CURRENT_SOURCE_DIR}/lib/dr_libs" "${CMAKE_CURRENT_SOURCE_DIR}/lib/rt64/src/contrib/stb")
option(WDC_TESTS_ONLY "Build ROM-free host tests without the player or renderer" OFF)
if(WDC_TESTS_ONLY)
    if(NOT BUILD_TESTING)
        message(FATAL_ERROR "WDC_TESTS_ONLY requires BUILD_TESTING=ON")
    endif()
    include(cmake/Tests.cmake)
    return()
endif()
if(ANDROID OR WDC_ENABLE_ANDROID)
    include(cmake/Android.cmake)
endif()

if(NOT EXISTS "${N64MR}/CMakeLists.txt")
    message(FATAL_ERROR "lib/N64ModernRuntime is missing. Run: git submodule update --init --recursive")
endif()
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/lib/rt64/CMakeLists.txt")
    message(FATAL_ERROR "lib/rt64 is missing. Run: git submodule update --init --recursive")
endif()
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/lib/RecompFrontend/CMakeLists.txt")
    message(FATAL_ERROR "lib/RecompFrontend is missing. Run: git submodule update --init --recursive")
endif()

# The shared runtime contains N64Recomp and RSPRecomp host tools. It is added
# before the generated image so the first configure can build those tools even
# though RecompiledFuncs/ does not exist yet.
add_subdirectory("${N64MR}")

if(NOT WDC_HEADLESS)
set(RT64_STATIC TRUE)
if(WIN32)
    set(SDL2_WIN32_DEPS "${CMAKE_CURRENT_SOURCE_DIR}/lib/rt64/src/contrib/mupen64plus-win32-deps/SDL2-2.26.3")
    set(SDL2_INCLUDE_DIRS "${SDL2_WIN32_DEPS}/include")
    set(SDL2_LIBRARIES SDL2)
    link_directories("${SDL2_WIN32_DEPS}/lib/x64")
    include(FetchContent)
    FetchContent_Declare(DirectX-Headers
        GIT_REPOSITORY https://github.com/microsoft/DirectX-Headers
        GIT_TAG v1.614.1
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(DirectX-Headers)
    include_directories(BEFORE
        "${directx-headers_SOURCE_DIR}/include"
        "${directx-headers_SOURCE_DIR}/include/directx"
        "${directx-headers_SOURCE_DIR}/include/dxguids")
else()
    set(RT64_SDL_WINDOW_VULKAN TRUE)
    set(NFD_PORTAL ON CACHE BOOL "" FORCE)
endif()
set(ZSTD_BUILD_TESTS OFF CACHE BOOL "Do not register vendored compression benchmarks" FORCE)
set(ZSTD_BUILD_PROGRAMS OFF CACHE BOOL "Only the compression library is needed" FORCE)
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/lib/rt64" "${CMAKE_BINARY_DIR}/rt64")
target_include_directories(rt64 PRIVATE "${CMAKE_BINARY_DIR}/rt64/src")

if(WIN32)
    # The player owns WinMain. RT64's bundled Windows setup adds SDL2main.
    foreach(property LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
        get_target_property(rt64_libraries rt64 ${property})
        list(REMOVE_ITEM rt64_libraries SDL2main)
        set_target_properties(rt64 PROPERTIES ${property} "${rt64_libraries}")
    endforeach()
    target_link_libraries(plume PRIVATE DirectX-Guids)
    target_link_libraries(rt64 DirectX-Guids dwmapi d3dcompiler)
endif()
if(NOT WIN32 AND NOT ANDROID)
    find_package(SDL2 REQUIRED)
endif()
endif()

# Generated CPU code is a separate library. CONFIGURE_DEPENDS plus the second
# configure in build.ps1/build.sh makes newly generated functions visible.
file(GLOB WDC_FUNC_C_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/RecompiledFuncs/*.c")
file(GLOB WDC_FUNC_CXX_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/RecompiledFuncs/*.cpp")
if(WDC_FUNC_C_SOURCES OR WDC_FUNC_CXX_SOURCES)
    add_library(WdcRecompiledFuncs STATIC ${WDC_FUNC_C_SOURCES} ${WDC_FUNC_CXX_SOURCES})
    target_compile_options(WdcRecompiledFuncs PRIVATE
        -include "${CMAKE_CURRENT_SOURCE_DIR}/src/recomp_compat.h"
        -fno-strict-aliasing -ggdb -Wno-unused-variable
        $<$<COMPILE_LANGUAGE:C>:-Wno-implicit-function-declaration>)
    target_include_directories(WdcRecompiledFuncs PRIVATE
        "${N64MR}/ultramodern/include"
        "${N64MR}/librecomp/include"
        "${N64MR}/N64Recomp/include")
endif()

# Recovered guest functions listed in src/native_functions.h. They keep the ROM's
# separate single-precision multiplies and adds, so forbid fused ones.
set(WDC_RECOVERED_SOURCES src/game_arena.cpp src/game_audio_build.cpp src/game_audio_retire.cpp
    src/game_boot.cpp src/game_camera_follow.cpp src/game_car_details.cpp src/game_car_draw.cpp
    src/game_car_paint.cpp src/game_car_preview.cpp src/game_car_setup.cpp src/game_car_sound.cpp
    src/game_career.cpp src/game_championship.cpp src/game_dispatcher.cpp src/game_drivetrain.cpp
    src/game_frame_blend.cpp src/game_frame_submit.cpp src/game_hud_needle.cpp src/game_input.cpp
    src/game_menu_art.cpp src/game_menu_frame.cpp src/game_menu_lists.cpp src/game_menu_pages.cpp
    src/game_menu_tracks.cpp src/game_pause_menu.cpp src/game_race_frame.cpp src/game_race_hud.cpp
    src/game_race_load.cpp src/game_race_setup.cpp src/game_race_text.cpp src/game_rumble.cpp
    src/game_scene_camera.cpp src/game_scene_layout.cpp src/game_scene_objects.cpp
    src/game_skid_marks.cpp src/game_sound_list.cpp src/game_swap.cpp src/game_text.cpp
    src/game_track_list.cpp src/game_track_section.cpp src/game_wheels.cpp src/game_worker.cpp)
set_source_files_properties(${WDC_RECOVERED_SOURCES} PROPERTIES COMPILE_OPTIONS "-ffp-contract=off")
# Recovered bodies that the automatic ROM oracle checks (cmake/Tests.cmake).
set(WDC_ORACLE_SOURCES src/game_animation.cpp src/game_button_cheats.cpp src/game_cache_hints.cpp
    src/game_camera_aim.cpp src/game_car_contact.cpp src/game_car_faces.cpp src/game_car_forces.cpp
    src/game_car_lamps.cpp src/game_car_model.cpp src/game_car_motion.cpp src/game_car_order.cpp
    src/game_car_parts.cpp src/game_car_placement.cpp src/game_car_step.cpp src/game_career_events.cpp
    src/game_career_garage.cpp src/game_career_progress.cpp src/game_career_races.cpp
    src/game_career_results.cpp src/game_career_setup.cpp src/game_career_state.cpp src/game_cartridge.cpp
    src/game_code_patch.cpp src/game_countdown.cpp src/game_course_objects.cpp src/game_details.cpp
    src/game_details_draw.cpp src/game_details_texts.cpp src/game_display_modes.cpp src/game_driver_path.cpp
    src/game_driver_traffic.cpp src/game_drivers.cpp src/game_driving_line.cpp src/game_engine.cpp
    src/game_fault.cpp src/game_frame_lists.cpp src/game_frame_memory.cpp src/game_frame_rectangles.cpp
    src/game_geometry.cpp src/game_glow.cpp src/game_ground_contact.cpp src/game_ground_probe.cpp
    src/game_heap.cpp src/game_hud_sprites.cpp src/game_idle_thread.cpp src/game_image.cpp
    src/game_inflate.cpp src/game_inflate_blocks.cpp src/game_inflate_codes.cpp src/game_inflate_trees.cpp
    src/game_input_recording.cpp src/game_input_samples.cpp src/game_integrator.cpp src/game_matrix.cpp
    src/game_menu_actions.cpp src/game_menu_band.cpp src/game_menu_band_art.cpp src/game_menu_buttons.cpp
    src/game_menu_labels.cpp src/game_menu_leave.cpp src/game_menu_messages.cpp src/game_menu_open.cpp
    src/game_menu_preview.cpp src/game_menu_scene.cpp src/game_menu_ticker.cpp src/game_menu_titles.cpp
    src/game_menu_transitions.cpp src/game_music_load.cpp src/game_music_player.cpp src/game_name_entry.cpp
    src/game_pads.cpp src/game_pak_buttons.cpp src/game_pak_manager.cpp src/game_pak_open.cpp
    src/game_pak_operations.cpp src/game_pak_page.cpp src/game_pak_prompts.cpp src/game_pak_records.cpp
    src/game_pak_requests.cpp src/game_pause_panel.cpp src/game_polygon_clip.cpp src/game_polygon_draw.cpp
    src/game_polygon_packets.cpp src/game_profiler.cpp src/game_race_after.cpp src/game_race_draw.cpp
    src/game_race_exit.cpp src/game_race_opening.cpp src/game_race_progress.cpp src/game_race_result_pages.cpp
    src/game_race_results.cpp src/game_race_sample.cpp src/game_reflection_draw.cpp src/game_relocation.cpp
    src/game_replay_controls.cpp src/game_replay_run.cpp src/game_rumble_effects.cpp src/game_scene_draw.cpp
    src/game_scene_fog.cpp src/game_scene_points.cpp src/game_scene_sky.cpp src/game_scene_state.cpp
    src/game_screen.cpp src/game_screen_input.cpp src/game_screen_pages.cpp src/game_smoke_draw.cpp
    src/game_software_mixer.cpp src/game_sound_priority.cpp src/game_sound_requests.cpp
    src/game_sound_start.cpp src/game_sound_voices.cpp src/game_steering.cpp src/game_text_fonts.cpp
    src/game_text_glyphs.cpp src/game_threads.cpp src/game_tire_mark_strips.cpp src/game_tire_marks.cpp
    src/game_tires.cpp src/game_track_course.cpp src/game_track_load.cpp src/game_track_map.cpp
    src/game_track_panel.cpp src/game_track_panel_draw.cpp src/game_track_panel_pages.cpp
    src/game_track_panel_settings.cpp src/game_track_reverse.cpp src/game_track_walls.cpp src/game_unpack.cpp
    src/game_vector.cpp src/game_voices.cpp src/game_wall_contact.cpp src/game_wall_window.cpp
    src/guest_math.cpp src/sdk_cache.cpp src/sdk_controller_packets.cpp src/sdk_controllers.cpp
    src/sdk_library.cpp src/sdk_matrix.cpp src/sdk_pak_check.cpp src/sdk_pak_delete.cpp src/sdk_pak_files.cpp
    src/sdk_pak_id.cpp src/sdk_printf.cpp src/sdk_printf_float.cpp src/sdk_scheduling.cpp src/sdk_system.cpp)
set_source_files_properties(${WDC_ORACLE_SOURCES} PROPERTIES COMPILE_OPTIONS "-ffp-contract=off")
set(WDC_SOURCES src/main.cpp src/launch_options.cpp src/register_overlays.cpp src/host.cpp src/game_camera.cpp src/game_projection.cpp src/game_depth_sort.cpp src/game_hud.cpp src/game_visibility.cpp src/game_framerate.cpp src/game_audio.cpp src/game_driving.cpp src/game_cheats.cpp src/game_cheat_camera.cpp src/game_warp.cpp src/game_laps.cpp
    src/game_grid.cpp src/game_scenario.cpp ${WDC_RECOVERED_SOURCES} ${WDC_ORACLE_SOURCES}
    src/race_display.cpp src/race_motion.cpp src/render_statistics.cpp src/perf_metrics.cpp src/race_telemetry.cpp src/race_rules.cpp src/game_tuning.cpp
    src/game_race_config.cpp src/game_camera_modern.cpp src/track_joins.cpp src/game_track_seams.cpp src/boss_rsp.cpp src/boss_native.cpp src/boss_kernels.cpp src/boss_events.cpp src/boss_capture.cpp
    src/audio_ai.cpp src/audio_dma.cpp src/controller_pak.cpp src/rumble.cpp src/haptics_modern.cpp src/haptics_telemetry.cpp src/wheel_ffb.cpp src/savestate.cpp src/photo_mode.cpp src/game_photo_mode.cpp src/replay_director.cpp src/game_replay_director.cpp
    src/graphics_config.cpp src/ghost_format.cpp src/ghost_verifier.cpp src/native_saves.cpp src/game_native_saves.cpp
    src/game_menu_modern.cpp src/game_menu_extras.cpp src/race_hub.cpp src/scenario_host.cpp
    src/netplay.cpp src/netplay_protocol.cpp src/netplay_rollback.cpp src/netplay_session.cpp src/netplay_socket.cpp src/game_netplay.cpp)
# The recovered instructions round each operation before the next one uses it.
set_source_files_properties(src/game_projection.cpp PROPERTIES COMPILE_OPTIONS "-ffp-contract=off")
# An online race must come out the same on every computer.
set_source_files_properties(src/game_driving.cpp src/game_tuning.cpp src/race_rules.cpp src/game_netplay.cpp PROPERTIES COMPILE_OPTIONS "-ffp-contract=off")
# Generated BOSS is one object library shared by the player and the offline
# wdc_boss_bench replay tool. boss_dma.h routes its RDRAM writes through the
# capture journal in boss_rsp.cpp.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/aspMain.cpp")
    add_library(WdcBoss OBJECT src/aspMain.cpp)
    target_compile_options(WdcBoss PRIVATE -fno-strict-aliasing -ggdb
        -include "${WDC_BOSS_DMA_INCLUDE}")
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "AMD64|amd64|x86_64")
        target_compile_options(WdcBoss PRIVATE -msse4.1)
    endif()
    target_include_directories(WdcBoss PRIVATE
        "${N64MR}/ultramodern/include"
        "${N64MR}/librecomp/include"
        "${N64MR}/N64Recomp/include")
    list(APPEND WDC_SOURCES $<TARGET_OBJECTS:WdcBoss>)
endif()

if(ANDROID)
    add_library(worlddriverchampionship_modern SHARED ${WDC_SOURCES})
    set_target_properties(worlddriverchampionship_modern PROPERTIES OUTPUT_NAME main)
elseif(WIN32 AND NOT WDC_HEADLESS)
    add_executable(worlddriverchampionship_modern WIN32 ${WDC_SOURCES} src/windows_launch.cpp)
    target_link_libraries(worlddriverchampionship_modern PRIVATE shell32 user32)
else()
    add_executable(worlddriverchampionship_modern ${WDC_SOURCES})
endif()

target_compile_options(worlddriverchampionship_modern PRIVATE -fno-strict-aliasing -ggdb)
target_compile_definitions(worlddriverchampionship_modern PRIVATE WDC_VERSION="${PROJECT_VERSION}")
target_include_directories(worlddriverchampionship_modern PRIVATE
    "${N64MR}/ultramodern/include"
    "${N64MR}/librecomp/include"
    "${N64MR}/N64Recomp/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/RecompiledFuncs")
if(TARGET WdcRecompiledFuncs)
    target_link_libraries(worlddriverchampionship_modern PRIVATE WdcRecompiledFuncs)
endif()
target_link_libraries(worlddriverchampionship_modern PRIVATE
    librecomp ultramodern Threads::Threads)
if(WIN32)
    target_link_libraries(worlddriverchampionship_modern PRIVATE ws2_32) # src/netplay_socket.cpp
endif()
if(WDC_HEADLESS)
    target_sources(worlddriverchampionship_modern PRIVATE src/audio_config.cpp)
    # The same program under the name that makes it check a ghost (src/ghost_verifier.h).
    add_custom_command(TARGET worlddriverchampionship_modern POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:worlddriverchampionship_modern>"
            "$<TARGET_FILE_DIR:worlddriverchampionship_modern>/wdc_verify_ghost${CMAKE_EXECUTABLE_SUFFIX}"
        VERBATIM)
else()
    target_link_libraries(worlddriverchampionship_modern PRIVATE rt64)
    if(NOT ANDROID)
        target_link_libraries(worlddriverchampionship_modern PRIVATE nfd)
    endif()
    target_sources(worlddriverchampionship_modern PRIVATE src/renderer.cpp src/audio.cpp src/game_audio_modern.cpp ${WDC_AUDIO_SOURCES}
        src/texture_packs.cpp src/asset_mesh_loader.cpp src/mod_manager.cpp src/mod_packs.cpp src/experience_preset.cpp src/graphics_window.cpp src/rdp_capture.cpp)
    if(MINGW)
        target_sources(worlddriverchampionship_modern PRIVATE src/mingw_guids.cpp)
    endif()
    target_include_directories(worlddriverchampionship_modern PRIVATE ${WDC_AUDIO_INCLUDES} lib/rt64/src
        lib/rt64/src/contrib/hlslpp/include lib/rt64/src/contrib
        lib/rt64/src/contrib/nativefiledialog-extended/src/include ${SDL2_INCLUDE_DIRS})
    target_compile_definitions(worlddriverchampionship_modern PRIVATE WDC_PLAYER=1 SDL_MAIN_HANDLED NOMINMAX)
    target_link_libraries(worlddriverchampionship_modern PRIVATE ${SDL2_LIBRARIES} ${WDC_HTTP_LIBRARIES})
    target_sources(worlddriverchampionship_modern PRIVATE src/leaderboard_client.cpp src/http_client.cpp)
    if(NOT ANDROID)
        find_package(Git QUIET)
        set(WDC_BUILD_REVISION_HEADER "${CMAKE_CURRENT_BINARY_DIR}/wdc_build_revision.h")
        add_custom_target(wdc_build_revision
            COMMAND "${CMAKE_COMMAND}" "-DGIT=${GIT_EXECUTABLE}" "-DROOT=${CMAKE_CURRENT_SOURCE_DIR}"
                "-DOUTPUT=${WDC_BUILD_REVISION_HEADER}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/BuildRevision.cmake"
            BYPRODUCTS "${WDC_BUILD_REVISION_HEADER}"
            VERBATIM)
        add_dependencies(worlddriverchampionship_modern wdc_build_revision)
        target_sources(worlddriverchampionship_modern PRIVATE src/launch_record.cpp)
        target_include_directories(worlddriverchampionship_modern PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
    endif()
    if(WIN32)
        # Application icon. MinGW ld has no resource compiler, so windres turns
        # src/wdc_icon.rc into an object linked into the executable.
        find_program(WDC_WINDRES_EXECUTABLE NAMES windres REQUIRED)
        set(WDC_WINDOWS_RESOURCES_OBJ ${CMAKE_CURRENT_BINARY_DIR}/wdc_resources.rc.o)
        add_custom_command(OUTPUT ${WDC_WINDOWS_RESOURCES_OBJ}
            COMMAND ${WDC_WINDRES_EXECUTABLE}
                -I ${CMAKE_CURRENT_SOURCE_DIR}/src
                -I ${CMAKE_CURRENT_SOURCE_DIR}/assets
                -O coff -o ${WDC_WINDOWS_RESOURCES_OBJ}
                ${CMAKE_CURRENT_SOURCE_DIR}/src/wdc_icon.rc
            DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/wdc_icon.rc
                    ${CMAKE_CURRENT_SOURCE_DIR}/assets/wdc-temp-logo.ico
            COMMENT "Embedding the application icon")
        target_sources(worlddriverchampionship_modern PRIVATE ${WDC_WINDOWS_RESOURCES_OBJ})

        foreach(dll dxcompiler dxil)
            add_custom_command(TARGET worlddriverchampionship_modern POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${CMAKE_CURRENT_SOURCE_DIR}/lib/rt64/src/contrib/dxc/bin/x64/${dll}.dll"
                    "$<TARGET_FILE_DIR:worlddriverchampionship_modern>")
        endforeach()
        add_custom_command(TARGET worlddriverchampionship_modern POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${SDL2_WIN32_DEPS}/lib/x64/SDL2.dll"
                "$<TARGET_FILE_DIR:worlddriverchampionship_modern>")
        if(MINGW)
            get_filename_component(WDC_COMPILER_DIR "${CMAKE_CXX_COMPILER}" DIRECTORY)
            foreach(dll libgcc_s_seh-1 libstdc++-6 libwinpthread-1)
                add_custom_command(TARGET worlddriverchampionship_modern POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${WDC_COMPILER_DIR}/${dll}.dll"
                        "$<TARGET_FILE_DIR:worlddriverchampionship_modern>")
            endforeach()
        endif()
    endif()
endif()

if(WDC_ENABLE_FRONTEND AND NOT WDC_HEADLESS)
    include(cmake/Frontend.cmake)
else()
    target_sources(worlddriverchampionship_modern PRIVATE src/render3d_none.cpp)
endif()

# Offline BOSS task replay benchmark and profiler; see tools/boss/README.md.
if(TARGET WdcBoss AND NOT ANDROID)
    add_executable(wdc_boss_bench tools/boss/boss_bench.cpp src/boss_rsp.cpp src/boss_native.cpp src/boss_kernels.cpp src/boss_capture.cpp
        "${N64MR}/librecomp/src/rsp.cpp" $<TARGET_OBJECTS:WdcBoss>)
    target_include_directories(wdc_boss_bench PRIVATE src
        "${N64MR}/ultramodern/include"
        "${N64MR}/librecomp/include"
        "${N64MR}/librecomp/include/librecomp"
        "${N64MR}/N64Recomp/include")
    target_compile_options(wdc_boss_bench PRIVATE -fno-strict-aliasing -ggdb)
    target_link_libraries(wdc_boss_bench PRIVATE Threads::Threads)
endif()

include(cmake/Tests.cmake)
