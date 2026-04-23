cmake_minimum_required(VERSION 3.16)
project(helios LANGUAGES C CXX)

# ---------------------------------------------------------------------------
# Standards & global options
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 11)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)        # clangd / tooling

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(HELIOS_BUILD_TESTS "Build unit tests" OFF)
option(HELIOS_WITH_ASSIMP "Enable Assimp model import (OBJLoader, FR-10)" OFF)

# ---------------------------------------------------------------------------
# Dependencies
#   System (apt/vcpkg): glfw3, glm, OpenGL  — vendored: glad, imgui, stb, json
# ---------------------------------------------------------------------------
find_package(OpenGL REQUIRED)
find_package(glfw3 CONFIG REQUIRED)

# GLM ships a CMake config on most distros; fall back to a plain header target.
find_package(glm CONFIG QUIET)
if(NOT TARGET glm::glm)
    add_library(glm_headeronly INTERFACE)
    find_path(GLM_INCLUDE_DIR glm/glm.hpp)
    if(GLM_INCLUDE_DIR)
        target_include_directories(glm_headeronly INTERFACE ${GLM_INCLUDE_DIR})
    endif()
    add_library(glm::glm ALIAS glm_headeronly)
    message(STATUS "glm: using header-only fallback (${GLM_INCLUDE_DIR})")
endif()

add_subdirectory(third_party/glad)
add_subdirectory(third_party/imgui)

# stb (image) + nlohmann/json — header-only interface targets.
add_library(stb INTERFACE)
target_include_directories(stb INTERFACE ${CMAKE_SOURCE_DIR}/third_party/stb)

add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json INTERFACE ${CMAKE_SOURCE_DIR}/third_party)

# ---------------------------------------------------------------------------
# helios_core — engine library (everything except main())
# ---------------------------------------------------------------------------
file(GLOB_RECURSE HELIOS_SOURCES CONFIGURE_DEPENDS
     ${CMAKE_SOURCE_DIR}/src/platform/*.cpp
     ${CMAKE_SOURCE_DIR}/src/render/*.cpp
     ${CMAKE_SOURCE_DIR}/src/scene/*.cpp
     ${CMAKE_SOURCE_DIR}/src/app/*.cpp)

add_library(helios_core STATIC ${HELIOS_SOURCES})
target_include_directories(helios_core PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(helios_core PUBLIC
    glad glfw glm::glm imgui stb nlohmann_json OpenGL::GL)

if(MSVC)
    target_compile_options(helios_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(helios_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(HELIOS_WITH_ASSIMP)
    find_package(assimp CONFIG REQUIRED)
    target_link_libraries(helios_core PUBLIC assimp::assimp)
    target_compile_definitions(helios_core PUBLIC HELIOS_WITH_ASSIMP)
endif()

# ---------------------------------------------------------------------------
# helios — the executable
# ---------------------------------------------------------------------------
add_executable(helios src/main.cpp)
target_link_libraries(helios PRIVATE helios_core)

# Copy assets next to the binary so ./assets/* resolves at runtime.
add_custom_command(TARGET helios POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:helios>/assets
    COMMENT "Copying assets/ next to the helios binary")

if(HELIOS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
