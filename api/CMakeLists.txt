add_executable(gcs_server
  main.cpp
  ws_broadcaster.cpp
  rest_routes.cpp
)

target_link_libraries(gcs_server
  PRIVATE
    gcs_core
    Crow::Crow
    spdlog::spdlog
    nlohmann_json::nlohmann_json
)

# Copy web assets next to binary (only if the build folder exists)
add_custom_command(TARGET gcs_server POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E echo "Checking for SvelteKit build..."
  COMMAND ${CMAKE_COMMAND}
    -DSRC=${CMAKE_SOURCE_DIR}/gui/web/build
    -DDST=$<TARGET_FILE_DIR:gcs_server>/www
    -P ${CMAKE_SOURCE_DIR}/cmake/copy_if_exists.cmake
  COMMENT "Copying SvelteKit build to www/ (skipped if not built)"
  VERBATIM
)
