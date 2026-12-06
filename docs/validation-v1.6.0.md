# Paraelio Music v1.6.0 migration validation

This note records the regression and migration evidence collected for v1.6.0.
It complements the phase 0 audit in [migration-v1.6.0.md](migration-v1.6.0.md).

## Environment

- Date: 2026-12-06.
- Base commit: `ec90964` on `main`, plus the validation branch.
- Linux x86_64, Qt 6.12.0, CMake/Ninja, libarchive 3.8.11.
- Isolated temporary `HOME` and XDG directories for every install, upgrade and
  uninstall check.
- No production credentials or live account data were used.

## Published legacy artifact

The actual `v1.5.3` release archive was used, not a reconstructed binary.

- Archive: `paraelio-1.5.3-linux-x86_64.tar.gz`.
- SHA-256:
  `34661ad6d770eda55a9e51910451ce6eefbda0049795f40c8c4c1615da3372b6`.
- The archive matches the published `.sha256` file.
- Extracted `bin/paraelio --version` and `--update-probe` both print
  `Paraelio 1.5.3`.
- The same archive was installed with its own `install.sh`, seeded with
  account, MPRIS, session, cache, download and playlist files, and upgraded in
  place with the current `paraelio-updater` through `install.sh --update`.
- The installed version changed to `Paraelio 1.6.0`; every seeded file was
  unchanged and one desktop entry, icon link and no staging directory remained.

Automatic discovery from the legacy binary remains unsupported; the phase 0
audit records the redirect rejection. The supported path is the manual
`--update` command.

## Commands and results

```sh
cmake -S . -B build/tests -G Ninja -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/tests --parallel 2
QT_QPA_PLATFORM=offscreen ctest --test-dir build/tests --output-on-failure
```

- CTest: 11 of 11 suites passed.

```sh
PARAELIO_TEST_UPDATER="$PWD/build/tests/paraelio-updater" \
PARAELIO_LEGACY_ARCHIVE="/path/to/paraelio-1.5.3-linux-x86_64.tar.gz" \
python3 -m unittest discover -s tests -p test_update_installer.py -v
```

- Updater installer suite: 13 of 13 tests passed, including the actual
  published legacy artifact.

```sh
python3 -m unittest discover -s tests -p test_desktop_install.py -v
python3 -m unittest discover -s tests -p test_publish_release.py -v
```

- Desktop install suite: 4 of 4 tests passed.
- Publisher suite: 7 of 7 tests passed.

## Release candidate staging run

After the v1.6.0 preparation merged into `main`, the release workflow was
dispatched without a tag. The build job completed; the publish job was skipped
because no tag was present, so nothing was published.

- Run: `https://github.com/Paraelio/music-player/actions/runs/47668955265`.
- Build job: success in 3m40s.
- Artifact: `paraelio-linux-x86_64`.
- Archive: `paraelio-1.6.0-linux-x86_64.tar.gz`, 143,796,027 bytes.
- SHA-256:
  `ead00382b1763f20650105a31901a11bb04296290323d0dbc4cfd9c1658f68b5`.
- Published `.sha256` verification: passed.
- `build-info.json`: frontend `1.6.0` at `799031ab…`, Muse Backend `1.4.2` at
  `6c783d36…`.
- Extracted `bin/paraelio --version` and `--update-probe`: both
  `Paraelio 1.6.0`.
- Extracted backend: `muse-backend, version 1.4.2`.
- The packaged updater tests, packaged backend process tests, Xvfb/D-Bus smoke
  tests and artifact upload all passed.
- `update.json` was not generated because publication was skipped. Schema 1
  manifest generation and three-asset publication are covered by the publisher
  suite.

## Coverage

| Requirement | Evidence | Result |
| --- | --- | --- |
| Fresh installation | `test_install_and_uninstall_preserve_profile_data`, `test_launch_from_custom_data_home` | PASS |
| Default and custom XDG data paths | Desktop suite uses default `~/.local/share`; custom path includes spaces, `$` and `%f` | PASS |
| In-place upgrade from 1.5.3 | Synthetic fixture and actual published artifact | PASS |
| Repeated upgrade and reinstall | `test_manual_recovery_from_1_5_3_preserves_data_and_supports_repeat` reaches 1.6.2 | PASS |
| Rollback after failed startup | `test_rollback_after_failed_installed_startup` and the 1.6.1 fixture | PASS |
| Uninstall without data deletion | Seeded config, state, cache, downloads, playlists and appearance files survive | PASS |
| Concurrent update locking | `test_rejects_occupied_runtime_lock`; running-bundle check | PASS |
| Corrupt checksum | `test_rejects_checksum_paths_links_and_metadata` | PASS |
| Malformed archive | `test_rejects_malformed_archive` | PASS |
| Invalid redirect and insecure redirect | `rejectsUnrelatedRepositoryRedirect`, `rejectsInsecureRedirect`, `rejectsRedirectLoops` | PASS |
| Incompatible platform and malformed manifest | `rejectsIncompatiblePlatformAndMalformedManifest` | PASS |
| Desktop entry, icon and CLI identity | Launcher `Name=Paraelio Music`, `Icon=paraelio`, `StartupWMClass=Paraelio`; `Paraelio <version>` output | PASS |
| Accounts and sessions | Backend-owned files under isolated XDG paths survive install, upgrade and uninstall | PASS |
| Preferences and appearance | `paraelio/settings.ini` survives migration | PASS |
| Playlists and downloads | Backend-owned files under isolated XDG paths survive migration | PASS |
| MPRIS configuration | Seeded backend settings file survives migration | PASS (configuration only) |
| Package metadata and release assets | Publisher suite validates checksum, manifest and three-asset release | PASS |

## Limitations

- The physical desktop-menu launch, window decoration and Wayland/X11 visual
  checks were not run in this headless environment. QML loading and offscreen
  rendering are covered by the CTest suites.
- The live MPRIS D-Bus interface was not exercised locally. The frontend does
  not own MPRIS; its backend configuration survives migration unchanged.
- The release workflow was run in `workflow_dispatch` mode without a tag.
  Publication, upload of `update.json` and the production tag flow remain
  pending explicit maintainer approval.
- The actual legacy artifact check is opt-in through
  `PARAELIO_LEGACY_ARCHIVE`; it is skipped in environments without the
  published archive.
