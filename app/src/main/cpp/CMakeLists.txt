cmake_minimum_required(VERSION 3.22.1)

project("xposedmenu")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

aux_source_directory(libraries/ImGui imgui-src)
aux_source_directory(libraries/KittyMemory/KittyMemory kittymemory-src)

set(DOBBY_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
set(DOBBY_BUILD_TEST OFF CACHE BOOL "" FORCE)
add_subdirectory(libraries/Dobby EXCLUDE_FROM_ALL)

add_library(
        ${CMAKE_PROJECT_NAME}
        SHARED
        ${imgui-src}
        ${kittymemory-src}
        libraries/ImGui/backends/imgui_impl_opengl3.cpp
        libraries/ImGui/backends/imgui_impl_android.cpp
        main.cpp
)

target_compile_definitions(
        ${CMAKE_PROJECT_NAME}
        PRIVATE
        kNO_KEYSTONE
        IMGUI_IMPL_OPENGL_ES2
)

target_include_directories(
        ${CMAKE_PROJECT_NAME}
        PRIVATE
        include
        Game
        libraries/ImGui
        libraries/ImGui/backends
        libraries/KittyMemory/KittyMemory
        libraries/Dobby/include
)

find_library(EGL_LIB EGL)
find_library(GLESV2_LIB GLESv2)
find_library(LZ_LIB z)

if (${ANDROID_PLATFORM_LEVEL} LESS 18)
    set(OPENGL_LIB GLESv2)
else ()
    set(OPENGL_LIB GLESv3)
endif ()

target_link_libraries(
        ${CMAKE_PROJECT_NAME}
        ${EGL_LIB}
        ${GLESV2_LIB}
        ${LZ_LIB}
        ${OPENGL_LIB}
        dobby_static
        android
        log
)
