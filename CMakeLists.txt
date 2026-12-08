cmake_minimum_required(VERSION 3.24)

project(stargate-command
    VERSION 0.1.0
    DESCRIPTION "Stargate control simulator built with SFML"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# --- SFML 3.1 -----------------------------------------------------------------
include(FetchContent)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
# Build SFML dependencies (FreeType, HarfBuzz, Vorbis, FLAC...) from source so
# no development package is required on the system.
set(SFML_USE_SYSTEM_DEPS OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.1.0
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(SFML)

# --- Application --------------------------------------------------------------
file(GLOB_RECURSE SGC_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/src/*.cpp
    ${CMAKE_SOURCE_DIR}/src/*.hpp)

add_executable(stargate-command ${SGC_SOURCES})
target_include_directories(stargate-command PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(stargate-command PRIVATE SFML::Graphics SFML::Audio)
target_compile_definitions(stargate-command PRIVATE
    SGC_SOURCE_ASSETS_DIR="${CMAKE_SOURCE_DIR}/assets"
    SGC_VERSION="${PROJECT_VERSION}")

if(MSVC)
    target_compile_options(stargate-command PRIVATE /W4 /permissive-)
else()
    target_compile_options(stargate-command PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
endif()

# Copy assets next to the executable so the build directory is self-contained.
add_custom_command(TARGET stargate-command POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:stargate-command>/assets
    COMMENT "Copying assets")
