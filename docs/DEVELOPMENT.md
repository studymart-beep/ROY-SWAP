# Development

## Scope

This document defines how Roy'Swap is to be developed. It applies to human developers and AI coding agents. The repository contains a portable C++20 engine foundation added under an explicit Phase 1 Task 1 request. The Phase 0 preview, desktop host, camera integration, and real inference still require explicit authorization.

## Engineering principles

1. Keep modules independent and replaceable.
2. Define boundaries before adding features.
3. Prefer small, reviewable changes with evidence.
4. Test behavior, not assumptions.
5. Never silently change confirmed product requirements.
6. Record unresolved decisions instead of inventing answers.
7. Keep local-first behavior as the default.
8. Preserve CPU-only operation.
9. Do not introduce dependencies without a purpose and license review.
10. Keep documentation synchronized with decisions.

## Coding standards

### General

- Use meaningful names that describe intent; avoid abbreviations that are not standard in the domain.
- Keep functions and types focused. Split files when a module starts owning unrelated concerns.
- Use explicit error types and structured results. Do not use silent fallbacks for policy or security failures.
- Validate inputs at boundaries, especially the C ABI, IPC, command handlers, and storage deserialization.
- Avoid global mutable state for business logic. Pass dependencies explicitly.
- Avoid duplicated logic; extract a shared module only when the shared contract is clear.
- Use constants or configuration for tunable values; avoid unexplained magic numbers.
- Prefer UTF-8, LF line endings, and project-relative paths.
- Never hardcode secrets, API keys, tokens, passwords, or machine-specific absolute paths.
- Do not commit generated build output, model weights, credentials, or local databases.
- Comment *why* for non-obvious decisions; keep *what* in clear names and tests.

### Language-specific expectations

| Area | Expectation |
| --- | --- |
| Rust host | Keep Tauri commands thin: validate, delegate to a service, map errors. Keep policy out of FFI glue. |
| C++ engine | Keep code portable and free of Windows headers. Use the C++20 baseline explicitly requested for Phase 1 Task 1. Keep exceptions inside C++; return explicit status codes across the C ABI. |
| C ABI | Version structs and functions. Use opaque handles and fixed-width types. Define ownership for every buffer. |
| TypeScript UI | Use typed command/event contracts. Do not put business rules in components when a shared module is clearer. |
| Python services | Keep endpoints thin; separate entitlement logic from transport. Validate all input. |
| Tests | Use descriptive names, deterministic fixtures, and assertions tied to acceptance criteria. |

The exact production C++ standard and MSVC toolchain baseline remain unresolved (U-008). Phase 1 Task 1 explicitly required C++20 for the portable engine foundation; that scoped choice does not resolve U-008 or validate a Windows/MSVC build.

## Module boundaries

| Module | May depend on | Must not depend on |
| --- | --- | --- |
| React/TS UI | Shared typed contracts provided by the host | SQLite, camera APIs, engine internals, FastAPI endpoints for inference |
| Tauri host | Safe engine wrapper, platform abstractions, storage services, licensing client | UI internals, C++ engine internals, calling apps |
| Safe engine wrapper / raw FFI | Versioned C ABI headers | Host business logic, UI types |
| C++ engine | MediaPipe, ONNX Runtime, portable image/video utilities | Windows virtual-camera APIs, network services, licensing code |
| Processing backends | Engine interface and their inference runtime | UI, camera providers, storage layer |
| Virtual-camera port | Frame/control protocol and OS adapters | Engine internals, inference backends |
| Windows virtual camera | `crates/roy-ipc` contracts and Windows SDK | Portable engine source, UI code |
| Licensing client/service | HTTPS client, entitlement contracts, secure storage | Biometric data, video frames, engine code |
| Admin dashboard | Admin API contracts | End-user local data |

The current engine foundation introduces no third-party runtime dependency. MediaPipe, ONNX Runtime, and any inference runtime listed above remain future candidates subject to U-006, U-007, and license review.

Dependency direction must remain acyclic. A new dependency between modules requires an architecture update in the same change.

## Dependency policy

- Every dependency needs a recorded purpose and license review before release.
- Prefer established, maintained dependencies with clear commercial-use terms.
- Pin versions for reproducible builds; record upgrades in the changelog when notable.
- Do not add Android-only packages as production dependencies; Termux is an authoring environment only.
- Do not vendor third-party source trees without explicit approval and license documentation.
- Do not add model weights to the repository. Store manifests, hashes, and provenance.
- Treat OBS and any other copyleft component as a licensing decision, not a casual dependency.

See [`MODEL_LICENSING.md`](MODEL_LICENSING.md) for licensing gates.

## Testing requirements

- Unit tests for pure logic, error handling, protocol parsing, and policy decisions.
- Integration tests for host↔engine, host↔storage, and host↔camera provider boundaries.
- CPU-only tests that pass with no dedicated graphics card present.
- Optional GPU tests that verify acceleration and verified fallback to CPU.
- Performance benchmarks with recorded hardware, settings, FPS, latency, and RAM.
- Windows 10 and Windows 11 compatibility tests for native virtual-camera providers.
- Privacy/security checks confirming no biometric upload by default and no secrets in source.
- Model manifest verification tests for hashes, versions, and license metadata.

Termux can run documentation checks and portable C++20 engine checks. Windows virtual-camera, driver, packaging, MSVC, and hardware-performance tests must be run on Windows and reported with their environment. See [`TESTING.md`](TESTING.md).

## Development workflow

1. Read the confirmed decisions and unresolved decisions in [`ARCHITECTURE.md`](ARCHITECTURE.md).
2. Confirm the task is allowed at the current phase; stop if it requires explicit approval.
3. Write or update the relevant design note before changing code.
4. Make the smallest coherent change that satisfies the task.
5. Add or update tests with the change.
6. Run every check available in the current environment and record what was not run.
7. Update documentation that the change affects, including `CHANGELOG.md` for notable changes.
8. Request review; address boundary, security, privacy, and licensing concerns.
9. Commit with a short imperative subject and references to relevant phase or decision IDs.

### Change checklist

- [ ] Confirmed product requirements unchanged, or a decision was explicitly recorded.
- [ ] No new circular dependency or duplicated responsibility.
- [ ] No hardcoded secret or absolute path.
- [ ] Tests added/updated where practical.
- [ ] Documentation and changelog updated.
- [ ] Environment-specific tests clearly labeled as passed or not run.
- [ ] Licensing implications checked.

## Rules for AI coding agents

AI coding agents operate under the same rules plus the following:

1. **Do not begin Phase 0 implementation without explicit approval.** Documentation and review tasks are allowed now.
2. Do not implement the face-swapping engine, payment system, cloud service, complete UI, or virtual-camera driver unless explicitly requested in an approved phase.
3. Do not silently change confirmed product requirements. If a request conflicts with them, stop and ask.
4. Do not invent answers to unresolved decisions. Add or update the unresolved-decision register and ask.
5. Never generate, embed, or guess secrets, API keys, tokens, or private credentials.
6. Never claim model, dependency, training-data, or distribution rights without evidence in [`MODEL_LICENSING.md`](MODEL_LICENSING.md).
7. Never claim Windows tests, driver behavior, or hardware performance passed from Termux.
8. Keep changes small and traceable. Do not rewrite unrelated files.
9. Separate Windows-specific code from portable engine code.
10. Use project-relative paths; do not assume `/tmp`, home directories, or drive letters from another machine exist.
11. Prefer reading existing files before editing; do not overwrite user work.
12. Add tests for behavior you introduce; if a test cannot run here, say so explicitly.
13. Update all affected documents and the changelog in the same change.
14. Report uncertainty, skipped validation, and new risks rather than hiding them.

## Definition of done

A task is done when:

- the change matches an approved phase and the architecture boundaries;
- tests and checks appropriate to the environment have been run and reported;
- documentation and changelog reflect the change;
- no unresolved decision was silently resolved;
- security, privacy, and licensing implications were considered;
- remaining work is stated explicitly.
