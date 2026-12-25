configure_file(inputcounter.conf.in inputcounter.conf @ONLY)

install(FILES "${CMAKE_CURRENT_BINARY_DIR}/inputcounter.conf" DESTINATION "${FCITX_INSTALL_PKGDATADIR}/addon")
install(FILES fcitx5-input-counter-viewer.desktop DESTINATION "${FCITX_INSTALL_DATADIR}/applications")
install(FILES fcitx5-input-counter.svg DESTINATION "${FCITX_INSTALL_DATADIR}/icons/hicolor/scalable/apps")
