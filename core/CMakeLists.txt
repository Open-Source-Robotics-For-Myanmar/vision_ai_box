cmake_minimum_required(VERSION 3.16)

project(vision_ai_box LANGUAGES CXX)

# ============================================================
# Basic Configuration
# ============================================================

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# ============================================================
# Project & Thirdparty Paths
# ============================================================

set(PROJECT_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
set(INCLUDE_DIR ${PROJECT_ROOT}/include)
set(THIRDPARTY_ROOT ${PROJECT_ROOT}/thirdparty_libraries)

# External Library Root Paths (Configurable via Cache)
set(LIBREALSENSE_DIR "${PROJECT_ROOT}/../../librealsense" CACHE PATH "RealSense SDK install prefix or librealsense source root")


# ============================================================
# Flexible Build Options (Cache Variables)
# ============================================================

# 1. Camera Backend Option
set(CAMERA "USB" CACHE STRING "Camera backend selection")
set_property(CACHE CAMERA PROPERTY STRINGS USB REALSENSE)
string(TOUPPER "${CAMERA}" CAMERA)


message(STATUS "====================================")
message(STATUS " AI Vision Box Configuration        ")
message(STATUS "====================================")
message(STATUS "Camera    : ${CAMERA}")
message(STATUS "====================================")


# ============================================================
# Dependencies Finding
# ============================================================

find_package(OpenCV REQUIRED COMPONENTS
    core
    imgproc
    imgcodecs
    videoio
)

find_package(nlohmann_json REQUIRED)
find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)

pkg_check_modules(FFMPEG REQUIRED IMPORTED_TARGET
    libavcodec
    libavformat
    libavutil
    libswscale
)




# ============================================================
# Camera Backend Configuration
# ============================================================

if(CAMERA STREQUAL "USB")
    message(STATUS "Configuring USB Camera Backend...")
    set(CAMERA_SOURCES camera/UsbCamera.cpp)
    set(CAMERA_DEFINITION CAMERA_USB)
elseif(CAMERA STREQUAL "REALSENSE")
    message(STATUS "Configuring RealSense Camera Backend...")
    
    # Prefer the SDK's exported target, including its transitive dependencies.
    # LIBREALSENSE_DIR accepts an installed SDK prefix or a source checkout.
    find_package(realsense2 CONFIG QUIET HINTS
        "${LIBREALSENSE_DIR}"
        "${LIBREALSENSE_DIR}/lib/cmake/realsense2"
        "${LIBREALSENSE_DIR}/lib64/cmake/realsense2")
    if(NOT TARGET realsense2::realsense2)
        find_path(VISION_REALSENSE_INCLUDE_DIR librealsense2/rs.hpp
            HINTS "${LIBREALSENSE_DIR}/include")
        find_library(VISION_REALSENSE_LIBRARY NAMES realsense2
            HINTS "${LIBREALSENSE_DIR}/lib" "${LIBREALSENSE_DIR}/lib64"
                  "${LIBREALSENSE_DIR}/build/Release" "${LIBREALSENSE_DIR}/build")
        if(NOT VISION_REALSENSE_INCLUDE_DIR OR NOT VISION_REALSENSE_LIBRARY)
            message(FATAL_ERROR
                "RealSense C++ SDK not found. Install librealsense2-dev or set "
                "-DLIBREALSENSE_DIR=/path/to/installed/sdk (include/ and lib/ required).")
        endif()
        add_library(realsense2::realsense2 UNKNOWN IMPORTED)
        set_target_properties(realsense2::realsense2 PROPERTIES
            IMPORTED_LOCATION "${VISION_REALSENSE_LIBRARY}"
            INTERFACE_INCLUDE_DIRECTORIES "${VISION_REALSENSE_INCLUDE_DIR}")
    endif()
    set(CAMERA_SOURCES camera/RealSenseCamera.cpp)
    set(CAMERA_DEFINITION CAMERA_REALSENSE)
else()
    message(FATAL_ERROR "Unknown CAMERA option: ${CAMERA}")
endif()


# ============================================================
# Application Sources
# ============================================================

set(VISION_AI_BOX_SOURCES
    main.cpp
    logging/Logger.cpp
    base_system/Recording.cpp
    web_server/WebServer.cpp
    web_server/H264Stream.cpp
    plugin_manager/PluginManager.cpp
)
list(APPEND VISION_AI_BOX_SOURCES ${CAMERA_SOURCES})


# ============================================================
# Executable & Include Directories
# ============================================================

add_executable(vision_ai_box ${VISION_AI_BOX_SOURCES})
if(BUILD_TESTING)
    add_library(slow_test_plugin SHARED tests/SlowPlugin.cpp)
    target_include_directories(slow_test_plugin PRIVATE ${INCLUDE_DIR})
    target_link_libraries(slow_test_plugin PRIVATE ${OpenCV_LIBS} nlohmann_json::nlohmann_json Threads::Threads)
    set_target_properties(slow_test_plugin PROPERTIES PREFIX "" LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test-plugins")
    add_executable(plugin_latency_tests tests/PluginLatencyTests.cpp plugin_manager/PluginManager.cpp logging/Logger.cpp)
    target_include_directories(plugin_latency_tests PRIVATE ${INCLUDE_DIR} plugin_manager logging)
    target_link_libraries(plugin_latency_tests PRIVATE slow_test_plugin ${OpenCV_LIBS} nlohmann_json::nlohmann_json Threads::Threads ${CMAKE_DL_LIBS})
    add_test(NAME plugin_latency_tests COMMAND plugin_latency_tests "${CMAKE_BINARY_DIR}/test-plugins")
    set_tests_properties(plugin_latency_tests PROPERTIES TIMEOUT 10)
    add_executable(seek_view_tests tests/SeekViewTests.cpp)
    target_include_directories(seek_view_tests PRIVATE ${INCLUDE_DIR})
    target_link_libraries(seek_view_tests PRIVATE ${OpenCV_LIBS} nlohmann_json::nlohmann_json)
    add_test(NAME seek_view_tests COMMAND seek_view_tests)
    add_executable(recording_clock_tests ${PROJECT_ROOT}/../tests/recording_clock_test.cpp)
    target_include_directories(recording_clock_tests PRIVATE ${INCLUDE_DIR})
    add_test(NAME recording_clock_tests COMMAND recording_clock_tests)
    add_executable(pipeline_tests tests/PipelineTests.cpp)
    target_include_directories(pipeline_tests PRIVATE ${INCLUDE_DIR})
    target_link_libraries(pipeline_tests PRIVATE ${OpenCV_LIBS} nlohmann_json::nlohmann_json Threads::Threads)
    add_test(NAME pipeline_tests COMMAND pipeline_tests)
    set_tests_properties(pipeline_tests PROPERTIES TIMEOUT 15)
    add_executable(stream_clock_tests tests/StreamClockTests.cpp)
    target_include_directories(stream_clock_tests PRIVATE ${INCLUDE_DIR})
    add_test(NAME stream_clock_tests COMMAND stream_clock_tests)
endif()
target_compile_definitions(vision_ai_box PRIVATE ${CAMERA_DEFINITION})

set_target_properties(vision_ai_box PROPERTIES ENABLE_EXPORTS ON) ## Export Permit For Plugins

target_include_directories(vision_ai_box
    PRIVATE
    ${INCLUDE_DIR}
    ${PROJECT_ROOT}
    ${PROJECT_ROOT}/thirdparty
    ${PROJECT_ROOT}/base_system
    ${PROJECT_ROOT}/camera
    ${PROJECT_ROOT}/logging
    ${PROJECT_ROOT}/web_server
    ${PROJECT_ROOT}/plugin_manager 
)

target_compile_definitions(vision_ai_box PRIVATE
    VISION_WEB_ROOT="${PROJECT_ROOT}/web_server"
)


# ============================================================
# Linking Libraries
# ============================================================

target_link_libraries(vision_ai_box
    PRIVATE
    ${OpenCV_LIBS}
    nlohmann_json::nlohmann_json
    PkgConfig::FFMPEG
    Threads::Threads
    ${CMAKE_DL_LIBS}    # <-- Dynamic Loader Library (libdl) Link လုပ်ထားသည်
)

# Conditional Linking based on Selection
if(CAMERA STREQUAL "REALSENSE")
    target_link_libraries(vision_ai_box PRIVATE realsense2::realsense2)
endif()


# ============================================================
# Compiler Warnings & Optimization
# ============================================================

target_compile_options(vision_ai_box
    PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra>
)

if(VISION_OPTIMIZE_SIZE)
    # Section splitting is what makes --gc-sections useful: without it the
    # linker can only discard whole object files, not individual functions.
    # ENABLE_EXPORTS above implies -rdynamic, which keeps every symbol the
    # plugins might resolve against, so collection is limited to internals.
    target_compile_options(vision_ai_box PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Os -ffunction-sections -fdata-sections>
    )
    target_link_options(vision_ai_box PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wl,--gc-sections -Wl,--as-needed>
    )
    # -s drops .symtab only; .dynsym stays, so plugin symbol resolution works.
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        target_link_options(vision_ai_box PRIVATE $<$<CXX_COMPILER_ID:GNU,Clang>:-s>)
    endif()
endif()
