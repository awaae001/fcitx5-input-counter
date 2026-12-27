if(TARGET SQLite3::SQLite3)
    set(_sqlite SQLite3::SQLite3)
else()
    set(_sqlite SQLite::SQLite3)
endif()

file(GLOB _migrations CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/data/migrations/*.sql")
list(SORT _migrations)
set(INPUT_COUNTER_MIGRATIONS "")
set(_expected 0)
foreach(_migration IN LISTS _migrations)
    math(EXPR _expected "${_expected} + 1")
    get_filename_component(_name "${_migration}" NAME)
    if(NOT _name MATCHES "^([0-9][0-9][0-9][0-9])_[a-z0-9_]+\\.sql$"
       OR NOT CMAKE_MATCH_1 EQUAL _expected)
        message(FATAL_ERROR "Migration ${_name} should be number ${_expected}, named NNNN_description.sql")
    endif()
    file(READ "${_migration}" _sql)
    string(APPEND INPUT_COUNTER_MIGRATIONS "\n    // ${_name}\n    R\"fcitx5sql(${_sql})fcitx5sql\",")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_migration}")
endforeach()
configure_file(database/ic_sql.h.in ic_sql.h @ONLY)
add_library(inputcounter-core STATIC
    database/ic_db.cpp
    database/ic_migrations.cpp
    ic_dbmanager.cpp
    ic_steam.cpp
    ic_text.cpp
)
set_target_properties(inputcounter-core PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(inputcounter-core PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(inputcounter-core PUBLIC
    inputcounter-common
    ICU::uc
)
target_link_libraries(inputcounter-core PRIVATE ${_sqlite})
