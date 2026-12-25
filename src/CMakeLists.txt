# Include root and definitions shared by the addon and the viewer.
add_library(inputcounter-common INTERFACE)
target_include_directories(inputcounter-common INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_definitions(inputcounter-common INTERFACE
    FCITX_GETTEXT_DOMAIN="fcitx5-input-counter"
    INPUT_COUNTER_LOCALEDIR="${FCITX_INSTALL_LOCALEDIR}"
)
target_link_libraries(inputcounter-common INTERFACE Fcitx5::Utils)

add_subdirectory(core)
add_subdirectory(addon)
add_subdirectory(viewer)
