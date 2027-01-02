# The picture effects of src/postfx.h with their shaders, which every build
# compiles: SPIR-V for Vulkan, and DXIL for Direct3D on Windows. An error in a
# shader fails the build.
set(WDC_DXC_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/lib/rt64/src/contrib/dxc")
if(ANDROID)
    set(WDC_DXC "${WDC_HOST_DXC}")
elseif(WIN32)
    set(WDC_DXC "${WDC_DXC_ROOT}/bin/x64/dxc.exe")
else()
    set(WDC_DXC ${CMAKE_COMMAND} -E env "LD_LIBRARY_PATH=${WDC_DXC_ROOT}/lib/x64" "${WDC_DXC_ROOT}/bin/x64/dxc-linux")
endif()
add_library(wdc_postfx STATIC src/postfx.cpp src/picture_export_gpu.cpp)
target_include_directories(wdc_postfx PRIVATE src "${CMAKE_BINARY_DIR}/postfx" lib/rt64/src lib/rt64/src/contrib
    lib/rt64/src/contrib/hlslpp/include)
target_link_libraries(wdc_postfx PRIVATE rt64)
set(WDC_SHADER_TARGET wdc_postfx)
set(WDC_SHADER_INCLUDES postfx.hlsli)
function(wdc_postfx_shader NAME SOURCE PROFILE ENTRY)
    set(out "${CMAKE_BINARY_DIR}/postfx/shaders/${NAME}.hlsl")
    set(source "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/${SOURCE}.hlsl")
    set(kinds SPIRV)
    if(WIN32)
        list(APPEND kinds DXIL)
    endif()
    foreach(kind ${kinds})
        string(TOLOWER ${kind} suffix)
        set(flags "-Wno-ignored-attributes")
        if(kind STREQUAL "SPIRV")
            set(flags -spirv -fspv-target-env=vulkan1.0 -fvk-use-dx-layout)
            if(ENTRY STREQUAL "VSMain")
                list(APPEND flags -fvk-invert-y)
            endif()
        endif()
        add_custom_command(OUTPUT "${out}.${suffix}.c" "${out}.${suffix}.h"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/postfx/shaders"
            COMMAND ${WDC_DXC} ${flags} -T ${PROFILE} -E ${ENTRY} ${ARGN} "${source}" -Fo "${out}.${suffix}.bin"
            COMMAND file_to_c "${out}.${suffix}.bin" ${NAME}Blob${kind} "${out}.${suffix}.c" "${out}.${suffix}.h"
            DEPENDS "${source}" "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/${WDC_SHADER_INCLUDES}" file_to_c
            VERBATIM)
        target_sources(${WDC_SHADER_TARGET} PRIVATE "${out}.${suffix}.c")
    endforeach()
endfunction()
wdc_postfx_shader(postfx_vs postfx_vs vs_6_3 VSMain)
wdc_postfx_shader(postfx_bright postfx_bloom ps_6_3 PSMain -D BLOOM_BRIGHT)
wdc_postfx_shader(postfx_down postfx_bloom ps_6_3 PSMain -D BLOOM_DOWN)
wdc_postfx_shader(postfx_up postfx_bloom ps_6_3 PSMain -D BLOOM_UP)
wdc_postfx_shader(postfx_final postfx_final ps_6_3 PSMain)

# The native renderer of src/render3d.h. render3d_shaders.h is written from this
# list, so a shader is named in one place.
add_library(wdc_render3d STATIC src/render3d_gpu.cpp src/render3d_scene.cpp src/render3d_texture.cpp src/render3d_dds.cpp)
target_include_directories(wdc_render3d PRIVATE src "${CMAKE_BINARY_DIR}/postfx" lib/rt64/src lib/rt64/src/contrib
    lib/rt64/src/contrib/hlslpp/include)
target_link_libraries(wdc_render3d PRIVATE rt64)
set(WDC_SHADER_TARGET wdc_render3d)
set(WDC_SHADER_INCLUDES render3d.hlsli)
set(render3d_names "")
macro(wdc_render3d_shader NAME SOURCE PROFILE ENTRY)
    wdc_postfx_shader(${NAME} ${SOURCE} ${PROFILE} ${ENTRY} ${ARGN})
    list(APPEND render3d_names ${NAME})
endmacro()
wdc_render3d_shader(render3d_mesh_vs render3d_mesh vs_6_3 VSMain)
wdc_render3d_shader(render3d_mesh_ps render3d_mesh ps_6_3 PSMain)
wdc_render3d_shader(render3d_mirror_ps render3d_mesh ps_6_3 PSMain -D SURROUNDINGS)
wdc_render3d_shader(render3d_depth_vs render3d_mesh vs_6_3 VSMain -D DEPTH_ONLY)
wdc_render3d_shader(render3d_caster_vs render3d_mesh vs_6_3 VSMain -D DEPTH_ONLY -D CASTER)
wdc_render3d_shader(render3d_depth_ps render3d_mesh ps_6_3 PSMain -D DEPTH_ONLY)
wdc_render3d_shader(render3d_sprite_vs render3d_sprite vs_6_3 VSMain)
wdc_render3d_shader(render3d_sprite_ps render3d_sprite ps_6_3 PSMain)
wdc_render3d_shader(render3d_screen_vs render3d_screen vs_6_3 VSMain -D VERTEX)
wdc_render3d_shader(render3d_occlusion_ps render3d_screen ps_6_3 PSMain -D OCCLUSION)
wdc_render3d_shader(render3d_occlusion_blur_ps render3d_screen ps_6_3 PSMain -D OCCLUSION_BLUR)
wdc_render3d_shader(render3d_resolve_ps render3d_screen ps_6_3 PSMain -D RESOLVE)
wdc_render3d_shader(render3d_resolve_many_ps render3d_screen ps_6_3 PSMain -D RESOLVE -D MANY)
wdc_render3d_shader(render3d_bloom_down_ps render3d_screen ps_6_3 PSMain -D BLOOM_DOWN)
wdc_render3d_shader(render3d_bloom_up_ps render3d_screen ps_6_3 PSMain -D BLOOM_UP)
wdc_render3d_shader(render3d_cube_ps render3d_screen ps_6_3 PSMain -D CUBE)
wdc_render3d_shader(render3d_final_ps render3d_screen ps_6_3 PSMain -D FINAL)
set(render3d_includes "")
set(render3d_spirv "")
set(render3d_dxil "")
foreach(name ${render3d_names})
    string(APPEND render3d_includes "#include \"shaders/${name}.hlsl.spirv.h\"\n")
    string(APPEND render3d_spirv "    if (spirv && name == \"${name}\") return {${name}BlobSPIRV, sizeof(${name}BlobSPIRV)};\n")
    if(WIN32)
        string(APPEND render3d_includes "#include \"shaders/${name}.hlsl.dxil.h\"\n")
        string(APPEND render3d_dxil "    if (!spirv && name == \"${name}\") return {${name}BlobDXIL, sizeof(${name}BlobDXIL)};\n")
    endif()
endforeach()
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/postfx/render3d_shaders.h" CONTENT
"// Written by cmake/PostFx.cmake.
#pragma once
#include <stdexcept>
#include <string>
${render3d_includes}
struct ShaderCode { const void* data; size_t size; };
inline ShaderCode shader_code(const std::string& name, bool spirv) {
${render3d_spirv}${render3d_dxil}    throw std::runtime_error(\"no shader \" + name);
}
" @ONLY)
