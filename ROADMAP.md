# Project Roadmap

## Development Workflow

Follow [AGENTS.md](AGENTS.md) and the acceptance criteria in [PRS.md](PRS.md).
Implement each feature from an updated `main` in one branch and one PR.
Start the next feature after the preceding feature is merged. Obtain explicit
authorization for commits, pushes, PR creation, and merges.

## v1.0.0 Goal

On a clean Linux desktop profile, a user can install the package, launch
QuickMusic from the application menu, sign in, and play music from the GUI.
QuickMusic manages the bundled Muse Backend process it starts. Users can sign
in to YouTube Music in a supported browser and complete onboarding in the app
without running backend commands or editing configuration files.

## Planned Features

### 01 — Publish QuickMusic with the Latest Muse Backend

| Field | Value |
| --- | --- |
| Branch | `feature-bundled-backend-release` |
| Dependencies | Read-only access to the private backend from a trusted QuickMusic release workflow |
| Implementation | Pending CI verification |
| Merge | Pending |

- [ ] Build a Linux x86_64 archive from a QuickMusic version tag and the
  commit at the tip of `Caetanoag/muse-backend`'s `main` when the build starts.
- [x] Include the backend executable and license in the existing
  `quickmusic-runtime/` layout and record both source commit SHAs.
- [ ] Verify the package before publishing it and its SHA-256 checksum to
  GitHub Releases in [Caetanoag/quickmusic](https://github.com/Caetanoag/quickmusic).
- [ ] Support manual build validation from `main` and manual publication
  from an eligible release tag through the same checks.

### 02 — Runtime Recovery

| Field | Value |
| --- | --- |
| Owner | QuickMusic |
| Branch | `feature-runtime-recovery` |
| Dependencies | 01 |
| Implementation | Implemented (runtime verification pending) |
| Merge | Pending |

- [ ] Recover a stopped bundled process with bounded retries, refresh state
  after reconnection, and preserve independently started backends.
- [ ] Handle incompatible IPC replies and refresh state after an unconfirmed
  mutation before allowing a retry.

### 03 — Account Session Lifecycle

| Field | Value |
| --- | --- |
| Owner | Muse Backend |
| Branch | `feature-account-session-lifecycle` |
| Dependencies | Existing authentication IPC |
| Implementation | Planned |
| Merge | Pending |

- [ ] Expose local logout and distinguish absent sessions, expired sessions,
  and network failures.
- [ ] Preserve the active session on a failed switch and invalidate work
  associated with the previous session after logout or a successful switch.
- [Muse Backend PR 03](https://github.com/Caetanoag/muse-backend/blob/main/PRS.md#pr-03--account-session-lifecycle)

### 04 — Authentication and Onboarding

| Field | Value |
| --- | --- |
| Owner | QuickMusic |
| Branch | `feature-account-onboarding` |
| Dependencies | 02, 03 |
| Implementation | Implemented (browser verification pending) |
| Merge | Pending |

- [ ] Guide browser sign-in and account selection from a clean profile.
- [x] Provide GUI actions for switching accounts, signing out, and
  reauthenticating, with recovery after cancellation or failure.

### 05 — Linux Desktop Installation

| Field | Value |
| --- | --- |
| Owner | QuickMusic |
| Branch | `feature-linux-desktop-installation` |
| Dependencies | 01 |
| Implementation | Planned |
| Merge | Pending |

- [ ] Install and uninstall the download per user, preserving user data.
- [ ] Launch from the desktop menu with the expected name and icon in
  supported Wayland and X11 sessions.

### 06 — Playlist Lifecycle

| Field | Value |
| --- | --- |
| Owner | QuickMusic |
| Branch | `feature-playlist-lifecycle` |
| Dependencies | 04 |
| Implementation | Implemented (live verification pending) |
| Merge | Pending |

- [x] Create private playlists, rename them, and confirm deletion in the GUI.
- [x] Refresh the library after a change and surface permission errors.

### 07 — Playlist Tracks

| Field | Value |
| --- | --- |
| Owner | QuickMusic |
| Branch | `feature-playlist-tracks` |
| Dependencies | 06 |
| Implementation | Implemented (live verification pending) |
| Merge | Pending |

- [x] Add a track to an owned playlist from playback or browsing.
- [x] Remove a selected occurrence, including duplicates, and reconcile the
  playlist after a lost reply.

### 08 — Playback Preferences

| Field | Value |
| --- | --- |
| Owner | QuickMusic |
| Branch | `feature-playback-preferences` |
| Dependencies | 02 |
| Implementation | Implemented (live history verification pending) |
| Merge | Merged ([#9](https://github.com/Caetanoag/quickmusic/pull/9)) |

- [x] Save autoplay, YouTube Music history sync, and MPRIS preferences.
- [x] Apply changes by restarting the managed backend from the app. Show
  when settings for an external service will take effect.

### 09 — Cache Management

| Field | Value |
| --- | --- |
| Owner | QuickMusic |
| Branch | `feature-cache-management` |
| Dependencies | 08 |
| Implementation | Implemented |
| Merge | Pending |

- [x] Display cache usage and allow users to enable or disable the cache.
- [x] Confirm cache clearing, refresh usage, and preserve session and settings.

### 10 — Discovery IPC

| Field | Value |
| --- | --- |
| Owner | Muse Backend |
| Branch | `feature-discovery-ipc` |
| Dependencies | Existing home and radio services |
| Implementation | Planned |
| Merge | Pending |

- [ ] Expose bounded queries for personalized home recommendations and radio
  from one track.
- [ ] Handle successful, empty, and failed queries while preserving the
  queue and existing autoplay behavior.
- [Muse Backend PR 10](https://github.com/Caetanoag/muse-backend/blob/main/PRS.md#pr-10--discovery-ipc)

### 11 — Discovery UI

| Field | Value |
| --- | --- |
| Owner | QuickMusic |
| Branch | `feature-discovery-ui` |
| Dependencies | 04, 10 |
| Implementation | Planned |
| Merge | Pending |

- [ ] Browse personalized recommendations and open or play supported items.
- [ ] Start radio from a track, with visible loading, empty, and error states.
  Preserve the current queue when the radio query fails.

### 12 — Optional pywal Theme

| Field | Value |
| --- | --- |
| Owner | QuickMusic |
| Branch | `feature-pywal-theme` |
| Dependencies | 08 |
| Implementation | Implemented |
| Merge | Pending |

- [x] Add an optional appearance preference that applies colors from the
  pywal-generated `colors.json` palette across the interface.
- [x] Keep the current appearance when the option is disabled or the generated
  palette is missing or invalid, without requiring pywal to be installed or
  running.
- [x] Document the palette lookup and verify enabled, disabled, missing, and
  invalid palette behavior.

## Completion Criteria

Record implementation, executed checks, and confirmed merge separately. Use
the PR specification to record the first package build, runtime smoke check,
and publication results.

### v1.0.0 Definition of Done

- [ ] The `v1.0.0` tag produces the verified Linux x86_64 package from feature
  01. Its application version matches the tag. Its checksum, both source
  SHAs, and the bundled backend license are verifiable. QuickMusic licensing
  and artwork attribution are defined before publication.
- [ ] Release documentation lists the tested Linux baseline, runtime
  dependencies, supported sign-in browser tested, and installation and
  removal commands.
- [ ] In clean Wayland and X11 profiles, install the release artifact, launch
  it from the menu, sign in with an authorized test account, play music,
  edit a playlist, and change a preference. Relaunch and verify the saved
  sign-in, queue, and preferences. Verify sign-out, reauthentication, and
  uninstall with user data preserved.
- [ ] Verify network loss, credential expiry, and a bundled backend crash.
  The UI recovers or offers a recovery action. Confirm that an independent
  backend is left running and that tested IPC replies, UI messages, and
  logs keep credentials and authenticated URLs private.
- [ ] Record a passing Release build, backend tests, and client regressions
  for the critical flows, including search, browsing, playback, and
  like/unlike. Run the backend process integration test against the packaged
  binary using `MUSE_TEST_BINARY`. Record automated checks and real desktop
  validation separately for the release candidate.

## Deferred Scope

Synchronized lyrics, equalizer, audio visualizer, Discord Rich Presence,
Last.fm, user-defined themes beyond the pywal integration, offline playback,
built-in updates, additional distribution formats, and other operating
systems are outside v1.0.0.
Additional rating controls, playlist privacy editing, a dedicated mix
generator, playlist radio, and charts are deferred. The home page can show
mixes supplied as supported collections.

## Post-v1.0.0 Features

The delivery order across repositories is 13–18. Start each feature from
updated `main` after the preceding feature merges. The QuickMusic UI PRs
use the backend contracts delivered by the immediately preceding PR.
Features 15 and 17 follow the approved delivery order and have no runtime
dependency on the preceding UI feature. Each feature has one PR in its
owning repository. Record implementation, validation, and merge separately.
See the owning repository's `PRS.md` for PR details.

### 13 — Lyrics IPC

| Item | Value |
| --- | --- |
| Owner | Muse Backend |
| Branch | `feature-lyrics-ipc` |
| Dependencies | Existing playback status and backend lyrics providers |
| Implementation | Implemented and verified |
| Merge | [Confirmed](https://github.com/Caetanoag/muse-backend/pull/5) |

- [x] Expose normalized timed and plain lyrics for the current playback, with explicit results and bounded provider requests.
- [x] Record automated checks and any required live or desktop validation.

### 14 — Synchronized Lyrics Panel

| Item | Value |
| --- | --- |
| Owner | QuickMusic |
| Branch | `feature-synchronized-lyrics-panel` |
| Dependencies | 13 |
| Implementation | Implemented and verified |
| Merge | [Confirmed](https://github.com/Caetanoag/quickmusic/pull/18) |

- [x] Display lyrics for the current track and follow the playback position through pauses, seeks, and track changes.
- [x] Record automated checks and any required live or desktop validation.

### 15 — Authorized Downloads and Offline Playback

| Item | Value |
| --- | --- |
| Owner | Muse Backend |
| Branch | `feature-authorized-offline-downloads` |
| Dependencies | 14 for delivery order |
| Implementation | Implemented and verified |
| Merge | [Confirmed](https://github.com/Caetanoag/muse-backend/pull/6) |

- [x] Save supported audio from a verified source, manage persistent downloads, and play completed files without network access.
- [x] Record automated checks and any required live or desktop validation.

### 16 — Downloads and Offline Library

| Item | Value |
| --- | --- |
| Owner | QuickMusic |
| Branch | `feature-offline-downloads-library` |
| Dependencies | 15 |
| Implementation | Implemented and verified |
| Merge | [Confirmed](https://github.com/Caetanoag/quickmusic/pull/19) |

- [x] Add an authorized file by link, show transfer status and licensing, and play or remove saved audio.
- [x] Record automated checks and any required live or desktop validation.

### 17 — Google OAuth and YouTube Playlist Reads

| Item | Value |
| --- | --- |
| Owner | Muse Backend |
| Branch | `feature-google-oauth-playlists-api` |
| Dependencies | 16 for delivery order; 03 for existing account lifecycle context |
| Implementation | Implemented and verified with simulated Google responses |
| Merge | [Confirmed](https://github.com/Caetanoag/muse-backend/pull/7) |

- [x] Connect a Google account via desktop OAuth and expose paginated, read-only YouTube playlist data.
- [x] Record automated checks with simulated Google responses.
- [ ] Verify live Google consent and playlist access with an authorized test account.

### 18 — Google Connection and YouTube Playlists

| Item | Value |
| --- | --- |
| Owner | QuickMusic |
| Branch | `feature-google-connection-playlists` |
| Dependencies | 17 |
| Implementation | Implemented and verified with simulated Google responses |
| Merge | Pending |

- [x] Open Google consent in the system browser and browse playlists and their items in read-only mode.
- [x] Record automated checks with simulated Google responses.
- [ ] Verify real consent and playlist browsing with an authorized Google test account.

The combined release candidate must be exercised on Linux using the packaged
backend. Verify lyrics during playback, local playback without network access,
and Google consent and playlist reads with an authorized test account. Record
package compatibility with older backends and document user-facing limitations.
The work is outside the v1.0.0 release scope.

## v1.4.0

### 19 — Update QuickMusic from GitHub Releases

| Item | Value |
| --- | --- |
| Owner | QuickMusic |
| Branch | `feature-github-release-updates` |
| Dependencies | [QuickMusic PR 18 in this roadmap](https://github.com/Caetanoag/quickmusic/pull/20); existing Linux x86_64 release and per-user desktop installer |
| Implementation | Implemented and verified locally |
| Merge | Pending |

- [x] Offer a manual update check in Preferences and show the installed version,
  the latest stable release, and its release notes.
- [x] Let eligible per-user installations download, verify, and install a newer
  release with explicit confirmation. Replace QuickMusic and its bundled
  Muse Backend together, preserve user data, and recover a working installation
  if the update is interrupted or fails.
- [x] Document how existing installations gain the updater and offer the release
  page for installations managed outside the QuickMusic desktop installer.
- [x] Validate the update and recovery paths on Linux using packaged builds.
