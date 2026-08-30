cmake_minimum_required(VERSION 3.24)

project(GameEngine
    VERSION 0.1.0
    DESCRIPTION "Portfolio 2D/3D Game Engine"
    LANGUAGES CXX
)

# ---------------------------------------------------------------------------
# Global settings
# ---------------------------------------------------------------------------

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Emit compile_commands.json for tooling (clangd, clang-tidy, IDEs).
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Keep all binaries in one place regardless of subdirectory nesting.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# ---------------------------------------------------------------------------
# Project-wide options
# ---------------------------------------------------------------------------

option(
    ENGINE_WARNINGS_AS_ERRORS
    "Treat compiler warnings as errors"
    ON
)

option(
    ENGINE_BUILD_TESTS
    "Build the Tests target"
    ON
)

option(
    ENGINE_ENABLE_ASSERTS
    "Compile ENGINE_ASSERT checks into the binary"
    ON
)

# Default to a sane build type for single-config generators (Make/Ninja).
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(
        CMAKE_BUILD_TYPE
        "Debug"
        CACHE STRING
        "Build type"
        FORCE
    )
endif()

include(cmake/CompilerWarnings.cmake)

# ---------------------------------------------------------------------------
# Third-party dependencies
# ---------------------------------------------------------------------------
# Dependencies are fetched automatically to keep the build reproducible.
# No system-wide dependency installation is required.
# ---------------------------------------------------------------------------

include(FetchContent)

# ---------------------------------------------------------------------------
# spdlog
# ---------------------------------------------------------------------------

FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG        v1.14.1
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(spdlog)

# ---------------------------------------------------------------------------
# GLFW
# ---------------------------------------------------------------------------
# GLFW's documentation, tests and examples are not required by the engine.
# Disable them to reduce build time and unnecessary targets.
# ---------------------------------------------------------------------------

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_WAYLAND OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(glfw)

# ---------------------------------------------------------------------------
# yaml-cpp
# ---------------------------------------------------------------------------

set(YAML_CPP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(YAML_CPP_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(YAML_CPP_BUILD_CONTRIB OFF CACHE BOOL "" FORCE)
set(YAML_CPP_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    yaml-cpp
    GIT_REPOSITORY https://github.com/jbeder/yaml-cpp.git
    GIT_TAG        0.8.0
    GIT_SHALLOW    TRUE
)

# yaml-cpp 0.8.0 declares compatibility with older CMake policies.
# Retain this compatibility floor for CMake 4.x.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

FetchContent_MakeAvailable(yaml-cpp)

# yaml-cpp 0.8.0 uses uint16_t in emitterutils.cpp without explicitly
# including <cstdint>. GCC 16 requires this header to be available directly.
#
# Patch the fetched dependency automatically so that a clean build works
# consistently on platforms using GCC 16.
if(EXISTS "${yaml-cpp_SOURCE_DIR}/src/emitterutils.cpp")

    file(
        READ
        "${yaml-cpp_SOURCE_DIR}/src/emitterutils.cpp"
        YAML_EMITTERUTILS_SOURCE
    )

    if(NOT YAML_EMITTERUTILS_SOURCE MATCHES "#include <cstdint>")

        string(
            REPLACE
            "#include <algorithm>"
            "#include <algorithm>\n#include <cstdint>"
            YAML_EMITTERUTILS_SOURCE
            "${YAML_EMITTERUTILS_SOURCE}"
        )

        file(
            WRITE
            "${yaml-cpp_SOURCE_DIR}/src/emitterutils.cpp"
            "${YAML_EMITTERUTILS_SOURCE}"
        )

    endif()

endif()

unset(CMAKE_POLICY_VERSION_MINIMUM)

# ---------------------------------------------------------------------------
# ImGui
# ---------------------------------------------------------------------------
# ImGui does not provide a CMakeLists.txt by default.
# FetchContent is therefore used only to download the source.
#
# The actual ImGui target is configured by:
#
#     Engine/vendor/imgui/CMakeLists.txt
#
# which uses ${imgui_SOURCE_DIR}.
# ---------------------------------------------------------------------------

FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.90.9
    GIT_SHALLOW    TRUE
)

FetchContent_Populate(imgui)

# ---------------------------------------------------------------------------
# Catch2
# ---------------------------------------------------------------------------

if(ENGINE_BUILD_TESTS)

    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        v3.7.1
        GIT_SHALLOW    TRUE
    )

    FetchContent_MakeAvailable(Catch2)

    list(
        APPEND
        CMAKE_MODULE_PATH
        ${catch2_SOURCE_DIR}/extras
    )

endif()

# ---------------------------------------------------------------------------
# Subprojects
# ---------------------------------------------------------------------------

add_subdirectory(Engine)

add_subdirectory(Sandbox)

if(ENGINE_BUILD_TESTS)

    enable_testing()

    add_subdirectory(Tests)

endif()


