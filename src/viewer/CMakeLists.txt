# Query construction without widgets, so tests need no display.
add_library(inputcounter-viewer-core STATIC
    chart_range.cpp
    statistics_snapshot.cpp
)
target_link_libraries(inputcounter-viewer-core PUBLIC
    inputcounter-common
    Qt6::Core
)

add_executable(fcitx5-input-counter-viewer
    bar_chart_widget.cpp
    custom_range_dialog.cpp
    main.cpp
    main_window.cpp
    main_window_ui.cpp
    statistics_client.cpp
)
set_target_properties(fcitx5-input-counter-viewer PROPERTIES AUTOMOC ON)
target_link_libraries(fcitx5-input-counter-viewer PRIVATE
    inputcounter-viewer-core
    Qt6::DBus
    Qt6::Widgets
)

install(TARGETS fcitx5-input-counter-viewer DESTINATION "${FCITX_INSTALL_BINDIR}")
