# Fcitx5 Input Counter

English | [简体中文](README.zh-CN.md)

An Fcitx5 addon that counts committed Unicode extended grapheme clusters and stores hourly totals in a local SQLite database.

The addon adds an `Input Counter` button to the Fcitx status area. Clicking it opens a Qt viewer window that shows totals (total / today / last 24 hours / last 7 days) and bar charts for the last 24 hours, 7 days, 30 days, 12 months, or all recorded years.Seven-day data uses six-hour bars.

A custom chart accepts a start time, end time, and scale from one hour through one month. The viewer can also clear all recorded statistics.

- Counts `InputContextCommitString` and `InputContextCommitStringWithCursor` events emitted by Fcitx input methods.
- Counts printable keys that Fcitx forwards directly to applications, including ordinary English input.
- Counts Unicode extended grapheme clusters as defined by UAX #29 within each committed event payload, including whitespace and punctuation. For example `👨‍👩‍👧‍👦` counts as one grapheme.
- Counts are buffered in memory and flushed to the database every 60 seconds, on shutdown, and whenever the statistics button is clicked.

## Game input exclusion

Game input exclusion is enabled by default. Printable raw keys and input-methodcommits from a recognized game input context are not counted. It never consumes or modifies application key events.

- Every process carrying a game's Steam AppID contributes its executable names; these are matched exactly against Fcitx's input-context program name. Multiple processes and windows of one game are therefore supported.
- Switching to a recognized browser, chat client, or other non-game application restores normal counting even while the game remains open in the background.
- If the input-context program name is empty, a matching running Steam game excludes that context as a fallback. This fallback can be disabled.

Settings are available in the Fcitx addon configuration, or in `~/.config/fcitx5/conf/inputcounter.conf` (`$XDG_CONFIG_HOME` is respected):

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

## Development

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

Code is formatted with `clang-format` using the repository's `.clang-format`.
