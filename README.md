# QuickMusic

QuickMusic is a Linux desktop player for YouTube Music. Browse personalized
recommendations, search for tracks and collections, and manage the playback
queue. `muse-backend` handles playback, authentication, library access, and
session persistence.

The Qt Quick interface takes its circular artwork, blurred backdrop,
artwork-derived accents, and compact control bar from the Muse Quickshell overlay.
The radial markers show track progress. The fallback artwork comes from the
same overlay.

## Install from a release archive

When a release archive is available, download the Linux x86_64 archive and
its matching SHA-256 checksum from
[GitHub Releases](https://github.com/Caetanoag/quickmusic/releases). Keep the
two files together and use their published names in these commands. Run the
included installer as your regular user.

```sh
sha256sum --check quickmusic-1.0.0-linux-x86_64.tar.gz.sha256 &&
tar -xzf quickmusic-1.0.0-linux-x86_64.tar.gz &&
./quickmusic-linux/install.sh
```

To build from source, see [Build](#build). To bundle the backend in a local
build, see [Package for Linux](#package-for-linux).

Open **QuickMusic** from the application menu. The installer registers the
launcher and its icon and copies QuickMusic, the bundled backend, and both
licenses into `quickmusic-installation/` under your XDG data directory. It
uses the `XDG_DATA_HOME` of your desktop session, or `~/.local/share` by
default. The extracted archive can be removed after installation.

On first launch, follow the account prompt to sign in through your browser.
You can also open **Entrar** or **Conta** in the app. See [Sign in](#sign-in).

To uninstall, close QuickMusic and run the installed copy of the installer.

```sh
"$HOME/.local/share/quickmusic-installation/install.sh" --uninstall
```

If your desktop session sets `XDG_DATA_HOME`, use that directory in place of
`$HOME/.local/share` in these commands. To replace an older archive
installation, uninstall it first, then install the new archive. Removal
preserves account settings, sessions, history, and cache.

The installer needs a shell and GNU coreutils. Install a Qt runtime at least
as recent as the Qt version used to build the archive, with the QML modules
listed under [Build](#build) and the Qt platform plugin for your Wayland or
X11 session. The bundled backend needs the system `libmpv.so.2` library. QuickMusic's updater
uses the system libarchive library and the installer uses `flock` from util-linux.
Install these dependencies using your distribution's packages.

The archive install and removal were tested on Arch Linux x86_64 with Qt
6.12.0 and mpv 0.42.0. Launcher discovery and icon lookup were checked with
GIO and GTK. Interactive Wayland and X11 menu launch and close checks are
pending.

## Update from GitHub Releases

In the per-user desktop installation, open **Preferences → Check for updates**.
QuickMusic shows the installed and latest stable versions and links to the
release notes. Choose **Download**, then confirm **Install and restart** after
the package is verified. The updater replaces QuickMusic and its bundled
backend together. It keeps configuration, credentials and your offline library
in their existing locations. Independent backends keep running.

To migrate a v1.3.0 per-user installation, download the v1.4.0 Linux x86_64
release archive and its SHA-256 file. Verify the archive, extract it, close
all QuickMusic windows, and run `./quickmusic-linux/install.sh --update` from
the directory where you extracted the archive. Later versions can be
installed through Preferences. Portable, source-built and system-managed
installations can open the GitHub release page to follow their usual update
procedure.

If validation or download fails, retry the update from Preferences. If the
new package fails its local startup check after replacement, QuickMusic
restores the previous bundle and reports the result after restart. The update
requires an installation filesystem with atomic directory exchange support.
Use the release archive and regular user permissions for the whole process.

## Build

Install CMake 3.21 or newer, a C++17 compiler, libarchive development files,
and Qt 6.7 or newer with Qt Network and the `QtQuick`, `QtQuick.Controls`, `QtQuick.Layouts`,
`QtQuick.Effects`, and `QtQuick.Shapes` QML modules.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Use this build with a separately running `muse-backend` service.

Build with Qt Test to check account handling, playlists, discovery, playback
preferences, appearance, and recovery. Discovery and recovery tests require
a local Unix socket.

```sh
cmake -S . -B build/tests -DBUILD_TESTING=ON
cmake --build build/tests
ctest --test-dir build/tests --output-on-failure
```

Run the desktop installer and release script tests with Python 3.

```sh
python3 -m unittest discover -s tests -v
```

## Package for Linux

Packaging expects `dist/muse-backend` and `LICENSE` in the directory passed
as `MUSE_BACKEND_DIR`. To build the backend from source, follow the
[standalone build instructions](https://github.com/Caetanoag/muse-backend/blob/main/DEVELOPMENT.md#development-validation-and-packaging)
in the private `Caetanoag/muse-backend` repository. The commands below assume
the backend is checked out at `../muse-backend`. Set `MUSE_BACKEND_DIR` to its
absolute path if you use a different location.

```sh
cmake -S . -B build/package -DCMAKE_BUILD_TYPE=Release \
  -DMUSE_BACKEND_DIR="$PWD/../muse-backend" -DCMAKE_INSTALL_BINDIR=bin
cmake --build build/package
cmake --install build/package --prefix "$PWD/build/quickmusic-linux"
tar -czf build/quickmusic-linux.tar.gz -C build quickmusic-linux
```

The archive contains a relocatable directory. Keep `quickmusic-runtime/` beside
`quickmusic` after extracting or moving it. That runtime directory contains the
backend executable and its license. The QuickMusic license and artwork credits
are under `share/licenses/quickmusic/` inside the archive.

The target system needs the Qt runtime modules listed under [Build](#build)
and the system `libmpv` shared library. Build both executables for the target
architecture and a compatible Linux distribution.

From the checkout, extract the archive and launch QuickMusic. The backend
uses its usual XDG locations for account and session files.

```sh
tar -xzf build/quickmusic-linux.tar.gz
./quickmusic-linux/bin/quickmusic
```

## Automated releases

The [release workflow](.github/workflows/release.yml) builds on an Ubuntu
24.04 x86_64 runner with Qt 6.8.3. It resolves the Muse Backend checkout from
its `main` once at build time. The archive records both source commits and
versions in `quickmusic-linux/build-info.json`. The target system provides
Qt and `libmpv` as described under [Package for Linux](#package-for-linux).

Set up the `release-build` GitHub Actions environment in the QuickMusic
repository. Allow `main` and version tags from trusted maintainers. Add
`MUSE_BACKEND_READ_TOKEN` as an environment secret with read-only Contents
access to `Caetanoag/muse-backend`. The publishing job uses the QuickMusic
workflow token with Contents write access.

Run **Build and release QuickMusic** manually on `main` to build and test
the archive as a workflow artifact. For a release, set the QuickMusic
version in `CMakeLists.txt` and `src/main.cpp`, then push the corresponding
`vMAJOR.MINOR.PATCH` tag on a commit in `main`. Selecting that tag in a
manual run also builds and publishes its release. A retry replaces the
assets of an incomplete workflow draft as a pair. Published releases keep
their original assets.

Follow [Install from a release archive](#install-from-a-release-archive) to
verify the distributed files. Inspect `quickmusic-linux/build-info.json`
after extraction to identify the bundled revisions.

## Install a local package build

After compiling the package build, choose one of these installers and run it
from the checkout root. Each uses `build/package` by default and installs the
`quickmusic` command and its bundled runtime.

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
bundled backend. If that process exits, QuickMusic checks the socket again
and can restart it. It stops after three launch attempts. A connection that
stays up for at least 30 seconds resets that limit. Choose **Tentar novamente**
to retry after repeated failures or after resolving an incompatible backend.

Closing the window gives a backend started by QuickMusic up to 10 seconds
to shut down and save the session. An independently started service
continues running after QuickMusic closes. If playback or queue changes lose
their IPC reply, QuickMusic reloads playback state and the queue before
enabling actions again. Check the refreshed state before repeating an action.

For a development build with an empty `MUSE_BACKEND_DIR`, start
`muse-backend serve` in one terminal and run `./build/quickmusic` in another.
Launch both processes with the same XDG environment so they agree on the
default socket. Then sign in from the app.

QuickMusic uses `$XDG_RUNTIME_DIR/muse-backend.sock` by default. If
`XDG_RUNTIME_DIR` is unset, it uses
`$XDG_CONFIG_HOME/muse-backend/muse-backend.sock`, with `~/.config` as the
default configuration base. Pass `--socket /path/to/muse-backend.sock` to use
a specific instance and disable automatic backend startup. The player
reconnects when the selected socket becomes available.

- **Ctrl+F** opens search. Press **Enter** to submit.
- **Ctrl+J** opens or closes the playback queue. Use **↑/↓** to select a track,
  **Enter** to play it, and **Delete** to remove it.
- **←/→** move between the main playback controls when they have focus.
- **F11** toggles fullscreen. Pass `--fullscreen` to start in fullscreen.

Playing a track from search, library, or history replaces the current queue.
From the account dialog, open **Playlists do YouTube · Google** to connect
Google in your system browser and browse your YouTube playlists and their
items. The app requests read-only YouTube access and keeps this connection
separate from the YouTube Music session that handles playback. You can
disconnect Google from the same dialog.

To enable the option, activate YouTube Data API v3 in a Google Cloud
development project, create a **Desktop app** OAuth client, and configure
the consent screen and authorized test users. Save the downloaded Desktop
JSON as `~/.config/muse-backend/google_oauth_client.json`, or the equivalent
path under `XDG_CONFIG_HOME`, with permissions `0600`. QuickMusic ships
without Google OAuth credentials. An OAuth project in Testing is intended
for its configured test users. Live consent and browsing still need a
verification run using an authorized account.

Open **Downloads** (Ctrl+D), paste an eligible Wikimedia Commons file-page
link, and select **Conferir** to see the creator and license before saving.
The download dialog shows transfers and completed recordings. Select a completed
recording to play it without Internet access. Stop playback before removing
the current recording. Clearing the streaming cache keeps saved recordings.

While a track is open, select **Letra** to display synchronized lyrics or
plain text when timing is unavailable. Scroll to read other lines and select
**Seguir letra** to resume following playback. QuickMusic displays the lyrics
source when supplied by Muse Backend. Lyrics depend on catalog availability
and require a backend that advertises the lyrics IPC command.

Use **Adicionar à fila** to append tracks and keep the current playback. In the
queue, play and remove operations use occurrence IDs so duplicate tracks can be
managed individually.

Open **Início** to browse recommendations for your signed-in account. Select a
track to play it or a supported collection to browse it. Choose
**Iniciar rádio** on a track or in the player to replace the queue with radio
tracks. A failed or empty radio lookup leaves playback and the queue in place.
These actions require a backend with the `home` and `radio` IPC commands.

See the [changelog](CHANGELOG.md) for user-visible changes. The
[backend IPC reference](https://github.com/Caetanoag/muse-backend/blob/main/API.md)
requires access to the Muse Backend repository.

## Sign in

1. Open **Entrar** in QuickMusic and choose the browser that will hold the
   session, for example Firefox.
2. Choose **Abrir YouTube Music** and sign in in that browser. If QuickMusic
   cannot launch it, open `music.youtube.com` in the selected browser.
3. Back in QuickMusic, choose **Buscar contas**, select the intended account,
   then choose **Confirmar conta**. Open **Biblioteca** to see that account's
   music.

Open **Conta** to check the session, switch accounts, or sign out locally.
An expired session offers **Entrar novamente**. Browser sign-in stays active
after you sign out of QuickMusic. If a switch fails, the previous session
remains available.

## Manage playlists

Open **Biblioteca → Playlists** and choose **Criar playlist** to add a private
playlist. On a playlist row, choose **Gerenciar playlist** to rename or delete
it. Playlists saved from other accounts appear as read-only. Deletion sends a
request only after you choose **Confirmar exclusão**.

QuickMusic refreshes the library after each change. If the server does not
confirm an operation, check the refreshed list before trying again. Use
**Atualizar playlists** if the library could not be refreshed or still shows
the old result.

Use **Adicionar à playlist** in the player, or open **Opções de playlist**
on a browsing result, then choose one of your playlists. If the track is
already there, QuickMusic reports that result. To remove a track, open a
playlist you own and choose **Remover desta playlist** on its row. For tracks
that appear more than once, the action removes only the selected occurrence.

QuickMusic reloads the affected playlist before enabling another change. If
the server did not confirm the operation, check the playlist before repeating
it. Choose **Atualizar playlist** if the reload did not finish.

## Playback preferences

Open **Preferências** to configure autoplay at the end of the queue,
listening-history sync with YouTube Music, and MPRIS media controls. Choose
**Salvar** to save the settings for the next backend startup. When QuickMusic
started the bundled backend, choose **Reiniciar e aplicar** to restart it
and reconnect. Restarting can interrupt playback.

If you run the backend separately, the saved settings take effect the next
time that service starts.

In **Preferências**, use **Usar cache de áudio** to enable or disable caching.
Save and apply the change through the same restart flow. Previously cached
audio stays on disk until the backend evicts it or you clear it.

The cache usage shown is the disk space occupied by cached audio. Choose
**Atualizar uso** to check it again. To delete cached audio, choose
**Limpar cache** and then **Confirmar limpeza**. Cancelling keeps the files.
After an attempt, QuickMusic refreshes usage. Sign-in, the playback session,
and saved preferences are preserved.

## Use a pywal theme

In **Preferências**, select **Usar tema do pywal** and reopen QuickMusic.
The option is off by default and is available when the backend is offline.
QuickMusic reads the generated palette at startup. Generate it separately
and reopen QuickMusic after replacing it.

QuickMusic reads `$PYWAL_CACHE_DIR/colors.json` when `PYWAL_CACHE_DIR` is set
to a non-empty path. Otherwise it reads `$XDG_CACHE_HOME/wal/colors.json`
or `~/.cache/wal/colors.json` when the XDG cache directory is unset.
[pywal cache settings](https://github.com/dylanaraps/pywal/blob/master/pywal/settings.py)

The palette supplies the background, text, and accent colors. A missing or
invalid palette leaves QuickMusic using its default appearance and
artwork-derived accents. Clear the option and reopen the app to switch back.

## License

QuickMusic's source code and the images listed in the artwork credits are
licensed under the GNU General Public License, version 3 only
(`GPL-3.0-only`). [License text](LICENSE) · [Artwork credits](ARTWORK.md)

For the matching source of a release package, use the source archive for the
same release tag. The QuickMusic commit is also recorded in the package's
`build-info.json`. [GitHub Releases](https://github.com/Caetanoag/quickmusic/releases)

The bundled Muse Backend is distributed under its own MIT license. Its
license text is included at `bin/quickmusic-runtime/LICENSE` in the package.
