# Changelog

## [Unreleased]

### Added

- Linux desktop player for YouTube Music through `muse-backend`, with artwork,
  playback controls, seeking, volume, shuffle, repeat, and fullscreen mode.
- Search for songs, videos, albums, artists, and playlists. Browse your
  library and listening history, and play or queue tracks and collections.
- Open the queue with Ctrl+J to play, move, remove, or clear entries.
  Duplicate tracks can be managed individually.
- Optional Linux package with a bundled backend. QuickMusic reuses a service
  on the default socket when available, reconnects after interruptions, and
  shuts down the bundled process it started when the window closes.
- Shell, Python, and C++ installers for per-user and system-wide installations.
  Use `--check` to verify the installed executables and backend license.
