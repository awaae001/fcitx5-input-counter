// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_DBUS_PROTOCOL_H
#define FCITX5_INPUT_COUNTER_DBUS_PROTOCOL_H

//! Names the D-Bus interface shared by the addon and the viewer.

namespace inputcounter::dbus {

inline constexpr char kService[] = "org.fcitx.Fcitx5";
inline constexpr char kPath[] = "/inputcounter";
inline constexpr char kInterface[] = "org.fcitx.Fcitx.InputCounter1";
inline constexpr char kUnavailableError[] =
    "org.fcitx.Fcitx.InputCounter1.Error.DataUnavailable";

} // namespace inputcounter::dbus

#endif // FCITX5_INPUT_COUNTER_DBUS_PROTOCOL_H
