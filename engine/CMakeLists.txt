cmake_minimum_required(VERSION 3.22.1)
project(ZeroNex LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(zeronex_core STATIC
    src/scene.cpp
    src/physics2d.cpp
    src/engine.cpp
)

target_include_directories(zeronex_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(ANDROID)
    add_library(zeronex_android SHARED
        src/renderer_gles3.cpp
        src/jni_bridge.cpp
    )
    target_link_libraries(zeronex_android PRIVATE
        zeronex_core
        GLESv3
        EGL
        android
        log
    )
else()
    enable_testing()
    add_executable(zeronex_tests tests/engine_tests.cpp)
    target_link_libraries(zeronex_tests PRIVATE zeronex_core)
    add_test(NAME ZeroNexCoreTests COMMAND zeronex_tests)
endif()
