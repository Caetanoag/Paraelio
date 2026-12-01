# QuickMusic

QuickMusic is a Linux desktop player for [muse-backend](../muse-backend/API.md).
The Qt Quick interface takes its circular artwork, blurred backdrop,
artwork-derived accents, and compact control bar from the Muse Quickshell overlay.
The radial markers show track progress.

## Build

Install CMake 3.21 or newer, a C++17 compiler, and Qt 6.7 or newer with Qt
Network, Qt Quick, Quick Controls, and the Qt Quick Effects and Shapes QML
modules.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Package for Linux

Build `dist/muse-backend` in the backend checkout using its
[standalone build instructions](../muse-backend/DEVELOPMENT.md#development-validation-and-packaging).
Then configure a QuickMusic build with that checkout and stage the installation.

```sh
cmake -S . -B build/package -DCMAKE_BUILD_TYPE=Release \
  -DMUSE_BACKEND_DIR="$(cd ../muse-backend && pwd)" -DCMAKE_INSTALL_BINDIR=bin
cmake --build build/package
cmake --install build/package --prefix "$PWD/build/quickmusic-linux"
tar -czf build/quickmusic-linux.tar.gz -C build quickmusic-linux
```

The archive contains a relocatable directory. Keep `quickmusic-runtime/` beside
`quickmusic` after extracting or moving it. That runtime directory contains the
backend executable and its license. The current backend executable adds about
124 MiB before compression.

The target system needs Qt 6.7 or newer with Qt Network, Qt Quick, Quick
Controls, and the Qt Quick Effects and Shapes QML modules, plus the system
`libmpv` shared library. Build both executables for the target architecture
and a compatible Linux distribution.

Set up YouTube Music with the bundled executable if you need to authenticate.
Existing account and session files are reused from the usual XDG locations.

```sh
./quickmusic-linux/bin/quickmusic-runtime/muse-backend setup
./quickmusic-linux/bin/quickmusic
```

## Install on Linux

After compiling the package build, choose one of these installers and run it
from the checkout root. Each uses `build/package` by default.

```sh
./scripts/install.sh --local
./scripts/install.py --local
c++ -std=c++17 -O2 "$PWD/scripts/install.cpp" -o build/install-quickmusic
./build/install-quickmusic --local
```

The C++ compile command uses the absolute source path so the installer can
find the checkout when launched from another directory. The Python installer
requires Python 3.

All three installers accept the same options. Use `--local` to install under
`$HOME/.local/bin` or `--global` to install under `/usr/local/bin`. Run the
installer as your regular user. For a global install it calls `sudo` when
copying to a destination that requires elevated permissions. Use `--help` to
see the available options.

Use `--build-dir PATH` to select another compiled package build. The build
must have `MUSE_BACKEND_DIR` set and `CMAKE_INSTALL_BINDIR=bin`.

```sh
./scripts/install.sh --local --build-dir "/path/to/package build"
./scripts/install.py --local --check
./build/install-quickmusic --global --check
```

Installation places `quickmusic-runtime/muse-backend` and
`quickmusic-runtime/LICENSE` next to `quickmusic` in the selected bin directory.
The installers check that both executables run with `--version` and that the
license is readable and nonempty. Use `--check` with either destination to run
these checks on an existing installation without copying files or accessing
the build. The version checks do not cover playback sessions, login, or all
runtime dependencies.

## Run

The packaged QuickMusic reuses a backend listening on the default socket. If
the socket is missing or refuses the first connection, QuickMusic starts the
bundled backend. Closing the window gives a backend started by QuickMusic up
to 10 seconds to shut down and save the session. An already running service
continues running after QuickMusic closes.

For a development build with an empty `MUSE_BACKEND_DIR`, set up your account
with `muse-backend setup` if needed. Start `muse-backend serve` in one terminal
and run `./build/quickmusic` in another.

QuickMusic uses `$XDG_RUNTIME_DIR/muse-backend.sock` by default. If
`XDG_RUNTIME_DIR` is unset, it uses `muse-backend/muse-backend.sock` under
`XDG_CONFIG_HOME` or `~/.config`. Use `--socket /path/to/muse-backend.sock` to
connect exclusively to a specific instance. The player reconnects
automatically when the socket becomes available.

- **Ctrl+F** opens search. Press **Enter** to submit.
- **Ctrl+J** opens or closes the playback queue. Use **↑/↓** to select a track,
  **Enter** to play it, and **Delete** to remove it.
- **←/→** move between the main playback controls when they have focus.
- **F11** toggles fullscreen. Pass `--fullscreen` to start in fullscreen.

Playing a track from search, library, or history replaces the current queue.
Use **Adicionar à fila** to append tracks and keep the current playback. In the
queue, play and remove operations use occurrence IDs so duplicate tracks can be
managed individually.

The fallback artwork comes from the Muse Quickshell overlay. Playback,
YouTube Music authentication, and session persistence are handled by
`muse-backend`.
