cmake_minimum_required(VERSION 3.22.1)

project(campello_image VERSION 0.13.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# WebAssembly SIMD (-msimd128), on by default: every browser with WebGPU has
# it. Compiles this directory with it (the library and the third-party code it
# builds); the target passes it on to its consumers below.
option(CAMPELLO_IMAGE_WASM_SIMD "WebAssembly builds: use SIMD (-msimd128)" ON)
if(EMSCRIPTEN AND CAMPELLO_IMAGE_WASM_SIMD)
    add_compile_options(-msimd128)
    add_link_options(-msimd128)
endif()

# Enable unity build to reduce compilation time for dependencies (e.g., libwebp)
set(CMAKE_UNITY_BUILD ON)

message(STATUS "CMAKE_SYSTEM_NAME: ${CMAKE_SYSTEM_NAME}")

configure_file(src/campello_image_config.h.in campello_image_config.h)

include(GNUInstallDirs)

# ---------------------------------------------------------------------------
# Third-party dependencies
# ---------------------------------------------------------------------------

include(FetchContent)

# basis_universal — Basis Universal + KTX2 transcoding
#
# v2_50 (was 1.16.4): the 1.x line has no HDR transcode targets at all (no
# BC6H, no ASTC HDR) -- real HDR support (UASTC HDR -> BC6H/ASTC HDR/RGB9E5)
# was added starting v2_0 (Jan 2024) and refined through v2_50 (Aug 2024).
# Also: v1.6's own release notes describe a transcoder-initialization bug
# specific to "apps that only used the transcoder module" (exactly this
# library's usage pattern), fixed in v2.0 -- a real correctness fix even
# for existing LDR-only usage, independent of wanting HDR at all.
FetchContent_Declare(
    basis_universal
    GIT_REPOSITORY https://github.com/BinomialLLC/basis_universal.git
    GIT_TAG        v2_50
)
# basis_universal declares cmake_minimum_required(VERSION 2.8) (still true as
# of v2_50), which CMake 4.0+ no longer supports. Floor old requirements to 3.5.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
# basis_universal turns SSE on for every MSVC build (its option defaults to
# TRUE there), x86 or not; on ARM64 that includes <xmmintrin.h>, which
# doesn't compile. SSE only on x86.
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(ARM|arm|aarch64)" OR CMAKE_VS_PLATFORM_NAME MATCHES "ARM"
   OR CMAKE_GENERATOR_PLATFORM MATCHES "ARM")
    set(BASISU_SSE OFF CACHE BOOL "basis_universal SSE 4.1 (x86 only)" FORCE)
endif()
FetchContent_MakeAvailable(basis_universal)

# Exclude everything from basis_universal's own CMakeLists.txt except the
# transcoder sources we compile directly into campello_image ourselves (see
# macos.cmake/linux.cmake/etc.) -- we only need transcoder/basisu_transcoder.cpp
# + zstd/zstd.c, not any of these targets. basisu_encoder in particular fails
# to build under this project's CMAKE_UNITY_BUILD ON (propagates into the
# fetched subdirectory and produces basist::color_rgba/basisu::color_rgba
# ambiguities across unity translation units) -- excluding it from ALL avoids
# building code we never link against anyway.
foreach(_campello_image_unused_basisu_target IN ITEMS basisu basisu_encoder example example_capi example_transcoding)
    # (basisu_encoder is built after all when CAMPELLO_IMAGE_ENCODER is on: see below.)
    if(TARGET ${_campello_image_unused_basisu_target})
        set_target_properties(${_campello_image_unused_basisu_target} PROPERTIES EXCLUDE_FROM_ALL TRUE)
    endif()
endforeach()

# libwebp — WebP decoding
set(WEBP_BUILD_ANIM_UTILS OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_CWEBP      OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_DWEBP      OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_GIF2WEBP   OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_IMG2WEBP   OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_VWEBP      OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_WEBPINFO   OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_WEBPMUX    OFF CACHE BOOL "" FORCE)
set(WEBP_BUILD_EXTRAS     OFF CACHE BOOL "" FORCE)
# EXCLUDE_FROM_ALL (CMake 3.28+) also keeps libwebp's own install rules out
# of this project's install: it is linked privately into the library.
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.28)
    set(_campello_image_libwebp_exclude EXCLUDE_FROM_ALL)
endif()
FetchContent_Declare(
    libwebp
    GIT_REPOSITORY https://github.com/webmproject/libwebp.git
    GIT_TAG        v1.6.0
    ${_campello_image_libwebp_exclude}
)
FetchContent_MakeAvailable(libwebp)

# Disable unity build for libwebp targets that have internal naming conflicts
set(LIBWEBP_TARGETS
    sharpyuv
    webpdecode
    webpencode
    webpdsp
    webpdspdecode
    webputilsdecode
)
foreach(target IN LISTS LIBWEBP_TARGETS)
    if(TARGET ${target})
        set_target_properties(${target} PROPERTIES UNITY_BUILD OFF)
    endif()
endforeach()

# ---------------------------------------------------------------------------
# Platform dispatch
# ---------------------------------------------------------------------------

# Shared (a library file next to the app) or static (linked into the app).
# Shared by default; the web build is always static. An app can link every campello library statically into its one
# binary: then set this OFF for each of them, or each would carry its own copy.
option(CAMPELLO_IMAGE_SHARED "Build campello_image as a shared library (OFF: static)" ON)
if(CAMPELLO_IMAGE_SHARED)
    set(CAMPELLO_IMAGE_LIBRARY_TYPE SHARED)
else()
    set(CAMPELLO_IMAGE_LIBRARY_TYPE STATIC)
endif()

if(${CMAKE_SYSTEM_NAME} STREQUAL "Android")
    include(android.cmake)
elseif(${CMAKE_SYSTEM_NAME} STREQUAL "Darwin")
    include(macos.cmake)
elseif(${CMAKE_SYSTEM_NAME} STREQUAL "iOS")
    include(ios.cmake)
elseif(${CMAKE_SYSTEM_NAME} STREQUAL "Windows" OR ${CMAKE_SYSTEM_NAME} STREQUAL "WindowsStore")
    include(windows.cmake)
else()
    # Linux, HarmonyOS (CMAKE_SYSTEM_NAME OHOS) and the web.
    include(linux.cmake)
endif()

# Consumers compile and link with SIMD too (the link tells wasm-opt to accept it).
if(EMSCRIPTEN AND CAMPELLO_IMAGE_WASM_SIMD)
    target_compile_options(${PROJECT_NAME} INTERFACE -msimd128)
    target_link_options(${PROJECT_NAME} INTERFACE -msimd128)
endif()

# ---------------------------------------------------------------------------
# Zstd compression (compression.hpp): Basis Universal's bundled zstd.c, which
# this library always links (compiled here, or carried by basisu_encoder
# when CAMPELLO_IMAGE_ENCODER is on), so the API exists in every build.
# ---------------------------------------------------------------------------
target_sources(${PROJECT_NAME} PRIVATE src/compression.cpp)
target_include_directories(${PROJECT_NAME} PRIVATE ${basis_universal_SOURCE_DIR}/zstd)

# ---------------------------------------------------------------------------
# KTX2 encoding (texture_encoder.hpp): the Basis Universal encoder
#
# basisu_encoder carries its own copy of the transcoder and zstd, so with it
# campello_image drops its own (one copy of each symbol). It builds without
# the unity build (the ambiguities noted above), as position-independent code
# (campello_image is a shared library). Off: encodeKtx2() returns nothing.
# ---------------------------------------------------------------------------
option(CAMPELLO_IMAGE_ENCODER "KTX2 (UASTC) encoding with the Basis Universal encoder" ON)
target_sources(${PROJECT_NAME} PRIVATE src/texture_encoder.cpp src/jpeg_encoder.cpp src/exr_encoder.cpp)
set_source_files_properties(src/texture_encoder.cpp src/jpeg_encoder.cpp src/exr_encoder.cpp PROPERTIES SKIP_UNITY_BUILD_INCLUSION ON)
if(CAMPELLO_IMAGE_ENCODER AND TARGET basisu_encoder)
    set_target_properties(basisu_encoder PROPERTIES EXCLUDE_FROM_ALL FALSE UNITY_BUILD OFF POSITION_INDEPENDENT_CODE ON)
    get_target_property(_campello_image_sources ${PROJECT_NAME} SOURCES)
    list(REMOVE_ITEM _campello_image_sources
        ${basis_universal_SOURCE_DIR}/transcoder/basisu_transcoder.cpp
        ${basis_universal_SOURCE_DIR}/zstd/zstd.c)
    set_target_properties(${PROJECT_NAME} PROPERTIES SOURCES "${_campello_image_sources}")
    target_include_directories(${PROJECT_NAME} PRIVATE ${basis_universal_SOURCE_DIR}/encoder)
    target_link_libraries(${PROJECT_NAME} PRIVATE basisu_encoder)
    target_compile_definitions(${PROJECT_NAME} PRIVATE CAMPELLO_IMAGE_ENCODER=1)
endif()

# HarmonyOS: its C library has no qsort_r(), like the Android NDK's. zstd.c
# (its dictionary builder, unused here) only falls back to qsort() when
# __ANDROID__ is defined, and checks that macro for nothing else. Defined for
# that one file, in both places that may compile it.
if(CMAKE_SYSTEM_NAME STREQUAL "OHOS")
    set_source_files_properties(${basis_universal_SOURCE_DIR}/zstd/zstd.c
        TARGET_DIRECTORY ${PROJECT_NAME} PROPERTIES COMPILE_DEFINITIONS __ANDROID__)
    if(TARGET basisu_encoder)
        # basis_universal names it relative to its own directory.
        set_source_files_properties(${basis_universal_SOURCE_DIR}/zstd/zstd.c
            TARGET_DIRECTORY basisu_encoder PROPERTIES COMPILE_DEFINITIONS __ANDROID__)
    endif()
endif()

# ---------------------------------------------------------------------------
# Install & export: find_package(campello_image CONFIG) gives
# campello_image::campello_image (the alias below names it the same way in a
# FetchContent build). libwebp and Basis Universal are linked privately into
# the shared library, so the package needs nothing else. A static build (the
# web) would also have to export them: not installed there.
# ---------------------------------------------------------------------------
add_library(campello_image::campello_image ALIAS ${PROJECT_NAME})

get_target_property(_campello_image_type ${PROJECT_NAME} TYPE)
if(_campello_image_type STREQUAL "SHARED_LIBRARY")
    include(CMakePackageConfigHelpers)
    install(TARGETS ${PROJECT_NAME}
        EXPORT campello_imageTargets
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(DIRECTORY inc/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
    install(FILES ${PROJECT_BINARY_DIR}/campello_image_config.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
    install(EXPORT campello_imageTargets
        FILE        campello_imageTargets.cmake
        NAMESPACE   campello_image::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/campello_image)
    file(WRITE ${PROJECT_BINARY_DIR}/campello_imageConfig.cmake.in
        "@PACKAGE_INIT@\ninclude(\"\${CMAKE_CURRENT_LIST_DIR}/campello_imageTargets.cmake\")\ncheck_required_components(campello_image)\n")
    configure_package_config_file(
        ${PROJECT_BINARY_DIR}/campello_imageConfig.cmake.in
        ${PROJECT_BINARY_DIR}/campello_imageConfig.cmake
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/campello_image)
    # 0.x: a minor release may break the API, so only the same minor matches.
    write_basic_package_version_file(
        ${PROJECT_BINARY_DIR}/campello_imageConfigVersion.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMinorVersion)
    install(FILES
        ${PROJECT_BINARY_DIR}/campello_imageConfig.cmake
        ${PROJECT_BINARY_DIR}/campello_imageConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/campello_image)
endif()

# ---------------------------------------------------------------------------
# Tests
#
# BUILD_TESTS=ON — universal tests (image loading, format checks).
#                  No GPU required.
# ---------------------------------------------------------------------------
option(BUILD_TESTS "Build unit tests (universal, no GPU)" OFF)

if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
