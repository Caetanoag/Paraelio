# Legacy updater migration audit (v1.6.0)

This note records the phase 0 feasibility audit for renaming Paraelio to
Paraelio Music and moving to `Paraelio/music-player`. It is evidence for the
v1.6.0 migration decision, not an implementation report.

## Environment and inputs

- Audit date: 2026-12-06.
- Repository: `Paraelio/music-player`, branch `main` at `284bff5`.
- Latest release inspected: `v1.5.3` (tag commit `ffc0c89`), published from the
  transferred repository.
- Published assets: `paraelio-1.5.3-linux-x86_64.tar.gz`,
  `paraelio-1.5.3-linux-x86_64.tar.gz.sha256` and `update.json`.
- Legacy archive size: 143,783,559 bytes. SHA-256:
  `34661ad6d770eda55a9e51910451ce6eefbda0049795f40c8c4c1615da3372b6`.
  The downloaded archive matched the published `.sha256` file.
- Legacy `build-info.json`: frontend `1.5.3` at `ffc0c89…`, Muse Backend
  `1.4.2` at `6c783d36…`.
- The actual extracted `paraelio-1.5.3` binary printed `Paraelio 1.5.3` for
  both `--version` and `--update-probe` with isolated `HOME`/XDG paths.

## Redirect trace (GET)

The legacy updater requests
`https://github.com/Caetanoag/paraelio/releases/latest/download/update.json`.
The observed chain is:

1. `301` to
   `https://github.com/Paraelio/music-player/releases/latest/download/update.json`
2. `302` to
   `https://github.com/Paraelio/music-player/releases/download/v1.5.3/update.json`
3. `302` to
   `https://release-assets.githubusercontent.com/github-production-release-asset/…`
4. `200`

The canonical manifest, checksum and archive URLs follow the same final asset
host behaviour. A range request (`Range: bytes=0-0`) on the archive reached the
asset host and returned `206`, so full archive downloads are not required to
inspect the redirect chain.

## Legacy validator behaviour

The `v1.5.3` source accepts a redirect only when the target is the expected
URL, a known GitHub release asset host, or a tagged manifest under
`/Caetanoag/paraelio/releases/download/v…/update.json`. The first redirect
target in the trace is `https://github.com/Paraelio/music-player/…`, which
matches none of those cases. The legacy controller therefore fails before it
can read the manifest.

The exact `v1.5.3` updater source was compiled against the installed Qt
network stack and run against the live endpoints. It reported:

```
state=checking message=
state=error message=O GitHub retornou um endereço de download inválido.
```

The actual extracted binary was used for `--version` and `--update-probe`.
Triggering the update dialog in the real GUI was not automated in this headless
environment, so the UI interaction itself is `UNVERIFIED`. The network path is
deterministic and the exact tagged controller was exercised directly.

| Check | Result | Reason |
| --- | --- | --- |
| Legacy `--version` / `--update-probe` contract | PASS | Actual `v1.5.3` binary prints `Paraelio 1.5.3`. |
| Legacy automatic update discovery after transfer | FAIL | The first `301` target is outside the old allowlist. |
| Legacy GUI update-dialog interaction | UNVERIFIED | Headless audit environment; exact controller was exercised instead. |

## Compatibility inventory

The following identifiers and locations are unrelated to the public product
name and must remain stable in v1.6.0:

| Item | Current value |
| --- | --- |
| Executable and update helper | `bin/paraelio`, `bin/paraelio-updater` |
| Managed install root | `$XDG_DATA_HOME/paraelio-installation` (`~/.local/share` default) |
| Desktop entry and icon ID | `paraelio.desktop`, `paraelio` |
| Qt application name | `Paraelio` |
| QML module URI | `Paraelio` |
| Frontend settings | `$XDG_CONFIG_HOME/paraelio/settings.ini` |
| Frontend extraction cache | `$XDG_CACHE_HOME/paraelio/backend-tmp` |
| Backend socket | `$XDG_RUNTIME_DIR/muse-backend.sock`, or `$XDG_CONFIG_HOME/muse-backend/muse-backend.sock` |
| Backend state | Backend-owned XDG configuration, state, cache and data |
| MPRIS | Backend-owned; the frontend only toggles `mpris.enabled` through `config_update` |
| Release archive | `paraelio-<version>-linux-x86_64.tar.gz`, root `paraelio-linux/` |
| Manifest and build metadata | `update.json` schema 1; `paraelio` and `muse_backend` keys |

Desktop and icon links under `$XDG_DATA_HOME/applications` and
`$XDG_DATA_HOME/icons` point into the managed root. The managed root contains
only release files and `build-info.json`; account data, preferences,
downloads, history and cache live outside it.

## Decision

Select **path B**. An installed v1.5.3 updater cannot be changed before it
downloads a release, and it rejects the transferred-repository redirect. v1.6.0
must not claim automatic migration from v1.5.3.

The supported recovery path is a verified in-place manual upgrade:

1. Download the v1.6.0 archive and `.sha256` from
   `https://github.com/Paraelio/music-player/releases`.
2. Verify the checksum and extract the archive.
3. Run `./paraelio-linux/install.sh --update` as the regular user. The existing
   `migrate` path validates the new bundle, replaces the managed installation
   atomically and restores the previous bundle if the startup check fails.
4. Do not uninstall first. Data outside the managed root is preserved.

### Verified manual recovery

The migration path was exercised on an isolated Linux x86_64 environment with
the actual published `v1.5.3` archive installed through its own `install.sh`.
The replacement bundle was then applied with the current `paraelio-updater`
through `install.sh --update`, without uninstalling:

- Installed version changed from `Paraelio 1.5.3` to `Paraelio 1.6.0`.
- `$XDG_CONFIG_HOME/muse-backend/auth.json`,
  `$XDG_STATE_HOME/muse-backend/session.json`,
  `$XDG_CACHE_HOME/muse-backend/audio/`, `$XDG_DATA_HOME/muse-backend/downloads/`
  and `$XDG_CONFIG_HOME/paraelio/settings.ini` were unchanged.
- The desktop entry and icon still resolved to the managed installation, with
  one entry each.
- A deliberately failing `1.6.1` bundle rolled back to `1.6.0`.
- Successful `1.6.1` and `1.6.2` bundles upgraded repeatedly with the same data
  preserved and no staging directories left behind.

The automated suite covers the same flow from a synthetic `1.5.3` layout. The
actual published artifact is used for the final migration validation before
release.

Recreating the former personal repository to reclaim its redirect is not part
of this release. Later releases retain the legacy-compatible artifact names and
CLI output for as long as older clients need a compatible update channel.

## Follow-up

- PR 1 must make new clients use the canonical release endpoints with strict
  redirect validation.
- PR 2 must verify the `install.sh --update` path and document the manual
  recovery.
- PR 4 must publish the recovery instructions and the unchanged data paths.
- PR 5 must exercise fresh install, in-place upgrade, rollback, locking and
  invalid-package rejection with isolated XDG directories.
