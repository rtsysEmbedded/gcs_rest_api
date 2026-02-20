# cmake/copy_if_exists.cmake
# Called from add_custom_command to safely copy web assets
# Usage: cmake -DSRC=<src> -DDST=<dst> -P copy_if_exists.cmake

if(EXISTS "${SRC}")
    message(STATUS "Copying web assets: ${SRC} -> ${DST}")
    file(COPY "${SRC}/" DESTINATION "${DST}")
else()
    message(STATUS "Skipping web copy — build frontend first:")
    message(STATUS "  cd gui/web && npm install && npm run build")
endif()
