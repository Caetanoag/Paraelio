# Agent guidelines

## Purpose and scope

- QuickMuse is a Linux desktop client built with C++17, Qt 6.7+, and QML.
  Playback, YouTube Music authentication, and session persistence belong to
  `muse-backend`. Use the backend's documented IPC commands for those operations.
- Use [README.md](README.md) for build and run instructions and the
  [backend IPC reference](../muse-backend/API.md) for the protocol.

## Working practices

- Read the relevant implementation and tests before editing. Prefer small,
  explicit changes, standard-library or Qt facilities, and existing project
  patterns. Explain the approach before substantial changes.
- Preserve unrelated work and data. Keep credentials, tokens, personal paths,
  and machine-specific settings out of the repository.
- Keep changes within this project unless the user authorizes a broader scope.
  Obtain explicit authorization for destructive operations, commits, pushes,
  or Git history changes. Use concise English Conventional Commit messages
  and keep each commit focused when commits are authorized.
- Write code, identifiers, comments, and technical documentation in English.
  Respond to the user in Brazilian Portuguese unless asked otherwise.

## Architecture

- `src/SocketClient.cpp` handles asynchronous local socket requests, framing,
  timeouts, and transport errors. `src/PlayerController.cpp` coordinates
  playback, queue, browsing, and reconnection.
- `src/Artwork.cpp` handles artwork loading and colors. `qml/` contains the
  interface and interaction components. Keep network and IPC waits off the UI
  thread.

## Behavioral invariants

- Preserve the backend's newline-delimited JSON protocol, with one request
  and one response per connection. Validate replies before applying state.
  Keep credentials and authenticated URLs out of logs.
- Treat `events` as a signal to refresh snapshots. Discard stale replies after
  reconnecting, and associate queue snapshots and entry IDs with the current
  server instance.
- Queue indices refer to current visible order. Use entry IDs to target
  individual occurrences, including duplicate tracks. A track can keep
  playing after its queue occurrence is removed.
- A timed-out backend mutation may have succeeded. Refresh the relevant state
  before retrying.

## Validation

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

For runtime changes, exercise the affected flow against a local backend when
available. Use an authorized test account for live authentication checks.
Report checks actually run and unresolved limitations.
