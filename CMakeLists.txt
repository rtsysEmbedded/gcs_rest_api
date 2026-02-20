cmake_minimum_required(VERSION 3.20)
project(gcs VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ── Options ──────────────────────────────────────────────────────────────────
option(GCS_BUILD_TESTS "Build unit tests" OFF)
option(GCS_MOCK_MAVSDK "Use mock vehicle (no real drone needed)" ON)

# ── Dependencies (via FetchContent) ──────────────────────────────────────────
include(FetchContent)

# Crow - HTTP/WebSocket server
FetchContent_Declare(
  crow
  GIT_REPOSITORY https://github.com/CrowCpp/Crow.git
  GIT_TAG        v1.2.0
)

# nlohmann/json
FetchContent_Declare(
  json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG        v3.11.3
)

# spdlog
FetchContent_Declare(
  spdlog
  GIT_REPOSITORY https://github.com/gabime/spdlog.git
  GIT_TAG        v1.14.1
)

FetchContent_MakeAvailable(crow json spdlog)

# ── Find MAVSDK (optional, falls back to mock) ───────────────────────────────
if(NOT GCS_MOCK_MAVSDK)
  find_package(MAVSDK REQUIRED)
endif()

# ── Core library ─────────────────────────────────────────────────────────────
add_subdirectory(core)

# ── API / main binary ─────────────────────────────────────────────────────────
add_subdirectory(api)

# ── Tests ────────────────────────────────────────────────────────────────────
if(GCS_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
