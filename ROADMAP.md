# Project Roadmap

## Development Workflow

Follow [AGENTS.md](AGENTS.md) and the acceptance criteria in [PRS.md](PRS.md).
Implement each feature from an updated `main` in one branch and one PR.
Start the next feature after the preceding feature is merged. Obtain explicit
authorization for pushes, PR creation, and merges.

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

## Completion Criteria

Record implementation, executed checks, and confirmed merge separately. Use
the PR specification to record the first package build, runtime smoke check,
and publication results.
