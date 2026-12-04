# Changelog

## [Unreleased]

## [1.5.2]

### Changed

- Rename QuickMusic to Paraelio, including the executable, package, desktop
  entry, QML module, and installation paths. Existing users must reinstall
  manually; the previous updater cannot install renamed packages.
- Adopt the Paraelio logo set as the application icon and repository artwork,
  replacing the previous placeholder icon.

## [1.5.1]

### Fixed

- Find LibreWolf accounts when the browser keeps its profiles in the nested
  `librewolf/librewolf` XDG configuration directory, including Flatpak
  installations. Requires Muse Backend 1.4.1.

## [1.5.0]

### Added

- Discover installed browsers from XDG desktop entries and the system default
  from `mimeapps.list`, marking unavailable choices and pre-selecting the
  default browser.
- Launch native and Flatpak browsers through their desktop entries instead of a
  hard-coded executable list.
- Explain account lookup and setup failures with the backend's typed error
  codes, while keeping the previous behavior with older backends.

## [1.4.5]

### Fixed

- Recognize managed installations reached through a symlinked parent directory
  and resolve desktop and icon links by their destinations. Explain why
  automatic updates are unavailable instead of showing a generic message.
- Discover updates from a static release manifest without consuming the GitHub
  REST API quota. Preserve version, platform, size and checksum validation.
- Retry release draft discovery when GitHub has not listed a newly created draft.

## [1.4.1]

### Fixed

- Extract the bundled Muse Backend in a private user cache when launching
  Paraelio or checking an update. Report when the cache is unavailable or
  out of space.
- If v1.4.0 cannot verify the update because its temporary directory is
  unwritable, run `./install.sh --update` from the verified v1.4.1 archive.

## [1.4.0]

### Added

- Check GitHub Releases in Preferences and download verified Linux x86_64
  updates for the per-user desktop installation. Install Paraelio and the
  bundled Muse Backend together and restart from the existing launcher.
- Migrate a v1.3.0 desktop installation with the v1.4.0 archive's installer
  using `--update`. The update preserves user data and restores the previous
  bundle if the replacement fails its local startup check.

## [1.3.0]

### Added

- Connect a locally configured Google Desktop OAuth client from the account
  dialog and browse official YouTube playlists and items with read-only access.
- Show consent, denial, cancellation, timeout and expired authorization
  states. Disconnect Google separately from the YouTube Music playback
  account. The app requires a locally configured Desktop OAuth client.

## [1.2.0]

### Added

- Open **Downloads** (Ctrl+D) to preview, save and play eligible Wikimedia
  Commons audio offline. The library retains the creator, source page and
  license. Transfers show progress and support cancellation and retry.
- Play and remove saved recordings without a network connection. Saved
  recordings remain available after clearing the streaming cache.

## [1.1.0]

### Added

- Open **Letra** on the Now Playing screen to see time-synchronized lyrics
  or plain text. The panel follows playback across pauses and seeks, shows
  provider attribution, and lets you scroll independently and resume following.
- Lyrics require a compatible Muse Backend. The panel reports unavailable
  and instrumental tracks and offers a retry after lookup errors.

## [1.0.0]

### Added

- Linux desktop player for YouTube Music through `muse-backend`, with artwork,
  playback controls, seeking, volume, shuffle, repeat, and fullscreen mode.
- Search for songs, videos, albums, artists, and playlists. Browse your
  library and listening history, and play or queue tracks and collections.
- Open search with Ctrl+F, toggle fullscreen with F11, and open the queue
  with Ctrl+J. Play, move, or remove individual queue entries, including
  duplicate tracks, or clear the entire queue.
- Optional Linux package with a bundled backend. Paraelio reuses a service
  on the default socket or starts its bundled backend if the socket is
  unavailable at startup. It reconnects after interruptions and shuts down
  the process it started when the window closes. Use `--socket` to select
  a specific backend instance.
- Browse personalized recommendations from the Home page, open supported
  collections, and start a radio from a track. Failed or empty radio lookups
  leave the current playback queue intact.
- Publish a versioned Linux x86_64 archive from a Paraelio version tag.
  Each build bundles the latest Muse Backend from `main`, records both source
  revisions, and includes a SHA-256 checksum.
- Shell, Python, and C++ installers for per-user and system-wide installations.
  Use `--check` to verify the installed executables and backend license.
- Playback preferences for autoplay, YouTube Music history sync, and MPRIS,
  with an in-app restart for the bundled backend started by Paraelio.
- Browser sign-in, account selection, reauthentication, and sign-out from
  the app.
- Private playlist creation, renaming, and deletion, plus track addition and
  removal with support for duplicate occurrences.
- Per-user Linux application-menu installation from the release archive.
- Audio cache usage, enablement, and confirmed clearing from Preferences.
- Optional pywal appearance with the existing artwork-derived theme as
  the default and fallback.
- GPLv3 license and artwork credits included in the Linux package.

### Changed

- The app is now named Paraelio. Launch it with `paraelio`. Packaged
  installations keep the bundled backend in `paraelio-runtime/` beside
  the executable.
