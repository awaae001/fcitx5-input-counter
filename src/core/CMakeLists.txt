set(_schema "${PROJECT_SOURCE_DIR}/sql/schema.sql")
file(READ "${_schema}" INPUT_COUNTER_SCHEMA_SQL)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_schema}")
configure_file(embedded_sql.h.in embedded_sql.h @ONLY)

# Counting, persistence, and game detection, independent of a live Fcitx.
add_library(inputcounter-core STATIC
    database_manager.cpp
    statistics_backend.cpp
    steam_games.cpp
    text_counter.cpp
)
set_target_properties(inputcounter-core PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(inputcounter-core PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(inputcounter-core PUBLIC
    inputcounter-common
    ICU::uc
    SQLite3::SQLite3
)
