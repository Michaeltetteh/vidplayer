set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
cmake_minimum_required(VERSION 3.22)

project(vidplayer VERSION 1.0 LANGUAGES C CXX)

if(MSVC)
set(FFMPEG_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/lib/FFmpeg/ffmpeg")
endif()

set(CMAKE_CXX_STANDARD          17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS        OFF)

# Build type default (single-config generators) 
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING
        "Build type: Debug | Release | RelWithDebInfo | MinSizeRel" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY
        STRINGS "Debug" "Release" "RelWithDebInfo" "MinSizeRel")
endif()

include(FetchContent)

# Third-party: GLFW 
set(GLFW_BUILD_EXAMPLES OFF CACHE INTERNAL "")
set(GLFW_BUILD_TESTS    OFF CACHE INTERNAL "")
set(GLFW_BUILD_DOCS     OFF CACHE INTERNAL "")
set(GLFW_INSTALL        OFF CACHE INTERNAL "")
FetchContent_Declare(glfw
    GIT_REPOSITORY "https://github.com/glfw/glfw"
    GIT_TAG        "3.3.8"
    GIT_SHALLOW    ON
)

# Third-party: GLM
FetchContent_Declare(glm
    GIT_REPOSITORY "https://github.com/Michaeltetteh/glm"
    GIT_TAG        "0.9.9.8"
    GIT_SHALLOW    ON
)

FetchContent_MakeAvailable(glfw glm)

# OpenGl
find_package(OpenGL REQUIRED)

# miniaudio
set(MINIAUDIO_HEADER "${CMAKE_CURRENT_SOURCE_DIR}/lib/miniaudio/miniaudio.h")
if(NOT EXISTS "${MINIAUDIO_HEADER}")
    message(STATUS "Downloading miniaudio.h...")
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/lib/miniaudio")
    file(DOWNLOAD
        "https://raw.githubusercontent.com/mackron/miniaudio/0.11.21/miniaudio.h"
        "${MINIAUDIO_HEADER}"
        SHOW_PROGRESS
        STATUS _dl_status
    )
    list(GET _dl_status 0 _dl_code)
    if(NOT _dl_code EQUAL 0)
        message(FATAL_ERROR "Failed to download miniaudio.h: ${_dl_status}")
    endif()
endif()

add_subdirectory(lib)

set(IMGUI_SRC
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/imgui/backends/imgui_impl_glfw.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/imgui/backends/imgui_impl_opengl3.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/imgui/imgui.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/imgui/imgui_demo.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/imgui/imgui_draw.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/imgui/imgui_tables.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/imgui/imgui_widgets.cpp
    # File dialog
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/ImGuiFileDialog/ImGuiFileDialog.cpp
)

set(APP_SRC
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
    # Application orchestrator
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui.cpp
    # Modules
    ${CMAKE_CURRENT_SOURCE_DIR}/src/window.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/theme.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/video_texture.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/video_view.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/controls_bar.cpp
    # Core utilities
    ${CMAKE_CURRENT_SOURCE_DIR}/src/shader.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/video_player.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/audio_impl.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/audio.cpp
)

add_executable(vidplayer ${IMGUI_SRC} ${APP_SRC})

# Shader copy: runs POST_BUILD so it re-copies on every rebuild 
file(GLOB SHADER_FILES "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/*")
foreach(SHADER ${SHADER_FILES})
    get_filename_component(SHADER_NAME "${SHADER}" NAME)
    add_custom_command(TARGET vidplayer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:vidplayer>/shaders"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${SHADER}"
            "$<TARGET_FILE_DIR:vidplayer>/shaders/${SHADER_NAME}"
        COMMENT "Copying shader: ${SHADER_NAME}"
    )
endforeach()

target_include_directories(vidplayer PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/lib
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/imgui
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/ImGuiFileDialog
    ${CMAKE_CURRENT_SOURCE_DIR}/lib/miniaudio
)

#Compile options (per toolchain)
if(MSVC)
    target_compile_options(vidplayer PRIVATE
        /W3
        /EHsc
        /MP
        $<$<CONFIG:Debug>:/Zi /Od>
        $<$<CONFIG:Release>:/O2>
    )
    target_compile_definitions(vidplayer PRIVATE
        _CRT_SECURE_NO_WARNINGS
        NOMINMAX
        WIN32_LEAN_AND_MEAN
        $<$<CONFIG:Release>:NDEBUG>
    )
else()
    target_compile_options(vidplayer PRIVATE
        -Wall -Wextra
        $<$<CONFIG:Debug>:-g -O0>
        $<$<CONFIG:Release>:-O3>
    )
    target_compile_definitions(vidplayer PRIVATE
        $<$<CONFIG:Release>:NDEBUG>
    )
endif()

target_link_libraries(vidplayer PRIVATE FFmpeg glad glm glfw OpenGL::GL)

# Platform-specific system libraries 
if(APPLE)
    # macOS: audio + window system frameworks
    target_link_libraries(vidplayer PRIVATE
        "-framework CoreAudio"
        "-framework AudioUnit"
        "-framework AudioToolbox"
        "-framework CoreFoundation"
        "-framework Cocoa"
        "-framework IOKit"
    )
elseif(WIN32)
    # Windows: miniaudio uses WinMM / DirectSound
    target_link_libraries(vidplayer PRIVATE winmm ole32 uuid dsound ksuser)
elseif(UNIX)
    # Linux: threading, dynamic linking, math + optional ALSA
    find_package(Threads REQUIRED)
    target_link_libraries(vidplayer PRIVATE Threads::Threads ${CMAKE_DL_LIBS} m)

    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(ALSA alsa)
        if(ALSA_FOUND)
            target_link_libraries(vidplayer PRIVATE ${ALSA_LIBRARIES})
            target_include_directories(vidplayer PRIVATE ${ALSA_INCLUDE_DIRS})
        endif()
    endif()
endif()

message(STATUS "BIN DIR: ${CMAKE_BINARY_DIR}")
#copy all ffmpeg dlls to CMAKE_BINARY_DIR on windows
if(MSVC)
    add_custom_command(TARGET vidplayer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${FFMPEG_ROOT}/bin"
            "${CMAKE_BINARY_DIR}"
        COMMENT "Copying FFmpeg DLLs to output directory"
    )
endif()
