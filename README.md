# QuickMuse

QuickMuse is a Linux desktop player for [muse-backend](../muse-backend/API.md).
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
Then configure a QuickMuse build with that checkout and stage the installation.

```sh
cmake -S . -B build/package -DCMAKE_BUILD_TYPE=Release \
  -DMUSE_BACKEND_DIR="$(cd ../muse-backend && pwd)"
cmake --build build/package
cmake --install build/package --prefix "$PWD/build/quickmuse-linux"
tar -czf build/quickmuse-linux.tar.gz -C build quickmuse-linux
```

The archive contains a relocatable directory. Keep `quickmuse-runtime/` beside
`quickmuse` after extracting or moving it. That runtime directory contains the
backend executable and its license. The current backend executable adds about
124 MiB before compression.

The target system needs Qt 6.7 or newer with Qt Network, Qt Quick, Quick
Controls, and the Qt Quick Effects and Shapes QML modules, plus the system
`libmpv` shared library. Build both executables for the target architecture
and a compatible Linux distribution.

Set up YouTube Music with the bundled executable if you need to authenticate.
Existing account and session files are reused from the usual XDG locations.

```sh
./quickmuse-linux/bin/quickmuse-runtime/muse-backend setup
./quickmuse-linux/bin/quickmuse
```

## Run

The packaged QuickMuse reuses a backend listening on the default socket. If
the socket is missing or refuses the first connection, QuickMuse starts the
bundled backend. Closing the window gives a backend started by QuickMuse up
to 10 seconds to shut down and save the session. An already running service
continues running after QuickMuse closes.

For a development build with an empty `MUSE_BACKEND_DIR`, set up your account
with `muse-backend setup` if needed. Start `muse-backend serve` in one terminal
and run `./build/quickmuse` in another.

QuickMuse uses `$XDG_RUNTIME_DIR/muse-backend.sock` by default. If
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
