<div align="center">

# QuickMusic

**A native YouTube Music player for Linux.**

A desktop music experience built with C++ and Qt Quick, featuring artwork-driven visuals, personalized discovery and keyboard-friendly playback controls.

[![Release](https://img.shields.io/github/v/release/Caetanoag/quickmusic?style=flat-square)](https://github.com/Caetanoag/quickmusic/releases/latest)
![Linux](https://img.shields.io/badge/platform-Linux-555?style=flat-square)
![C++](https://img.shields.io/badge/C%2B%2B-17-555?style=flat-square)
![Qt](https://img.shields.io/badge/Qt-6.7%2B-555?style=flat-square)

[Download](https://github.com/Caetanoag/quickmusic/releases/latest) · [Features](#features) · [Getting started](#getting-started) · [Architecture](#architecture) · [Development](#development)

Add a screenshot here once available: <img src="assets/player.png" alt="QuickMusic player" width="850">

</div>

## Overview

QuickMusic brings YouTube Music to the Linux desktop through a native Qt Quick interface. Its design originates from the Muse Quickshell overlay, combining circular album artwork, radial playback progress, a blurred backdrop and colors derived from the current track.

The application separates the graphical interface from playback and account management through Muse Backend, a dedicated service responsible for music playback, authentication, library access and session persistence.

## Features

| Feature                  | Description                                                                          |
| ------------------------ | ------------------------------------------------------------------------------------ |
| Native desktop interface | Qt Quick interface with circular artwork, dynamic accents and a compact control bar. |
| Music discovery          | Browse personalized recommendations for your signed-in account.                      |
| Search                   | Search for tracks and collections.                                                   |
| Library and history      | Access your library and playback history.                                            |
| Playback queue           | Append, play and remove individual queue entries, including duplicate tracks.        |
| Track radio              | Start a radio queue from a track or the player.                                      |
| Session persistence      | Account and session state managed by the backend.                                    |
| Keyboard navigation      | Search, queue navigation, playback controls and fullscreen shortcuts.                |
| Backend integration      | Reuse an existing backend service or start the bundled executable automatically.     |

<img src="assets/queue.png" alt="Playback queue">
<img src="assets/search.png" alt="Music search">

## Getting started

### Download

Download the Linux x86_64 archive and its checksum from [GitHub Releases](https://github.com/Caetanoag/quickmusic/releases/latest).

Extract the archive and run the included installer as your regular user. Replace `<archive>` with the downloaded filename.

```sh
tar -xzf <archive>
./quickmusic-linux/install.sh
```

Open **QuickMusic** from your application menu. The installer includes the backend and registers the desktop launcher.

### Account setup

If account setup is required, run the bundled backend before opening the player:

```sh
"${XDG_DATA_HOME:-$HOME/.local/share}/quickmusic-installation/bin/quickmusic-runtime/muse-backend" setup
```

You can also connect an account from QuickMusic's account dialog. It lists the
browsers supported by the running backend, marks the ones detected on this
system, and pre-selects the desktop's default browser. Flatpak browsers are
launched with `flatpak run`. Sign in to YouTube Music in the browser, then
return to QuickMusic and search for the account.

### Runtime requirements

- Linux x86_64 for the distributed archive.
- Qt runtime at least as recent as the version used to build the archive, including the required QML modules and the appropriate Wayland or X11 platform plugin.
- `libmpv.so.2`, a shell and GNU coreutils.

Archive installation and removal were tested on Arch Linux x86_64 with Qt 6.12.0 and mpv 0.42.0. Interactive Wayland and X11 launcher checks remain pending in the supplied documentation.

### Uninstall

Close QuickMusic and run:

```sh
"${XDG_DATA_HOME:-$HOME/.local/share}/quickmusic-installation/install.sh" --uninstall
```

Account settings, sessions, history and cache are preserved. Uninstall an older archive installation before installing a replacement.

## Keyboard shortcuts

| Shortcut  | Action                                     |
| --------- | ------------------------------------------ |
| `Ctrl+F`  | Open search                                |
| `Ctrl+J`  | Toggle playback queue                      |
| `↑` / `↓` | Select a queue entry                       |
| `Enter`   | Submit search or play selected queue entry |
| `Delete`  | Remove selected queue entry                |
| `←` / `→` | Navigate focused playback controls         |
| `F11`     | Toggle fullscreen                          |

## Architecture

```mermaid
flowchart TD
    UI[QuickMusic · C++ / Qt Quick] <-->|Unix socket IPC| Backend[Muse Backend]
    Backend --> Music[YouTube Music]
    Backend --> MPV[libmpv]
    Backend --> State[Account and session state]
```

QuickMusic is the presentation layer. Muse Backend handles playback, authentication, library operations and persistent sessions. The two processes communicate over a local Unix socket.

The packaged player automatically starts its bundled backend when necessary, reconnects when the selected socket becomes available and leaves an independently running backend untouched when the window closes.

The backend repository is currently private. Release archives include the executable; building a complete package from source requires access to the backend distribution.

## Development

### Build from source

Requirements: CMake 3.21+, a C++17 compiler, Qt 6.7+ with Qt Network and the `QtQuick`, `QtQuick.Controls`, `QtQuick.Layouts`, `QtQuick.Effects` and `QtQuick.Shapes` modules.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

For an unbundled development build, start `muse-backend serve` separately, then run `./build/quickmusic`.

### Tests

See the [testing guide](docs/TESTING.md) for local Python and C++/Qt tests,
packaged validation and the release checklist.

## Documentation

- [Testing guide](docs/TESTING.md) — local tests and release validation.
- [Technical reference](docs/REFERENCE.md) — installation, packaging, runtime configuration and release workflows.
- [Changelog](CHANGELOG.md) — user-visible changes.
- [Releases](https://github.com/Caetanoag/quickmusic/releases) — downloadable builds.

## Acknowledgments

QuickMusic's visual design is derived from the Muse Quickshell overlay. The project uses Qt Quick and Muse Backend with libmpv for playback.

QuickMusic is an independent project and is not affiliated with YouTube or Google.
