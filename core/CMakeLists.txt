add_library(gcs_core STATIC
  src/vehicle.cpp
  src/telemetry.cpp
  src/mission.cpp
  src/mavlink_handler.cpp
)

target_include_directories(gcs_core
  PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/include
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(gcs_core
  PUBLIC  nlohmann_json::nlohmann_json
  PRIVATE spdlog::spdlog
)

if(GCS_MOCK_MAVSDK)
  target_compile_definitions(gcs_core PUBLIC GCS_MOCK_VEHICLE)
else()
  target_link_libraries(gcs_core PUBLIC MAVSDK::mavsdk)
endif()
