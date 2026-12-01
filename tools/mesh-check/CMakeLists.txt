cmake_minimum_required(VERSION 3.28)
project(mesh-check LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(ASSET_VIEWER_DIR "${CMAKE_CURRENT_LIST_DIR}/../..")
set(EVOGINE_DIR "${ASSET_VIEWER_DIR}/evogine")
set(THIRDPARTY_DIR "${EVOGINE_DIR}/thirdparty" CACHE PATH "evogine thirdparty folder")

add_subdirectory("${THIRDPARTY_DIR}/fastgltf" "${CMAKE_BINARY_DIR}/fastgltf")

add_executable(mesh-check
    "${ASSET_VIEWER_DIR}/src/cli/mesh_check.cpp"
    "${ASSET_VIEWER_DIR}/src/common/mesh_report.cpp"
    "${EVOGINE_DIR}/src/backend/fastgltf/resource/validation/gltf_mesh_validation_utils.cpp"
)
target_include_directories(mesh-check PRIVATE
    "${ASSET_VIEWER_DIR}/src"
    "${EVOGINE_DIR}/src/shared"
    "${EVOGINE_DIR}/src/backend/fastgltf"
)
target_include_directories(mesh-check SYSTEM PRIVATE "${THIRDPARTY_DIR}/nlohmannjson/single_include")
target_link_libraries(mesh-check PRIVATE fastgltf::fastgltf)

if(EMSCRIPTEN)
    target_compile_options(fastgltf PRIVATE "SHELL:-include iterator")
    set_target_properties(mesh-check PROPERTIES SUFFIX ".js")
    target_link_options(mesh-check PRIVATE
        "-sNODERAWFS=1"
        "-sENVIRONMENT=node"
        "-sSINGLE_FILE=1"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sEXIT_RUNTIME=1"
    )
endif()
