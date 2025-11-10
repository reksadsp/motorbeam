# The following lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.22)
set(CMAKE_C_COMPILER gcc)
set(CMAKE_CXX_COMPILER g++)
# Ensure ESP_PLATFORM is not defined for VST3 builds
add_compile_definitions(UNDEF_ESP_PLATFORM)
add_compile_options(-UESP_PLATFORM)
project(afk VERSION 0.0.0)
set(CMAKE_CXX_STANDARD 20)
add_compile_definitions(DEVELOPMENT=1)

# Source files configuration
set(DSP_DIR ${CMAKE_SOURCE_DIR}/dsp)
set(GUI_DIR ${CMAKE_SOURCE_DIR}/gui)
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/imgui)
set(VST3_SDK_DIR "${CMAKE_SOURCE_DIR}/vst3sdk")

# Binary files configuration
add_subdirectory(${VST3_SDK_DIR} vst3sdk_build)

# Only add our plugin components if BUILD_PLUGIN is enabled
if(BUILD_PLUGIN)

    add_subdirectory(${CMAKE_SOURCE_DIR}/dsp dsp_build)

    # Only add GUI subdirectory if USE_IMGUI is enabled
    if(USE_IMGUI)
        add_subdirectory(${CMAKE_SOURCE_DIR}/gui gui_build)
    endif()

    # Create the afk library
    add_library(afk 
        MODULE
            ${DSP_DIR}/factory.cpp
            ${DSP_DIR}/fxobjects.cpp
            ${DSP_DIR}/afk_processor.cpp
            ${DSP_DIR}/afk_controller.cpp
            ${DSP_DIR}/include/fxobjects.h
            ${DSP_DIR}/include/afk_mixer.h
            ${DSP_DIR}/include/afk_sampler.h
            ${DSP_DIR}/include/afk_pcm.h
            ${DSP_DIR}/include/afk_voice.h
            ${DSP_DIR}/include/afk_processor.h
            ${DSP_DIR}/include/afk_controller.h
            ${DSP_DIR}/include/afk_noise.h
            ${DSP_DIR}/include/afk_envelope.h
            ${DSP_DIR}/include/afk_oscillator.h
            ${DSP_DIR}/include/afk_types.h
            ${DSP_DIR}/ressources/oscillatorTables.cpp
            ${DSP_DIR}/ressources/filtercoefTables.cpp
            ${DSP_DIR}/ressources/transientTables.cpp
            ${DSP_DIR}/include/version.h
        )

    if(USE_IMGUI)
        list(APPEND AFK_SOURCES ${GUI_DIR}/main.cpp)
    endif()

    # Configure target properties and includes only if building plugin
    set_target_properties(afk PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        POSITION_INDEPENDENT_CODE ON
        OUTPUT_NAME "afk"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    )

    target_include_directories(afk PUBLIC
        ${SDK_ROOT}
        ${SDK_ROOT}/base
        ${SDK_ROOT}/pluginterfaces
        ${SDK_ROOT}/public.sdk
        ${SDK_ROOT}/public.sdk/source
        ${SDK_ROOT}/public.sdk/source/main
        ${CMAKE_SOURCE_DIR}/dsp
    )

    # Include GUI directory if USE_IMGUI is enabled
    if(USE_IMGUI)
        target_include_directories(afk PUBLIC 
            ${CMAKE_SOURCE_DIR}/imgui
            ${CMAKE_SOURCE_DIR}/gui)
    endif()

    # Find required packages
    find_package(PkgConfig REQUIRED)
    if (USE_IMGUI)
        pkg_check_modules(SDL3 REQUIRED IMPORTED_TARGET sdl3)
        pkg_check_modules(OPENGL REQUIRED IMPORTED_TARGET gl)
    endif()
    pkg_check_modules(SNDFILE REQUIRED IMPORTED_TARGET sndfile)

    # Link libraries
    target_link_libraries(afk PRIVATE
        PkgConfig::SNDFILE
        pluginterfaces
        sdk_common
        base
        sdk
        dsp_lib
        pthread
        dl
    )

    # Link GUI library if USE_IMGUI is enabled
    if(USE_IMGUI)
        target_link_libraries(afk PRIVATE 
            PkgConfig::SDL3
            PkgConfig::OPENGL
            gui_lib)
    endif()

    # Set up VST3 plugin bundle directories
    set(VST3_PLUGIN_DIR "${CMAKE_BINARY_DIR}/afk.vst3")
    set(VST3_PLUGIN_CONTENTS_DIR "${VST3_PLUGIN_DIR}/Contents")
    set(VST3_PLUGIN_RESOURCES_DIR "${VST3_PLUGIN_CONTENTS_DIR}/Resources")
    set(VST3_PLUGIN_BINARY_DIR "${VST3_PLUGIN_CONTENTS_DIR}/x86_64-linux")
    set(PLUGIN_SO_NAME "afk.so")
    # Create VST3 bundle directories
    add_custom_command(TARGET afk POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${VST3_PLUGIN_DIR}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${VST3_PLUGIN_CONTENTS_DIR}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${VST3_PLUGIN_RESOURCES_DIR}"
        COMMAND ${CMAKE_COMMAND} -E make_directory "${VST3_PLUGIN_BINARY_DIR}"
        COMMENT "Creating VST3 bundle directories"
        )
    # Copy the plugin binary
    add_custom_command(TARGET afk POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_BINARY_DIR}/lib/libafk.so" "${VST3_PLUGIN_BINARY_DIR}/${PLUGIN_SO_NAME}"
        COMMENT "Copying plugin binary to VST3 bundle"
    )
endif()