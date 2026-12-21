cmake_minimum_required(VERSION 3.28)
include(evogine/src/cmake/evogine.cmake)
include(evogine/src/cmake/cmake.cmake)
project(asset-viewer LANGUAGES C CXX)
set(APPLICATION_TARGET asset-viewer)
set(PROJECT_ROOT_DIR ${CMAKE_CURRENT_LIST_DIR})

file(GLOB PROJECT_SOURCE_FILES
    "${CMAKE_CURRENT_LIST_DIR}/src/viewer/*.cpp"
    "${CMAKE_CURRENT_LIST_DIR}/src/common/*.cpp"
)
file(GLOB PROJECT_HEADER_FILES
    "${CMAKE_CURRENT_LIST_DIR}/src/viewer/*.h"
    "${CMAKE_CURRENT_LIST_DIR}/src/common/*.h"
)
add_executable(asset-viewer ${PROJECT_SOURCE_FILES} ${PROJECT_HEADER_FILES})
target_include_directories(asset-viewer PRIVATE "${CMAKE_CURRENT_LIST_DIR}/src/")

set(ECS_ENABLED OFF CACHE BOOL "Disable feature" FORCE)
set(INPUT_ENABLED OFF CACHE BOOL "Disable feature" FORCE)
set(WINDOW_ENABLED ON CACHE BOOL "Enable feature" FORCE)
set(WINDOW_BACKEND sdl CACHE STRING "Set backend" FORCE)
set(GRAPHICS_ENABLED ON CACHE BOOL "Enable feature" FORCE)
set(GRAPHICS_BACKEND opengl CACHE STRING "Set backend" FORCE)
set(RESOURCE_ENABLED ON CACHE BOOL "Enable feature" FORCE)
set(NLOHMANNJSON_EXTENSION_ENABLED ON CACHE BOOL "Enable feature" FORCE)
set(SDL_EXTENSION_ENABLED ON CACHE BOOL "Enable feature" FORCE)
set(FASTGLTF_EXTENSION_ENABLED ON CACHE BOOL "Enable feature" FORCE)
set(STB_EXTENSION_ENABLED ON CACHE BOOL "Enable feature" FORCE)
set(UTILS_ENABLED ON CACHE BOOL "Enable feature" FORCE)

add_subdirectory(evogine/src engine_build)
if(EMSCRIPTEN AND TARGET fastgltf)
    target_compile_options(fastgltf PRIVATE "SHELL:-include iterator")
endif()

target_link_libraries(asset-viewer PRIVATE evogine)
GENERATE_RESOURCE_HEADER()

if(EMSCRIPTEN)
    set_target_properties(asset-viewer PROPERTIES SUFFIX ".html")
    target_link_options(asset-viewer PRIVATE
        "-sALLOW_MEMORY_GROWTH=1"
        "-sFORCE_FILESYSTEM=1"
        "-sGL_ENABLE_GET_PROC_ADDRESS=1"
        "-sEXPORTED_FUNCTIONS=_main"
        "-sEXPORTED_RUNTIME_METHODS=ccall,FS"
        "SHELL:--shell-file ${CMAKE_CURRENT_LIST_DIR}/web/shell.html"
    )
    set_property(TARGET asset-viewer APPEND PROPERTY LINK_DEPENDS
        "${CMAKE_CURRENT_LIST_DIR}/web/shell.html"
    )
endif()
