# Pull Request Specifications

## PR 01 — Publish QuickMusic with the Latest Muse Backend

Use `feature-bundled-backend-release` with `main` as its base.

PR title — `feat: publish QuickMusic with the bundled backend`

### Overview

Automate the existing CMake installation and relocatable Linux archive in
GitHub Actions. The release destination is the public
[Caetanoag/quickmusic](https://github.com/Caetanoag/quickmusic) repository.
Distribution of the compiled backend is approved.

### Motivation

Today, packaging requires a separate manual build of `dist/muse-backend`.
The resulting archive provides no source revision for that executable. The
backend's Python version string can stay the same across commits, so the
commit SHA identifies the bundled revision.

### Dependencies

- A GitHub Actions environment in `Caetanoag/quickmusic` restricted to
  `main` and version tags, with a read-only credential for
  `Caetanoag/muse-backend`. Scope release write permission to the publishing
  job.
- A Linux x86_64 runner with the system `libmpv` library, CMake 3.21+, a
  C++17 toolchain, and Qt 6.7+ with the QML runtime modules used by QuickMusic.

### Scope

- Run the pipeline on QuickMusic version tags of the form `vMAJOR.MINOR.PATCH`
  that point to a commit on `main`. Allow a manual run on `main` for build
  validation and on an eligible tag for publishing or retrying.
- Check out the exact QuickMusic ref. Resolve the private backend's `main`
  once per build and use that exact commit through compilation, verification,
  and packaging. Build with `scripts/build_binary.py` and stage the app using
  `MUSE_BACKEND_DIR` and `cmake --install`.
- Generate a versioned `.tar.gz`, a SHA-256 checksum, and metadata inside
  the archive with both commit SHAs and executable versions.
- Publish the verified assets together on the corresponding QuickMusic
  release. Serialize publication for each tag and preserve published assets
  on reruns. Keep the private checkout and credential out of logs and
  uploaded artifacts.

### Acceptance Criteria

- [ ] A manual run on `main` builds and checks the archive without creating
  a release. A version-tag run publishes that tag only after verification.
- [ ] The unpacked archive contains `bin/quickmusic`,
  `bin/quickmusic-runtime/muse-backend`, and
  `bin/quickmusic-runtime/LICENSE`. Both executables report their versions,
  the QuickMusic version matches its release tag, the metadata matches both
  checked-out commits, and the checksum verifies against the archive.
- [ ] The backend process integration test runs against the packaged binary
  via `MUSE_TEST_BINARY`. An isolated smoke check confirms that the packaged
  QuickMusic launches the bundled service, receives an IPC response, and
  shuts down the service it started.
- [ ] Failed checkout, build, or validation prevents publication. A retry
  can finish an incomplete draft without combining assets from different
  builds. A retry of a published release preserves its assets.
- [ ] Review the workflow diff and validate its syntax. Document release
  tagging, manual runs, required credential scope, the tested Linux
  baseline, and how to verify the downloaded package.

### Out of Scope

- Builds triggered by backend changes alone, in-app updates, and additional
  operating systems, architectures, or package formats.
- Changes to local installation scripts or runtime backend selection.

### Known Limitations

QuickMusic reuses a backend already listening on its default socket. The
archive's recorded backend revision describes the bundled executable.

### Verification Results

- Local Release build and archive extraction passed with a freshly built
  backend. Verified both executable versions, source SHAs, the bundled
  license, and the SHA-256 checksum.
- Four publication tests passed against a simulated GitHub CLI. Validated
  workflow YAML, Bash syntax, and Ruff checks for the Python tests.
- The packaged backend translation test passed. The two real IPC and MPRIS
  cases stopped at D-Bus startup because the local sandbox denied the socket
  bind. The GUI lifecycle test needs an Xvfb runner.
- GitHub Actions validation on Ubuntu 24.04, the GUI lifecycle test, and
  release publication are pending.

## PR 02 — Runtime Recovery

Branch `feature-runtime-recovery` from `main`.

PR title — `fix: recover the bundled backend after a crash`

### Motivation and Scope

The client already reconnects to IPC, but only its first connection attempt
can start the bundled process. After feature 01, extend that lifecycle with
bounded recovery for the process QuickMusic owns. Reuse the existing IPC
framing, event polling, and snapshot validation.

### Acceptance Criteria

- [ ] Stop the bundled backend during playback. The client restarts it with
  bounded attempts, reconnects, and requests fresh state and queue snapshots.
  After repeated failures, the UI offers a recovery action.
- [ ] A server reached through the default socket or an explicit `--socket`
  stays running when QuickMusic reconnects or closes if the app did not
  start it.
- [ ] Malformed or incompatible IPC receives an actionable message.
  Replies from an old instance are discarded. A lost mutation reply causes
  a state refresh before a retry, with no automatic replay.
- [ ] Cover process recovery and stale or incompatible replies in regression
  tests. Record the build and the real bundled-process check separately.

### Out of Scope

Account UI, new playback commands, and restarts of independently managed
services.

### Verification Results

- The Release build with the bundled backend and both Qt Test targets compiled.
- The seven Python installer and release publication tests passed.
- The discovery and recovery Qt tests could not open Unix sockets in the
  local sandbox. Run CTest on a host with Unix socket access.
- The packaged backend crash smoke test could not start because the sandbox
  denied binding the D-Bus socket. The real bundled process check is pending.

## PR 04 — Authentication and Onboarding

Branch `feature-account-onboarding` from `main`.

PR title — `feat: guide YouTube Music sign-in from the desktop app`

### Motivation and Scope

After features 02 and 03, replace the terminal setup prompt with a GUI flow
for a single active account. Guide browser sign-in and select from accounts
returned by the backend. Reuse `auth_status`, `auth_accounts`, and
`auth_setup` with the session lifecycle in
[Muse Backend PR 03](https://github.com/Caetanoag/muse-backend/blob/main/PRS.md#pr-03--account-session-lifecycle).

### Acceptance Criteria

- [ ] In a clean profile, the user can sign in through a supported browser,
  select the intended account in QuickMusic, and open its library without
  invoking backend commands.
- [ ] The account screen supports switching, sign-out, and reauthentication.
  After sign-out or a successful switch, views associated with the
  previous account are cleared or reloaded.
- [ ] Cancellation, an expired session, and network failure produce distinct
  UI states with a way to continue. An unsuccessful switch keeps the
  previous session available.
- [ ] Cover the states with test IPC replies. Verify the first launch and
  reauthentication with an authorized account in a documented browser.

### Out of Scope

Multiple active profiles, manual cookie and header entry in the GUI, and
changing the browser's Google session on sign-out.

### Verification Results

- The Release build, QML lint and offscreen application startup passed.
- The account test target passed six cases with simulated IPC replies for
  first sign-in, account selection, expiry, network failure, cancellation,
  failed switches, sign-out, and lost replies across reconnects.
- The QML dialog test selects a specific account, cancels reauthentication,
  and confirms sign-out through the actual controls.
- The seven Python installer and release publication tests passed. The
  discovery and runtime recovery targets could not open Unix sockets in the
  local sandbox.
- First launch and reauthentication with an authorized account in Firefox
  remain pending. Follow [Sign in](README.md#sign-in) from a clean profile.

## PR 05 — Linux Desktop Installation

Branch `feature-linux-desktop-installation` from `main`.

PR title — `feat: install QuickMusic in the Linux application menu`

### Motivation and Scope

After feature 01, provide one supported per-user installation and removal
path from the downloaded archive. Install a `.desktop` entry and app icon
with the existing executable and bundled runtime.

### Acceptance Criteria

- [ ] Install from the archive as a regular user on a documented Linux
  baseline with its runtime dependencies. The installation requires
  neither a source checkout nor compilation tools.
- [ ] Open QuickMusic from the application menu with its expected name and
  icon. Record launch and close results in supported Wayland and X11
  sessions.
- [ ] Uninstall the files owned by the installation. Preserve user
  configuration, sessions, history, and cache.
- [ ] Document install, uninstall, runtime dependencies, and the tested
  baseline. Record package and real desktop checks separately.

### Out of Scope

New distribution formats, system-wide installation from the release
archive, and changes to development installers.

### Verification Results

<!-- Record executed checks and unresolved limitations. -->

## PR 06 — Playlist Lifecycle

Branch `feature-playlist-lifecycle` from `main`.

PR title — `feat: manage playlist creation, naming, and deletion`

### Motivation and Scope

After feature 04, use the existing playlist IPC commands to manage the
lifecycle of playlists in the library.

### Acceptance Criteria

- [ ] Create a private playlist from the library, rename it, and verify
  both changes after the library refreshes.
- [ ] Confirm deletion in the GUI. Cancelling preserves the playlist.
  Confirming deletion removes it from the refreshed library.
- [ ] An uneditable playlist or a rejected request receives a clear
  message. A lost response causes a refresh before a retry.
- [ ] Cover successful, declined, and failed operations with test IPC
  replies and document the available actions.

### Out of Scope

Track membership, playlist privacy editing, and changes to collection
browsing or rating controls.

### Verification Results

- The Release build, QML lint and offscreen startup passed. The six account
  regressions and seven Python installer and release tests also passed.
- Eight playlist cases passed with simulated IPC replies. They cover
  private creation, rename, deletion confirmation and cancellation, read-only
  playlists, rejected operations, and a refresh before retry after a lost reply.
- Discovery and runtime recovery tests could not bind Unix sockets in the
  local sandbox.
- Live YouTube Music verification is pending. With an authorized test
  account, create and rename a private playlist, cancel deletion, then
  confirm deletion and check each result in the refreshed library.

## PR 07 — Playlist Tracks

Branch `feature-playlist-tracks` from `main`.

PR title — `feat: add and remove tracks in playlists`

### Motivation and Scope

After feature 06, let users maintain the tracks in their playlists from
the current track or a browsing result. Reuse `playlist_add` and
`playlist_remove`. Use the occurrence ID from the playlist response.

### Acceptance Criteria

- [ ] Add a track from playback or browsing to an owned playlist and
  verify it appears when the playlist view refreshes.
- [ ] Given two occurrences of the same track, remove the one the user
  selected by passing its `videoId` and `setVideoId`. The other remains.
- [ ] When a reply is lost after a mutation, reload the playlist before
  allowing another attempt. Cover this and duplicate occurrences in tests.
- [ ] Verify that play, enqueue, and like/unlike still work in the affected
  views.

### Out of Scope

Playlist track reordering, bulk editing, and additional rating controls.

### Verification Results

- The Release build, QML lint, offscreen startup, and seven Python tests passed.
- All four CTest targets passed. The playlist cases cover owned destinations,
  single-occurrence removal, and a playlist refresh before another attempt
  after a lost reply.
- The socket integration test sends an addition and a removal for one of
  two duplicate tracks, drops the removal reply, and verifies the refreshed
  playlist. It also verifies play, queue addition, like, and unlike.
- Live YouTube Music verification is pending. With a test account, add a
  track from the player and from search, remove one of two duplicate
  occurrences, and check the refreshed playlist.

## PR 08 — Playback Preferences

Branch `feature-playback-preferences` from `main`.

PR title — `feat: configure playback preferences from QuickMusic`

### Motivation and Scope

After feature 02, use `config_get` and `config_update` to expose autoplay,
YouTube Music history sync, and MPRIS. Apply the existing restart contract
through the managed backend lifecycle.

The Preferences dialog sends only the settings the user changed. Saving
keeps the current playback session running. A separate restart action
reconnects to the bundled backend and reads the saved settings back.

### Acceptance Criteria

- [x] The screen loads existing values. Changes survive a relaunch and the
  app shows a save error if the backend rejects them.
- [x] After saving, the app can restart the bundled process it owns and
  reconnect to it. Verify the active settings after restart. For an external
  backend, show that changes take effect the next time it starts.
- [ ] Verify autoplay at queue end, history sync disabled on an authorized
  test account, and MPRIS disabled in a test desktop session. Cover save
  failures and restart handling with regression tests.

### Out of Scope

Cache controls, runtime updates to the backend settings protocol, and
settings for optional integrations other than the pywal theme preference in
PR 12.

### Verification Results

- The Release build, QML lint, offscreen startup, and seven Python tests passed.
- All five CTest targets passed. The preferences tests cover save rejection,
  a lost save reply, and the dialog's retry and restart actions. The socket
  tests verify persisted values after a managed process restart and keep an
  independent service running.
- Six Muse Backend autoplay tests passed with simulated radio results.
- In an isolated D-Bus session with the real backend, `playerctl` saw MPRIS
  before the configuration change and no longer listed it after restart.
  IPC readback also returned the saved autoplay and history-sync values.
- History sync still needs a live check. With an authorized YouTube Music
  test account, disable history sync, apply the preferences, and play a
  track through. Confirm it appears in local history and does not appear in
  the account's YouTube Music history.

### Screenshot

![Playback preferences after saving, with the restart action available](https://raw.githubusercontent.com/Caetanoag/quickmusic/ed0f0d78fdb573b9f6ef658e938cd2861ec7b4e4/docs/images/playback-preferences.png)

## PR 09 — Cache Management

Branch `feature-cache-management` from `main`.

PR title — `feat: expose audio cache controls in settings`

### Motivation and Scope

After feature 08, reuse its settings and restart behavior for cache
enablement. Use `cache_status` for usage and `cache_clear` for a confirmed
clear.

The Preferences dialog displays cached audio size and can refresh it on
demand. Clear requests require a separate confirmation. QuickMusic checks
usage again after success, rejection, or a lost reply.

### Acceptance Criteria

- [x] Display usage from the backend and persist the enabled setting.
  Apply changes through the preferences flow.
- [x] Confirm before clearing cached audio. Cancelling preserves the cache.
  On success the UI refreshes usage and preserves session and settings.
- [x] Cover cancellation, a failed clear, and usage refresh after success.

### Out of Scope

Offline playback and per-track cache controls.

### Verification Results

- The Release build, QML lint, offscreen startup, and seven Python tests passed.
- All five CTest targets passed. Tests cover cancelling without sending a
  request, reconciling usage after success or failure, rejecting invalid
  usage, and preserving unsaved edits while clearing. The runtime test
  verifies the cache setting across a managed process restart.
- A real Muse Backend in an isolated profile reported the size of two
  seeded cache entries, rejected a clear without confirmation, and deleted
  the entries after confirmation. This passed with caching enabled and
  after restart with caching disabled. The queue and files for the saved
  session, synthetic sign-in, and configuration were unchanged by clearing.

### Screenshot

![Audio cache setting and usage in QuickMusic Preferences](https://raw.githubusercontent.com/Caetanoag/quickmusic/0fd1681bbbf295cb1b0d644138d86dd93684bf6a/docs/images/audio-cache-preferences.png)

## PR 11 — Discovery UI

Branch `feature-discovery-ui` from `main`.

PR title — `feat: browse recommendations and start track radio`

### Motivation and Scope

After feature 04 and
[Muse Backend PR 10](https://github.com/Caetanoag/muse-backend/blob/main/PRS.md#pr-10--discovery-ipc),
add a personalized home page and a track radio action. Reuse collection
navigation and existing queue and playback operations.

### Acceptance Criteria

- [ ] Display recommendations for the signed-in account. Supported
  items can be opened or played, including mixes returned as supported
  collections.
- [ ] Show loading, empty, and failure states while keeping search and
  library accessible.
- [ ] Start radio based on a selected track. A failed or empty lookup
  preserves the current queue and playback. Cover both outcomes and a
  successful start with test IPC replies.
- [ ] Verify home recommendations and track radio against the packaged
  backend using an authorized test account.

### Out of Scope

Dedicated mix generation, playlist radio, charts, and changes to autoplay.

### Verification Results

<!-- Record executed checks and unresolved limitations. -->

## PR 12 — Optional pywal Theme

Branch `feature-pywal-theme` from `main`.

PR title — `feat: support optional pywal generated themes`

### Motivation and Scope

After feature 08, allow users to apply the palette generated by pywal to the
QuickMusic interface. Read pywal's generated `colors.json` without requiring
pywal to be installed or running. Keep the existing appearance available as
the default and fallback.

The appearance setting is local and works while the backend is offline.
QuickMusic reads the saved option and the generated palette at startup.

### Acceptance Criteria

- [x] An optional appearance preference enables or disables the pywal palette
  and persists across relaunches.
- [x] When enabled and a valid generated palette is available, the interface
  applies its colors consistently, including the current artwork-derived
  accent surfaces.
- [x] When disabled, or when the palette file is missing or invalid, the
  current QuickMusic appearance remains usable and the app starts normally.
- [x] Document the palette lookup location and cover enabled, disabled,
  missing, and invalid palette cases with regression checks. Record any
  desktop validation separately.

### Out of Scope

Installing or invoking pywal, editing pywal themes, arbitrary user-defined
palettes, and live palette reload without restarting QuickMusic.

### Verification Results

- The Release build, QML lint, all six CTest targets, and seven Python tests
  passed.
- Regression tests cover settings persistence, an offline preference change,
  custom and XDG palette paths, malformed or missing palettes, and legible
  text on light and dark palettes.

### Desktop Validation

An isolated headless Wayland session ran the built QuickMusic application
with fixture palettes. The valid enabled palette changed the stage and its
accents. Disabled, invalid, and missing cases rendered the same default
background sample. The queue dialog was also checked with a light palette.

![QuickMusic using a dark pywal-generated palette in Wayland](https://raw.githubusercontent.com/Caetanoag/quickmusic/fca20711820a967505b59a6606a4824d7555967c/docs/images/pywal-wayland.png)

## PR 14 — Synchronized Lyrics Panel

Branch `feature-synchronized-lyrics-panel` → `main`

Title `feat: display synchronized lyrics during playback`

### Motivation and dependencies

PR 13 supplies the normalized lyrics contract. `PlayerController` already
receives authoritative playback snapshots, and `qml/Stage.qml` owns the
current-track view and seek control.

### Scope

- Add a toggleable, keyboard-accessible panel on the current-track view.
  Fetch lyrics asynchronously when the panel is visible and track identity
  changes. Present loading, synchronized, plain, instrumental, unavailable,
  retryable error, and unsupported-backend states. Render lyrics as plain
  text, preserving line breaks and Unicode direction. Show source attribution
  when returned.
- Highlight the last line whose timestamp is at or before the current playback
  position. Follow the active line by default and let manual scrolling pause
  following until the user resumes it or the track changes.
- Use the playback clock from the latest backend snapshot. Advance locally
  from a monotonic clock while playback advances, with bounded asynchronous
  resynchronization while the panel is visible. Refresh after seeks, pause,
  resume, buffering changes and reconnect. Reset playback anchors when the
  backend instance or playback generation changes. Ignore stale responses.
  Stop panel-specific timers and refreshes when the panel closes.
- Update the user documentation and attach screenshots for timed and plain
  lyrics.

### Acceptance criteria

- [x] A fake backend and controlled clock cover timestamp boundaries, pause,
  forward and backward seek, replay of the same track, late replies,
  reconnection, and an older backend without lyrics support.
- [x] Real playback follows timed lines through pause, resume and seek, and
  shows readable plain lyrics when timing is unavailable. A failed lookup
  leaves playback and seeking usable.
- [x] Run a Linux Release build with `BUILD_TESTING=ON` and CTest. Record
  real desktop validation separately.

### Out of scope and verification

Word-level karaoke, lyric editing and persistent lyrics are out of scope.
The Linux Release build and all seven CTest targets passed. The lyrics
test renders timed and plain fixtures in Qt and checks clock transitions,
stale replies, and older backends. A separate real Linux IPC test played
a local WAV through libmpv, fetched timed LRCLIB lyrics, and verified
pause, resume, and forward and backward seeks. The desktop rendering test
used fixtures for plain lyrics and did not require a YouTube Music account.

### Screenshots

![Timed lyric lines](docs/images/synchronized-lyrics.png)

![Plain lyrics without timestamps](docs/images/plain-lyrics.png)

## PR 16 — Downloads and Offline Library

Branch `feature-offline-downloads-library` → `main`

Title `feat: add downloads and an offline music library`

### Motivation and dependencies

PR 15 supplies source preview, download jobs, and saved-track playback.
Reuse the existing asynchronous request and library navigation patterns.

### Scope

- Add a Downloads view that accepts a supported source link, previews the
  recording and its license, and starts a transfer only after user action.
  Show transfer progress, including unknown size, completion and actionable
  errors. Provide cancel and retry actions with state reconciliation after
  timeouts and reconnect.
- List completed tracks with title, creator, source and license attribution.
  Allow playback and removal from within the app. Confirm removal and apply
  the backend's current-playback behavior. Give download actions only to
  sources supported by the backend capability.
- Restore jobs and completed tracks from backend snapshots after reconnect or
  restart. Keep the view usable without external connectivity and give a
  clear unsupported state for older backends. Update the user documentation
  and attach screenshots of transfer and offline library states.

### Acceptance criteria

- [x] Fake IPC tests cover preview rejection, transfer state changes, cancel,
  retry, timeouts, removal, reconnect, and an older backend.
- [x] With the packaged backend, download a recording from the approved
  source, restart with the network disabled, play it, and remove it. Verify
  clearing the streaming cache leaves completed downloads available.
- [x] Run a Linux Release build with `BUILD_TESTING=ON` and CTest. Record the
  real source and offline desktop validation independently.

### Out of scope and verification

Catalog search, batch downloads, and export or conversion are out of scope.
A Linux Release build with the bundled backend and all eight CTest targets
passed. Download dialog tests cover rejected previews, delayed replies,
cancellation, retry, play, remove and older backends. The standalone binary
downloaded an original CC0 recording from Wikimedia Commons, retained it
after clearing the streaming cache, and played it in a network namespace
without Internet access after restart. Screenshots use UI fixtures.

### Screenshots

![Download transfer progress](docs/images/download-progress.png)

![Completed track in the offline library](docs/images/offline-library.png)

## PR 18 — Google Connection and YouTube Playlists

Branch `feature-google-connection-playlists` → `main`

Title `feat: browse YouTube playlists with Google OAuth`

### Motivation and dependencies

PR 17 supplies the official OAuth and YouTube playlist IPC. Use the
existing account dialog entry point and asynchronous IPC. Keep Google
authorization and the browser-authenticated YouTube Music connection
independently usable.

### Scope

- Add a Google connection action in the account UI. Open the validated
  Google consent URL in the system browser. Show waiting, connected, denied,
  cancelled, timed out, expired, misconfigured and unsupported states.
  Provide cancel, reconnect and disconnect. Guard UI state against stale
  attempts and backend restarts.
- Add a read-only YouTube playlists view with paginated playlists and items.
  Identify the official source in the UI. Show empty state, quota or network
  errors and unavailable items. Clear connection-scoped data on disconnect
  or account change.
- Document setup, what access is requested, supported playlist data, and how
  to disconnect. Attach screenshots of consent status and playlist browsing.
  Ensure the UI works when Google client configuration is absent.

### Acceptance criteria

- [x] Fake IPC tests cover browser launch via an injectable hook, consent
  success and denial, cancellation, stale replies, disconnect, reconnect,
  playlist pagination, and an older backend.
- [ ] A packaged Linux desktop run verifies real consent with an authorized
  test account, owned playlist and item browsing, reconnect after restart,
  disconnect, and the existing YouTube Music account flow.
- [x] Run a Linux Release build with `BUILD_TESTING=ON` and CTest. Record
  automated results, real Google validation, and production eligibility
  separately. Run the packaged smoke checks against the exact bundled
  backend revision before release.

### Out of scope and verification

Playlist editing, Google sign-in as a replacement for the existing playback
session, playback through the official API, and download of items from Google
playlists are out of scope. The Linux Release build, all nine CTest targets, and eight Python tests
passed. The account and playlist scenarios used simulated Google responses
and tested the real QML rendering and browser-launch validation. Live Google
account validation remains pending by request. A locally configured Desktop
OAuth client is required to start consent.

### Screenshots

![Consent waiting state](docs/images/google-consent.png)

![Read-only YouTube playlist browsing](docs/images/google-playlists.png)

## PR 19 — Update QuickMusic from GitHub Releases

Branch `feature-github-release-updates` → `main`

Title `feat: update QuickMusic from GitHub Releases`

Target release `v1.4.0`

### Overview and motivation

Users currently verify a GitHub archive manually and run its `install.sh`.
The per-user `scripts/install-desktop.sh` rejects an occupied
`quickmusic-installation` directory. Add a user-initiated path from Preferences
to check, download, verify, and install a release without asking the user to
uninstall first.

### Dependencies

- [QuickMusic's preceding roadmap feature](https://github.com/Caetanoag/quickmusic/pull/20)
  is merged. Start the implementation branch from updated `main`.
- Reuse the published Linux x86_64 archive, its SHA-256 checksum, and the
  package's `build-info.json`. Packaging already records the versions and
  source revisions of both QuickMusic and its bundled Muse Backend.
- Reuse the per-user XDG installation root and the process ownership checks
  in `PlayerController`. Updating the bundle requires only QuickMusic
  repository changes.

### Scope

- Add **Check for updates** in Preferences. Query the public GitHub Releases
  API asynchronously on request. Compare stable version tags numerically and
  require a strictly newer version. Show available, up-to-date, incompatible,
  rate-limited and retryable failure states. Display the current and candidate
  versions and link to the release notes. Ignore drafts and prereleases.
- Identify the expected Linux x86_64 release archive and checksum for that tag.
  Download only the expected assets over HTTPS, with bounded redirects,
  transfer size, disk use and timeouts. Show progress and allow cancellation
  while downloading or preparing the update. Verify the SHA-256 and validate
  the archive structure and build metadata before preparing installation.
  Extract into a private staging directory without following archive links or
  writing files outside the staging directory.
- Enable installation only for the recognized, user-owned desktop installation.
  Show the GitHub release link for portable, source-built, system-managed, and
  unrecognized installations. Ask for confirmation before replacing files or
  restarting. Use no privilege elevation and request no GitHub credentials.
- Keep one installation transaction at a time. Stage the complete new bundle
  before closing QuickMusic, shut down only the backend process it owns, and
  keep the desktop launcher and icon functional. Commit the complete bundle as
  one unit, with recovery if shutdown, replacement, or the first local startup
  check fails. Keep the previous bundle until that check succeeds. Restart at
  the stable launcher path and report whether the update completed or was
  rolled back. Do not require YouTube Music sign-in or network availability
  for the local startup check.
- Preserve configuration, credentials, the offline library, and playback
  session data. An independent backend stays running and remains independently
  managed, so its version may still differ after QuickMusic is restarted.
- Extend the release archive's installer with an explicit migration path for a
  recognized v1.3.0 per-user installation. Document this one-time step from a
  verified v1.4.0 archive, since v1.3.0 does not contain an in-app updater.
  Verify that migrated installations can subsequently update from Preferences.

### Acceptance criteria

- [x] Controlled GitHub fixtures cover latest stable release selection, version
  ordering, unsupported architectures or installation types, absent assets,
  rate limits, cancellation, interrupted downloads, and checksum mismatch.
- [x] Archive and installer tests reject unsupported paths, links, unexpected
  files, and mismatched build metadata. Disk exhaustion, interrupted or
  concurrent installation, failed shutdown, and failed startup leave a
  runnable old or new bundle without a mixed-version installation.
- [x] A packaged Linux test migrates a v1.3.0 per-user install, updates an
  updater-enabled install to a controlled newer fixture, and checks restart and
  rollback. Confirm desktop launcher and icon behavior, independent backend
  preservation, and preservation of representative XDG user data.
- [x] Run the Linux Release build, CTest, the installer and release-script
  tests, and packaged smoke checks. Record local results and GitHub release
  validation separately. Document how to check, install, and recover.

### Out of scope and known limitations

Automatic downloads or installation, prerelease channels, downgrades,
delta updates, package-manager integration, and independent Muse Backend
updates are out of scope. v1.4.0 introduces the updater. End-to-end testing
of a newer candidate from within an updater-enabled app uses a controlled
release fixture until a subsequent public release exists.

### References

- [GitHub Releases API](https://docs.github.com/en/rest/releases/releases#get-the-latest-release)
- [QuickMusic v1.3.0 release package](https://github.com/Caetanoag/quickmusic/releases/tag/v1.3.0)

### Verification results

- Linux Release build and all ten CTest targets passed. The Qt fixture
  covered version selection, unavailable assets, rate limits, cancellation,
  incomplete downloads and dialog rendering.
- Fourteen installer and publication tests passed. Installer checks covered
  checksum and archive validation, write failure, interruption, exclusive
  locking, and failed-startup rollback.
- Verified the official v1.3.0 archive and migrated it to a locally packaged
  v1.4.0. The installed helper verified the real archive, then applied a
  controlled v1.4.1 fixture and restarted the launcher. Representative profile
  data and a separately started Muse Backend process were preserved.
- The bundled backend passed three packaged process tests using the exact
  Muse Backend revision recorded in the local package. Public v1.4.0 release
  validation follows the tag workflow, and a subsequent public upgrade
  remains to be exercised when a newer release is published.

### Screenshot

![Preferences update dialog showing a controlled newer release](docs/images/github-update.png)
