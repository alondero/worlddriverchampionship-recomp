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
            DEPENDS "${source}" "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/postfx.hlsli" file_to_c
            VERBATIM)
        target_sources(wdc_postfx PRIVATE "${out}.${suffix}.c")
    endforeach()
endfunction()
wdc_postfx_shader(postfx_vs postfx_vs vs_6_3 VSMain)
wdc_postfx_shader(postfx_bright postfx_bloom ps_6_3 PSMain -D BLOOM_BRIGHT)
wdc_postfx_shader(postfx_down postfx_bloom ps_6_3 PSMain -D BLOOM_DOWN)
wdc_postfx_shader(postfx_up postfx_bloom ps_6_3 PSMain -D BLOOM_UP)
wdc_postfx_shader(postfx_final postfx_final ps_6_3 PSMain)
