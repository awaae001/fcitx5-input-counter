add_library(inputcounter-viewer-core STATIC
    data/chart_query.cpp
    data/chart_range.cpp
)
target_link_libraries(inputcounter-viewer-core PUBLIC
    inputcounter-common
    Qt6::Core
)

add_executable(fcitx5-input-counter-viewer
    main.cpp
    data/session.cpp
    data/statistics_client.cpp
    ui/main_window.cpp
    ui/side_panel.cpp
    ui/charts/bar_chart_widget.cpp
    ui/charts/charts_panel.cpp
    ui/dialogs/custom_range_dialog.cpp
    ui/dialogs/games_dialog.cpp
)
set_target_properties(fcitx5-input-counter-viewer PROPERTIES AUTOMOC ON)
target_link_libraries(fcitx5-input-counter-viewer PRIVATE
    inputcounter-viewer-core
    Qt6::DBus
    Qt6::Widgets
)

install(TARGETS fcitx5-input-counter-viewer DESTINATION "${FCITX_INSTALL_BINDIR}")
