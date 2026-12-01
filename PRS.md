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
