# Web: static, linked into the app's own .wasm. A SHARED library here is a
# side module the page must fetch and load at runtime (emsdk 7 builds one;
# older releases quietly built a static library).
if(EMSCRIPTEN)
    set(_campello_image_library_type STATIC)
else()
    set(_campello_image_library_type ${CAMPELLO_IMAGE_LIBRARY_TYPE})
endif()

add_library(${PROJECT_NAME} ${_campello_image_library_type}
    src/image.cpp
    src/texture_data.cpp
    src/constants/texture_format.cpp
    ${basis_universal_SOURCE_DIR}/transcoder/basisu_transcoder.cpp
    ${basis_universal_SOURCE_DIR}/zstd/zstd.c
)

target_include_directories(${PROJECT_NAME} PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/inc>"
    "$<BUILD_INTERFACE:${PROJECT_BINARY_DIR}>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
)

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${libwebp_SOURCE_DIR}/src"
    "${basis_universal_SOURCE_DIR}/transcoder"
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    webpdecoder
)
