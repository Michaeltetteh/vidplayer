cmake_minimum_required(VERSION 3.22)
project(FFmpeg)

add_library(FFmpeg INTERFACE IMPORTED GLOBAL)

# ---------------------------------------------------------------------------
# Strategy 1: pkg-config (macOS, Linux, MSYS2/MinGW on Windows)
# ---------------------------------------------------------------------------
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(AVCODEC    QUIET IMPORTED_TARGET libavcodec)
    pkg_check_modules(AVFORMAT   QUIET IMPORTED_TARGET libavformat)
    pkg_check_modules(AVFILTER   QUIET IMPORTED_TARGET libavfilter)
    pkg_check_modules(AVDEVICE   QUIET IMPORTED_TARGET libavdevice)
    pkg_check_modules(AVUTIL     QUIET IMPORTED_TARGET libavutil)
    pkg_check_modules(SWRESAMPLE QUIET IMPORTED_TARGET libswresample)
    pkg_check_modules(SWSCALE    QUIET IMPORTED_TARGET libswscale)
endif()

if(AVCODEC_FOUND AND AVFORMAT_FOUND AND AVUTIL_FOUND AND SWSCALE_FOUND)
    message(STATUS "FFmpeg: found via pkg-config")
    target_link_libraries(FFmpeg INTERFACE
        PkgConfig::AVCODEC
        PkgConfig::AVFORMAT
        PkgConfig::AVFILTER
        PkgConfig::AVDEVICE
        PkgConfig::AVUTIL
        PkgConfig::SWRESAMPLE
        PkgConfig::SWSCALE
    )
else()
    # -----------------------------------------------------------------------
    # Strategy 2: manual search via FFMPEG_ROOT (Windows MSVC / vcpkg / custom
    # prefix).  Set -DFFMPEG_ROOT=<path> where <path> contains include/ and
    # lib/ sub-directories from a prebuilt FFmpeg distribution.
    # e.g.  cmake .. -DFFMPEG_ROOT="C:/ffmpeg"
    # -----------------------------------------------------------------------
    message(STATUS "FFmpeg: pkg-config not found or incomplete – searching manually")
    message(STATUS "  Hint: set FFMPEG_ROOT to your FFmpeg installation prefix")

    set(FFMPEG_COMPONENTS
        avcodec avformat avfilter avdevice avutil swresample swscale)

    foreach(COMP ${FFMPEG_COMPONENTS})
        find_library(FFMPEG_LIB_${COMP}
            NAMES ${COMP}
            HINTS "${FFMPEG_ROOT}/lib" "${FFMPEG_ROOT}/bin"
            PATH_SUFFIXES x64 x86
        )
        if(NOT FFMPEG_LIB_${COMP})
            message(FATAL_ERROR
                "FFmpeg: could not find lib${COMP}. "
                "Install FFmpeg or set FFMPEG_ROOT to your FFmpeg prefix.")
        endif()
        target_link_libraries(FFmpeg INTERFACE "${FFMPEG_LIB_${COMP}}")
    endforeach()

    find_path(FFMPEG_INCLUDE_DIR libavcodec/avcodec.h
        HINTS "${FFMPEG_ROOT}/include"
    )
    if(NOT FFMPEG_INCLUDE_DIR)
        message(FATAL_ERROR
            "FFmpeg: could not find headers. "
            "Install FFmpeg or set FFMPEG_ROOT to your FFmpeg prefix.")
    endif()

    target_include_directories(FFmpeg INTERFACE "${FFMPEG_INCLUDE_DIR}")
    message(STATUS "FFmpeg: found via FFMPEG_ROOT (${FFMPEG_ROOT})")
endif()
