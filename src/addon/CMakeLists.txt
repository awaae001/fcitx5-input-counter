add_subdirectory(core)

add_library(inputcounter MODULE
    addon.cpp
    dbus_service.cpp
    game_input_filter.cpp
    main.cpp
)
set_target_properties(inputcounter PROPERTIES PREFIX "")
target_compile_definitions(inputcounter PRIVATE
    INPUT_COUNTER_VIEWER_PATH="${FCITX_INSTALL_BINDIR}/fcitx5-input-counter-viewer"
)
target_link_libraries(inputcounter PRIVATE
    inputcounter-core
    Fcitx5::Core
    Fcitx5::Module::DBus
    Fcitx5::Module::Notifications
)

install(TARGETS inputcounter DESTINATION "${FCITX_INSTALL_LIBDIR}/fcitx5")
