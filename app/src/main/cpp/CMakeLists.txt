cmake_minimum_required(VERSION 3.22)
project(textidor VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(VCE_CPP  ${CMAKE_CURRENT_SOURCE_DIR}/vulkan_canvas_engine/app/src/main/cpp)
set(VFE_MAIN ${CMAKE_CURRENT_SOURCE_DIR}/vulkan_canvas_engine/vulkan_font_engine/app/src/main)
set(VFE_CPP  ${VFE_MAIN}/cpp)
set(FT_SRC   ${VFE_MAIN}/freetype)

set(FT_DISABLE_ZLIB      ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BZIP2     ON CACHE BOOL "" FORCE)
set(FT_DISABLE_PNG       ON CACHE BOOL "" FORCE)
set(FT_DISABLE_HARFBUZZ  ON CACHE BOOL "" FORCE)
set(FT_DISABLE_BROTLI    ON CACHE BOOL "" FORCE)
add_subdirectory(${FT_SRC} ${CMAKE_BINARY_DIR}/freetype)

find_library(android-lib android)
find_library(log-lib     log)
find_library(vulkan-lib  vulkan)

add_library(textidor SHARED
    # Textidor host app (thin: lifecycle + JNI bridges)
    main.cpp
    App.cpp
    JniBridge.cpp
    FileIO.cpp

    # Text editor components (from vulkan_canvas_engine)
    ${VCE_CPP}/text_buffer.cc
    ${VCE_CPP}/undo_redo.cc
    ${VCE_CPP}/input_handler.cc
    ${VCE_CPP}/vulkan_state.cc
    ${VCE_CPP}/text_editor.cc

    # Canvas drawing API
    ${VCE_CPP}/canvas.cc
    ${VCE_CPP}/textarea.cc
    ${VCE_CPP}/widgets.cc

    # Font engine
    ${VFE_CPP}/font.cc
    ${VFE_CPP}/glyphs.cc
    ${VFE_CPP}/msdf.cc
    ${VFE_CPP}/renderer.cc
)

add_library(native_app_glue STATIC
    ${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c
)
target_include_directories(native_app_glue PUBLIC
    ${ANDROID_NDK}/sources/android/native_app_glue
)

target_compile_definitions(textidor PRIVATE VK_USE_PLATFORM_ANDROID_KHR)

target_include_directories(textidor PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${ANDROID_NDK}/sources/android/native_app_glue
    ${VCE_CPP}
    ${VFE_CPP}
    ${FT_SRC}/include
)

target_link_libraries(textidor
    -Wl,--whole-archive native_app_glue -Wl,--no-whole-archive
    freetype
    ${android-lib}
    ${log-lib}
    ${vulkan-lib}
)
