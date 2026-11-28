# Changelog

All notable changes to Roy'Swap will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Dates use `YYYY-MM-DD`. No release versions are claimed until the first tagged release.

## [Unreleased]

### Added - 2026-11-28

- Initial engineering foundation for Roy'Swap.
- `README.md` with product description, vision, confirmed decisions, planned capabilities, and current status.
- `docs/ARCHITECTURE.md` defining system boundaries, module communication, the common processing interface, local-first processing, future cloud/hybrid design, architecture decision records, and unresolved decisions.
- `docs/PROJECT_STRUCTURE.md` defining the proposed repository layout without creating empty directories.
- `docs/ROADMAP.md` defining the foundation phase, Phase 0 preview, and later product phases with objectives, deliverables, and acceptance criteria.
- `docs/DEVELOPMENT.md` defining coding standards, module boundaries, testing requirements, workflow, and rules for AI coding agents.
- `docs/SECURITY.md` defining biometric-data protection, secure storage, model integrity, application security, and licensing security requirements.
- `docs/PRIVACY.md` defining local-first data handling, camera and microphone privacy, cloud boundaries, and future optional cloud-processing consent.
- `docs/MODEL_LICENSING.md` defining commercial model selection, model-weight and dependency licensing, training-data rights, and distribution integrity requirements.
- `docs/TESTING.md` defining unit, integration, CPU-only, performance, and Windows compatibility testing, including Termux limitations.
- Explicit note that no Phase 0 implementation, engine, payment system, or complete UI has been built or approved.
- Explicit note that Windows hardware, virtual-camera, and performance tests have not been run from the current Termux environment.
- `docs/PHASE0_TASK1_FEASIBILITY.md` recording Phase 0 Task 1 environment inspection, model licensing evidence, ONNX Runtime findings, C++20/MSVC recommendations, CPU-only feasibility, blockers, and the precise next implementation task.

### Changed

- Refined the initial documentation during self-review: added ADR-012 (existing models first), U-017–U-019, the internal-preview licensing caveat, and U-ID traceability for open items.
- Linked the Phase 0 Task 1 feasibility report from `README.md` and `docs/PROJECT_STRUCTURE.md`. The report records evidence and recommendations without resolving U-003, U-005, U-006, U-007, U-008, or U-019.

### Removed

- None.

### Open items carried into implementation

IDs match the unresolved-decision register in `docs/ARCHITECTURE.md`.

- U-001: Windows virtual-camera implementation, Windows 11 Media Foundation feasibility, and driver signing.
- U-002: OBS fallback distribution model.
- U-003: Final model selection and redistribution rights.
- U-004: Exact license-check payload, device identity, and offline/grace behavior.
- U-005: Definition of "suitable hardware" for the 720p/30 FPS target.
- U-006: ONNX Runtime GPU execution-provider choice.
- U-007: MediaPipe packaging and exact license terms.
- U-008: C++ standard and MSVC toolchain baseline.
- U-009: OS-backed key mechanism and key-loss behavior.
- U-010: Session-level vs per-frame hybrid backend switching.
- U-011: Cloud regions, retention, and deletion policy.
- U-012: Installer, updater, and release signature strategy.
- U-013: Multi-face profile assignment UX and limits.
- U-014: Admin authentication/authorization model.
- U-015: Diagnostics collection without biometric leakage.
- U-016: Attribution and notice packaging format for release installers.
- U-017: Launch-licensing enforcement for internal preview builds before external distribution.
- U-018: Cloud/provider terms if models are hosted remotely.
- U-019: Model delivery mechanism (bundled, downloaded, or user-supplied).
