# The settings overlay shares RT64's presentation framebuffer. The port keeps
# graphics persistence/window changes on SDL's main thread.
set(WDC_DXC_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/lib/rt64/src/contrib/dxc")
if(ANDROID)
    set(DXC "${WDC_HOST_DXC}")
elseif(WIN32)
    set(DXC "${WDC_DXC_ROOT}/bin/x64/dxc.exe")
else()
    set(DXC "LD_LIBRARY_PATH=${WDC_DXC_ROOT}/lib/x64" "${WDC_DXC_ROOT}/bin/x64/dxc-linux")
endif()
set(DXC_COMMON_OPTS "-I${CMAKE_CURRENT_SOURCE_DIR}/lib/rt64/src")
set(DXC_DXIL_OPTS "-Wno-ignored-attributes")
set(DXC_SPV_OPTS "-spirv" "-fspv-target-env=vulkan1.0" "-fvk-use-dx-layout")
set(DXC_PS_OPTS "${DXC_COMMON_OPTS}" "-E" "PSMain" "-T" "ps_6_3")
set(DXC_VS_OPTS "${DXC_COMMON_OPTS}" "-E" "VSMain" "-T" "vs_6_3" "-fvk-invert-y")
set(RECOMP_FRONTEND_N64MODERNRUNTIME_PATH "${N64MR}" CACHE PATH "" FORCE)
set(RECOMP_FRONTEND_RT64_PATH "${CMAKE_CURRENT_SOURCE_DIR}/lib/rt64" CACHE PATH "" FORCE)
if(ANDROID)
    set(sdl2_SOURCE_DIR "${WDC_ANDROID_DEPS}/SDL")
else()
    set(sdl2_SOURCE_DIR "${SDL2_WIN32_DEPS}")
endif()
add_subdirectory(lib/RecompFrontend)

target_link_libraries(recompui PUBLIC recompinput rt64)
target_link_libraries(recompinput PUBLIC recompui)
foreach(frontend_target recompui recompinput rmlui_core rmlui_debugger)
    if(TARGET ${frontend_target} AND NOT MSVC)
        target_compile_options(${frontend_target} PRIVATE
            "$<$<COMPILE_LANGUAGE:CXX>:-include>"
            "$<$<COMPILE_LANGUAGE:CXX>:cstdint>")
    endif()
    if(TARGET ${frontend_target})
        target_include_directories(${frontend_target} PRIVATE ${SDL2_INCLUDE_DIRS})
    endif()
endforeach()
include(cmake/PostFx.cmake)
target_link_libraries(worlddriverchampionship_modern PRIVATE recompui recompinput wdc_postfx wdc_render3d)
target_sources(worlddriverchampionship_modern PRIVATE src/render3d.cpp src/render3d_extract.cpp src/render3d_mods.cpp src/render3d_packs.cpp src/game_vfx.cpp src/vfx_particles.cpp src/vfx_rain.cpp)
target_compile_definitions(worlddriverchampionship_modern PRIVATE WDC_ENABLE_FRONTEND=1)
target_include_directories(worlddriverchampionship_modern PRIVATE src)
target_sources(worlddriverchampionship_modern PRIVATE src/ui/frontend.cpp src/ui/frontend_settings.cpp src/ui/settings_page.cpp src/ui/garage_page.cpp src/ui/hub_page.cpp src/ui/online_page.cpp src/ui/mods_page.cpp src/ui/saves_page.cpp src/ui/leaderboard_page.cpp src/ui/sdl_host.cpp src/ui/input.cpp src/ui/wheel_device.cpp src/ui/wheel_page.cpp
    src/ui/canvas.cpp src/ui/course_map.cpp src/ui/online_overlay.cpp src/ui/overlay.cpp src/ui/perf_overlay.cpp src/ui/race_hud.cpp
    src/ui/camera_input.cpp src/ui/photo_panel.cpp src/ui/replay_bar.cpp src/picture_export.cpp)

add_custom_command(TARGET worlddriverchampionship_modern POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/frontend"
        "$<TARGET_FILE_DIR:worlddriverchampionship_modern>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/lib/RecompFrontend/recompui/lib/RmlUi/Samples/assets/LatoLatin-Regular.ttf"
        "${CMAKE_CURRENT_SOURCE_DIR}/lib/RecompFrontend/recompui/lib/RmlUi/Samples/assets/LatoLatin-Bold.ttf"
        "$<TARGET_FILE_DIR:worlddriverchampionship_modern>/assets")
if(WIN32)
    target_link_libraries(worlddriverchampionship_modern PRIVATE shell32)
    add_custom_command(TARGET worlddriverchampionship_modern POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/lib/RecompFrontend/recompui/lib/freetype-windows-binaries/release dll/win64/freetype.dll"
            "$<TARGET_FILE_DIR:worlddriverchampionship_modern>")
elseif(NOT ANDROID)
    target_link_libraries(recompui PRIVATE SDL2::SDL2)
endif()

if(BUILD_TESTING)
    add_executable(wdc_input_tests tests/test_input.cpp src/ui/input.cpp src/ui/camera_input.cpp src/ui/replay_bar.cpp src/ui/canvas.cpp src/photo_mode.cpp src/replay_director.cpp src/race_telemetry.cpp src/perf_metrics.cpp src/game_driving.cpp src/rumble.cpp
        src/ui/frontend_settings.cpp src/ui/settings_page.cpp src/ui/garage_page.cpp src/ui/hub_page.cpp src/ui/online_page.cpp src/netplay.cpp src/netplay_protocol.cpp src/netplay_rollback.cpp src/netplay_session.cpp src/netplay_socket.cpp src/ui/mods_page.cpp src/ui/saves_page.cpp src/ui/leaderboard_page.cpp src/ui/wheel_page.cpp src/ui/wheel_device.cpp src/wheel_ffb.cpp src/haptics_modern.cpp src/native_saves.cpp src/leaderboard_client.cpp src/http_client.cpp src/ghost_format.cpp src/graphics_config.cpp src/game_menu_modern.cpp src/race_hub.cpp ${WDC_AUDIO_SOURCES} src/texture_packs.cpp src/mod_manager.cpp src/mod_packs.cpp src/experience_preset.cpp src/race_rules.cpp src/game_tuning.cpp src/game_race_config.cpp
        src/game_visibility.cpp src/game_framerate.cpp src/game_laps.cpp src/game_cheats.cpp src/game_grid.cpp)
    add_executable(wdc_frontend_settings_tests tests/test_frontend_settings.cpp
        src/ui/frontend_settings.cpp src/ui/settings_page.cpp src/ui/garage_page.cpp src/ui/hub_page.cpp src/ui/online_page.cpp src/netplay.cpp src/netplay_protocol.cpp src/netplay_rollback.cpp src/netplay_session.cpp src/netplay_socket.cpp src/ui/mods_page.cpp src/ui/saves_page.cpp src/ui/leaderboard_page.cpp src/ui/wheel_page.cpp src/ui/wheel_device.cpp src/wheel_ffb.cpp src/haptics_modern.cpp src/native_saves.cpp src/leaderboard_client.cpp src/http_client.cpp src/ghost_format.cpp src/graphics_config.cpp src/game_menu_modern.cpp src/race_hub.cpp ${WDC_AUDIO_SOURCES} src/texture_packs.cpp src/mod_manager.cpp src/mod_packs.cpp src/experience_preset.cpp src/race_rules.cpp src/game_tuning.cpp src/game_race_config.cpp
        src/game_visibility.cpp src/game_framerate.cpp src/game_laps.cpp src/game_cheats.cpp src/game_grid.cpp)
    target_include_directories(wdc_frontend_settings_tests PRIVATE src ${WDC_AUDIO_INCLUDES} ${SDL2_INCLUDE_DIRS})
    target_compile_definitions(wdc_frontend_settings_tests PRIVATE WDC_ENABLE_FRONTEND=1 SDL_MAIN_HANDLED NOMINMAX)
    target_link_libraries(wdc_frontend_settings_tests PRIVATE recompui recompinput librecomp ultramodern rt64 Threads::Threads ${SDL2_LIBRARIES} ${WDC_HTTP_LIBRARIES})
    target_include_directories(wdc_input_tests PRIVATE src ${WDC_AUDIO_INCLUDES} ${SDL2_INCLUDE_DIRS})
    target_compile_definitions(wdc_input_tests PRIVATE WDC_ENABLE_FRONTEND=1 SDL_MAIN_HANDLED NOMINMAX)
    target_link_libraries(wdc_input_tests PRIVATE recompui recompinput librecomp ultramodern rt64 Threads::Threads ${SDL2_LIBRARIES} ${WDC_HTTP_LIBRARIES})
    if(WIN32)
        target_link_libraries(wdc_frontend_settings_tests PRIVATE shell32 ws2_32)
        target_link_libraries(wdc_input_tests PRIVATE shell32 ws2_32)
        if(MINGW)
            target_sources(wdc_frontend_settings_tests PRIVATE src/mingw_guids.cpp)
            target_sources(wdc_input_tests PRIVATE src/mingw_guids.cpp)
        endif()
    endif()
    if(WIN32 OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_executable(wdc_postfx_gpu_tests tests/test_postfx_gpu.cpp)
        if(MINGW)
            target_sources(wdc_postfx_gpu_tests PRIVATE src/mingw_guids.cpp)
        endif()
        target_compile_definitions(wdc_postfx_gpu_tests PRIVATE SDL_MAIN_HANDLED NOMINMAX)
        target_include_directories(wdc_postfx_gpu_tests PRIVATE src lib/rt64/src
            lib/rt64/src/contrib/hlslpp/include lib/rt64/src/contrib
            lib/rt64/src/contrib/nativefiledialog-extended/src/include ${SDL2_INCLUDE_DIRS})
        target_link_libraries(wdc_postfx_gpu_tests PRIVATE wdc_postfx rt64 nfd ${SDL2_LIBRARIES})
        add_executable(wdc_render3d_gpu_tests tests/test_render3d_gpu.cpp)
        if(MINGW)
            target_sources(wdc_render3d_gpu_tests PRIVATE src/mingw_guids.cpp)
        endif()
        target_compile_definitions(wdc_render3d_gpu_tests PRIVATE SDL_MAIN_HANDLED NOMINMAX)
        target_include_directories(wdc_render3d_gpu_tests PRIVATE src lib/rt64/src
            lib/rt64/src/contrib/hlslpp/include lib/rt64/src/contrib
            lib/rt64/src/contrib/nativefiledialog-extended/src/include ${SDL2_INCLUDE_DIRS})
        target_link_libraries(wdc_render3d_gpu_tests PRIVATE wdc_render3d rt64 nfd ${SDL2_LIBRARIES})
        add_executable(wdc_render3d_gltf_tests tests/test_render3d_gltf.cpp src/render3d_mods.cpp src/asset_mesh_loader.cpp src/mod_manager.cpp src/game_tuning.cpp)
        if(MINGW)
            target_sources(wdc_render3d_gltf_tests PRIVATE src/mingw_guids.cpp)
        endif()
        target_compile_definitions(wdc_render3d_gltf_tests PRIVATE SDL_MAIN_HANDLED NOMINMAX)
        target_include_directories(wdc_render3d_gltf_tests PRIVATE src lib/rt64/src
            lib/rt64/src/contrib/hlslpp/include lib/rt64/src/contrib
            lib/rt64/src/contrib/nativefiledialog-extended/src/include ${SDL2_INCLUDE_DIRS})
        target_link_libraries(wdc_render3d_gltf_tests PRIVATE wdc_render3d rt64 nfd ${SDL2_LIBRARIES})
        foreach(case parts car prop files)
            add_test(NAME wdc_render3d_gltf_${case} COMMAND wdc_render3d_gltf_tests ${case})
            set_tests_properties(wdc_render3d_gltf_${case} PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
        endforeach()
        foreach(case depth shadow headlight fresnel occlusion overlay wet sprites)
            add_test(NAME wdc_render3d_gpu_${case} COMMAND wdc_render3d_gpu_tests ${case})
            set_tests_properties(wdc_render3d_gpu_${case} PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
        endforeach()
        foreach(case bloom tone blur identity sharpen)
            add_test(NAME wdc_postfx_gpu_${case} COMMAND wdc_postfx_gpu_tests ${case})
            set_tests_properties(wdc_postfx_gpu_${case} PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 120)
        endforeach()
    endif()
    add_test(NAME wdc_frontend_settings COMMAND wdc_frontend_settings_tests)
    add_test(NAME wdc_input COMMAND wdc_input_tests)
    set_tests_properties(wdc_input PROPERTIES TIMEOUT 30)
endif()
