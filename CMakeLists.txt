cmake_minimum_required(VERSION 3.20)
project(Windtunnel VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT WIN32)
  message(FATAL_ERROR "Windtunnel targets Windows only.")
endif()

# ── Output directories ────────────────────────────────────────────────────────
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

# ── vcpkg dependencies ────────────────────────────────────────────────────────
find_package(GLEW   REQUIRED)
find_package(glm    CONFIG REQUIRED)
find_package(tinyobjloader CONFIG REQUIRED)
find_package(OpenGL REQUIRED)

# ── Sub-projects ──────────────────────────────────────────────────────────────
add_subdirectory(Engine)
add_subdirectory(Bridge)

# ── Copy shaders to output on every build ────────────────────────────────────
add_custom_target(CopyShaders ALL
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_SOURCE_DIR}/Shaders"
    "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Shaders"
  COMMENT "Copying GLSL shaders → bin/Shaders/"
)
add_dependencies(CopyShaders WindtunnelEngine)
