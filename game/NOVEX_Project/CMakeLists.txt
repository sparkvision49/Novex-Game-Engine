cmake_minimum_required(VERSION 3.20)

project(NOVEX_Game LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL3 CONFIG REQUIRED)

set(NOVEX_ENGINE_DIR "D:/SV/SV Game engine/SVE")
set(NOVEX_RESOURCE_DIR "D:/SV/SV Game engine")

file(GLOB_RECURSE GAME_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS
    "${NOVEX_ENGINE_DIR}/*.cpp"
)

set(NOVEX_RESOURCE "D:/SV/SV Game engine/novex.rc")

find_program(WINDRES_EXECUTABLE windres REQUIRED)

set(NOVEX_RESOURCE_OBJ
    "${CMAKE_CURRENT_BINARY_DIR}/novex_res.o"
)

add_custom_command(
    OUTPUT "${NOVEX_RESOURCE_OBJ}"

    COMMAND "${WINDRES_EXECUTABLE}"
        "${NOVEX_RESOURCE}"
        -O coff
        -o "${NOVEX_RESOURCE_OBJ}"

    DEPENDS "${NOVEX_RESOURCE}"

    WORKING_DIRECTORY "${NOVEX_RESOURCE_DIR}"

    VERBATIM
)

add_executable(NOVEX_Game
    ${GAME_SOURCES}
    ${ENGINE_SOURCES}
)

target_sources(NOVEX_Game PRIVATE
    "${NOVEX_RESOURCE_OBJ}"
)

target_include_directories(NOVEX_Game PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${NOVEX_ENGINE_DIR}"
)

target_link_libraries(NOVEX_Game PRIVATE
    SDL3::SDL3-shared
    SDL3::Headers
)
