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

## Run

Set up your YouTube Music account with `muse-backend setup` if needed. Start
`muse-backend serve` in one terminal and run `./build/quickmuse` in another.

QuickMuse uses `$XDG_RUNTIME_DIR/muse-backend.sock` by default. If
`XDG_RUNTIME_DIR` is unset, it uses `muse-backend/muse-backend.sock` under
`XDG_CONFIG_HOME` or `~/.config`. Use `--socket /path/to/muse-backend.sock` to
connect to a specific instance. The player reconnects automatically when the
socket becomes available.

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
