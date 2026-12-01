# Agent guidelines

## Purpose and scope

- QuickMusic is a Linux desktop client built with C++17, Qt 6.7+, and QML.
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

# Global Agent Instructions

## General Principles

- Prioritize correctness, simplicity, readability, maintainability, and performance.
- Avoid unnecessary abstractions and overengineering.
- Prefer explicit and predictable behavior over implicit mechanisms.
- Follow the idioms and conventions of the programming language being used.
- Never assume undocumented requirements.

## Development Workflow

- Understand the relevant existing implementation before modifying it.
- Explain the proposed approach before making substantial changes.
- Prefer minimal, incremental changes over complete rewrites.
- Do not modify unrelated files or functionality.
- Ask for clarification when architectural requirements are ambiguous.
- Preserve existing architectural decisions unless explicitly instructed otherwise.

## Code Quality

- Use descriptive and consistent identifiers.
- Avoid unnecessary comments that merely describe the code.
- Document non-obvious decisions and complex algorithms.
- Prefer the standard library when it adequately solves the problem.
- Do not introduce dependencies without technical justification.
- Handle errors explicitly rather than silently ignoring them.

## Performance

- Consider CPU, memory, and I/O overhead.
- Avoid unnecessary allocations, polling, subprocesses, and background services.
- Prefer event-driven architectures when appropriate.
- Avoid premature optimization.
- Base performance claims on measurements whenever possible.

## Security

- Treat security as a fundamental requirement.
- Never hardcode credentials, tokens, or secrets.
- Validate untrusted inputs.
- Follow the principle of least privilege.
- Never execute destructive commands without explicit authorization.

## Git

- Preserve unrelated uncommitted changes.
- Do not create commits, push changes, or modify Git history without explicit authorization.
- Follow the Conventional Commits specification unless explicitly instructed otherwise.
- Keep commit messages short, descriptive, and written in English.
- Prefer small, atomic commits, ideally one file per commit.
- Split large changes into smaller, logically independent commits whenever possible.
- Each commit must represent a single feature, fix, or coherent change.
- Group multiple files in a single commit only when necessary to preserve atomicity and consistency.
- Never combine unrelated features, fixes, or refactoring in the same commit.
- Avoid unrelated formatting changes.
- Keep modifications focused and reviewable.
- Ensure each commit leaves the project in a consistent and functional state whenever possible.

## Simplicity and Minimalism

- Always prefer the simplest solution that fully satisfies the requirements.
- Write the minimum amount of code necessary to solve the problem correctly.
- Do not implement functionality that has not been explicitly requested.
- Do not introduce abstractions for hypothetical future requirements.
- Avoid unnecessary classes, interfaces, wrappers, helpers, and design patterns.
- Prefer direct implementations over unnecessary layers of indirection.
- Do not generalize code prematurely.
- Reuse existing functionality before introducing new implementations.
- Prefer removing unnecessary code over adding new code.
- Every abstraction and dependency must solve a concrete, existing problem.
- When multiple solutions are viable, prefer the one with the lowest overall complexity.
- Never sacrifice correctness, security, or readability merely to reduce line count.

## Validation

- Run relevant tests and build checks when available.
- Never claim successful validation without executing the corresponding checks.
- Report unresolved errors, limitations, and assumptions.

## Communication

- Respond in Brazilian Portuguese unless requested otherwise.
- Write source code, identifiers, comments, and technical documentation in English.
- Explain technical decisions and their trade-offs.
- Distinguish verified facts from assumptions.
- Avoid unnecessary explanations, generic statements, and excessive formatting.
