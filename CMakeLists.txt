cmake_minimum_required(VERSION 3.21)

project(
    fcitx5-input-counter
    VERSION 0.3.1
    LANGUAGES CXX
)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Fcitx5Core 5.1.13 REQUIRED)
find_package(Fcitx5Utils 5.1.13 REQUIRED)
find_package(Fcitx5ModuleDBus REQUIRED)
find_package(Fcitx5ModuleNotifications REQUIRED)
find_package(Gettext REQUIRED)
find_package(ICU REQUIRED COMPONENTS uc)
find_package(SQLite3 REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Core DBus Widgets)

# Sets C++20, -Wall -Wextra, and hidden visibility for every target below.
include("${FCITX_INSTALL_CMAKECONFIG_DIR}/Fcitx5Utils/Fcitx5CompilerSettings.cmake")
include("${FCITX_INSTALL_CMAKECONFIG_DIR}/Fcitx5Utils/Fcitx5Macros.cmake")

include(CTest)

add_subdirectory(src)
add_subdirectory(data)
add_subdirectory(po)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
