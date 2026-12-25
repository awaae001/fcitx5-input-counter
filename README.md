# Fcitx5 Input Counter

English | [简体中文](README.zh-CN.md)

Daily input counting for Fcitx5: keep track of how much you type.

An Fcitx5 addon that adds an `Input Counter` button to the Fcitx status area, with a built-in Qt statistics window.

- Counts `InputContextCommitString` and `InputContextCommitStringWithCursor` events emitted by Fcitx input methods.
- Counts printable keys that Fcitx forwards directly to applications, including ordinary English input.
- Counts Unicode extended grapheme clusters as defined by UAX #29 within each committed event payload, including whitespace and punctuation. For example `👨‍👩‍👧‍👦` counts as one grapheme.
- Counts are buffered in memory and flushed to the database every 60 seconds, on shutdown, and whenever the statistics button is clicked.

## Game input exclusion

Game input exclusion is enabled by default. Printable raw keys and input method commits from a recognized game input context are not counted, so playing games does not skew your statistics. It never consumes or modifies application key events.

- When an input context gains focus, the addon looks for running processes with the same program name and reads the Steam AppID from their environment. No other process environment is read, and nothing is polled in the background.
- The first time you type in a Steam app, a notification asks whether it is a game. Once confirmed, the game and every program it starts are excluded. Other applications are counted as usual while the game is running.
- If the input context has no program name, a notification asks whether it is your game. That answer lasts until the input context is closed.
- Until you answer, input is counted. Dismissed questions are not repeated until Fcitx restarts.
- Answers are stored in the statistics database. Use the `Games` button in the statistics window to change or forget them.

Settings are available in the Fcitx addon configuration, or in `~/.config/fcitx5/conf/inputcounter.conf` (`$XDG_CONFIG_HOME` is respected).

To identify a program, focus its input field and inspect `focus:1` in:

```sh
busctl --user call org.fcitx.Fcitx5 /controller org.fcitx.Fcitx.Controller1 DebugInfo
```

## Build

```sh
cmake --preset release
cmake --build --preset release
```

Build dependencies: CMake (>= 3.21), Ninja, Fcitx5Core and Fcitx5Utils (>= 5.1.13), ICU, SQLite3, Qt6 DBus and Widgets, Gettext.

> [!WARNING]
> Fcitx5 **5.1.13 or newer** is required. Distributions shipping older Fcitx5 (e.g. Ubuntu 24.04 LTS, Debian 13) cannot build this project; use a distro with a current Fcitx5 (Ubuntu 26.04+, Arch, Fedora) or upgrade Fcitx5 first.

## Install

### Arch Linux (AUR)

Install [`fcitx5-input-counter`](https://aur.archlinux.org/packages/fcitx5-input-counter) with an AUR helper, for example:

```sh
paru -S fcitx5-input-counter
```

The addon library must be installed in an Fcitx addon directory. A normal system installation uses:

```sh
sudo cmake --install build-release
fcitx5 -r
```

To build for development:

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

| Path | Contents |
| --- | --- |
| `src/common` | Types and D-Bus names shared by the addon and the viewer |
| `src/core` | Counting, SQLite storage, and Steam game detection |
| `src/addon` | Fcitx addon: events, settings, notifications, D-Bus service |
| `src/viewer` | Qt statistics viewer |
| `tests` | Unit tests |

Please format code with `clang-format` using the repository's `.clang-format`.
