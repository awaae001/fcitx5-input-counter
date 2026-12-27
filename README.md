# Fcitx5 Input Counter

English | [简体中文](README.zh-CN.md)

Daily input counting for Fcitx5: keep track of how much you type.

An Fcitx5 addon that adds an `Input Counter` button to the Fcitx status area, with a built-in Qt statistics window.

- Counts `InputContextCommitString` and `InputContextCommitStringWithCursor` events emitted by Fcitx input methods.
- Counts printable keys that Fcitx forwards directly to applications, including ordinary English input.
- Counts each Latin-script word or run of digits as one: `hello world` counts as 2 and `don't` as 1. Every other non-ASCII character, including full-width punctuation, counts as one per extended grapheme cluster (UAX #29): `你好，` counts as 3 and `👨‍👩‍👧‍👦` as 1. ASCII spaces and punctuation are not counted.

It can also exclude input while you are playing games, which is enabled by default. Printable raw keys and input method commits from a recognized game input context are not counted, so playing games does not skew your statistics.

On the first input in each input context, the addon looks for running processes with the same program name and reads the Steam AppID and install directory name (used as the game name) from their environment. The first time you type in a Steam app, a notification asks whether it is a game. Once confirmed, the game and every program it starts are excluded (to keep the logic from getting too complicated). Settings can be changed in the Fcitx addon configuration, or by editing `~/.local/share/fcitx5/input-counter/stats.db` with any web-based SQL editor (`$XDG_DATA_HOME` is respected).

If an input context does not report a program name, a notification also asks whether it is a game.

## Build

```sh
cmake --preset release
cmake --build --preset release
```

Build dependencies: CMake (>= 3.21), Ninja, Fcitx5Core and Fcitx5Utils (>= 5.1.13), ICU, SQLite3, Qt6 DBus and Widgets, Gettext.

> [!WARNING]
> Fcitx5 **5.1.13 or newer** is required. Distributions shipping older Fcitx5 (e.g. Ubuntu 24.04 LTS, Debian 13) cannot build this project; use a distro with a current Fcitx5 (Ubuntu 26.04+, Arch, Fedora) or upgrade Fcitx5 first.

You can also install [`fcitx5-input-counter`](https://aur.archlinux.org/packages/fcitx5-input-counter) with an AUR helper, for example:

```sh
paru -S fcitx5-input-counter
```

The addon library must be installed in an Fcitx addon directory. A normal system installation uses:

```sh
sudo cmake --install build-release
fcitx5 -r
```

Or download a prebuilt package from GitHub Actions and install it with your system package manager. To build for development:

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

| Path | Contents |
| --- | --- |
| `src/common` | Types and D-Bus names shared by the addon and the viewer |
| `src/addon/core` | Counting, SQLite storage, and Steam game detection |
| `src/addon` | Fcitx addon: events, settings, notifications, D-Bus service |
| `src/viewer` | Qt statistics viewer |
| `tests` | Unit tests |

Please format code with `clang-format` using the repository's `.clang-format`.
