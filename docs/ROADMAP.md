# Roadmap

This roadmap describes intended phases, not a promise of dates. The **Foundation** phase is complete at the documentation level, and the explicitly requested **Phase 1 Task 1 portable engine foundation** has been added and tested in Termux. **The Phase 0 preview must not start without explicit approval.** Later phase order may change only through a documented decision that preserves confirmed product requirements.

Phase 0 and Phase 1 builds are internal previews. Whether those preview builds enforce the confirmed launch-time licensing check before any external distribution is unresolved (U-017). Production launches must enforce the check; do not distribute a preview externally until U-017 is decided.

## Phase summary

| Phase | Name | Status |
| --- | --- | --- |
| Foundation | Engineering foundation | Complete (documentation) |
| Phase 1 Task 1 | Portable C++ engine foundation | Implemented and tested in Termux; Windows/MSVC and real inference not validated |
| Phase 0 | Feasibility preview | Planned; approval required |
| Phase 1 | Windows vertical slice with Telegram | Planned |
| Phase 2 | Windows product MVP | Planned |
| Phase 3 | Quality, performance, and multi-face hardening | Planned |
| Phase 4 | Additional calling-app integrations | Planned |
| Phase 5 | Optional cloud/hybrid processing and administration | Planned |
| Phase 6 | macOS and Linux expansion | Planned |
| Phase 7 | Proprietary model program | Planned; ordering unresolved |
| Ongoing | Maintenance and dependency/license review | Continuous |

## Foundation — Engineering foundation

**Objective:** establish durable, reviewable decisions before implementation.

**Deliverables:**

- Product description, vision, capabilities, and status in `README.md`.
- Architecture with module boundaries, communication paths, local-first design, future cloud design, decision records, and unresolved decisions.
- Proposed repository structure without empty placeholder directories.
- Phased roadmap with objectives, deliverables, and acceptance criteria.
- Development rules, security requirements, privacy requirements, model/licensing requirements, and testing strategy.
- Changelog entry for the initial foundation.

**Acceptance criteria:**

- Confirmed product decisions are represented without silent changes.
- Unresolved decisions are explicitly listed rather than invented.
- No application implementation, engine, payment system, or complete UI was added during the Foundation phase.
- Windows test results are not claimed from the Termux environment.

## Phase 1 Task 1 — Portable C++ engine foundation

**Status:** implemented in this repository and tested in Termux. This is a scoped engineering task, not completion of roadmap Phase 1 (Windows vertical slice with Telegram).

**Delivered:**

- Portable C++20 CMake configuration and a versioned C ABI.
- Backend contract, a labeled `local-cpu` passthrough test double, hardware fact detection, model manifest/integrity helpers, frame validation, nine-stage pipeline, metrics, advisory quality decisions, and 17 passing portable checks.

**Not delivered by this task:**

- An approved model, real AI inference, camera capture, desktop UI, virtual camera, OBS integration, Telegram validation, payments, cloud inference, Windows/MSVC validation, or performance evidence.

Details and exact commands are in [`ENGINE_FOUNDATION.md`](ENGINE_FOUNDATION.md) and [`TESTING.md`](TESTING.md). No unresolved decision is closed by this task.

## Phase 0 — Feasibility preview

**Objective:** prove the core technical path on a local, CPU-first machine before building product features.

**Scope boundary:** this phase is a preview, not a complete user experience. It does not include virtual-camera installation, payments, subscriptions, admin tooling, cloud processing, or a full UI.

**Must prove:**

1. Webcam access.
2. Face detection.
3. Face tracking.
4. Integration of a commercially usable face-swapping model.
5. CPU-only inference.
6. Optional GPU acceleration without making a dedicated GPU a requirement.
7. Live processed-video preview.
8. FPS, latency, and RAM monitoring.
9. Measured behavior on ordinary and older laptops.

**Deliverables:**

- Minimal portable C++ engine with a versioned C ABI.
- Minimal Tauri host and preview UI for device selection, profile selection, start/stop, and metrics display.
- MediaPipe-based detection/tracking path and ONNX Runtime inference path behind the common processing interface.
- Local CPU backend and at least one optional GPU backend path, selected by hardware capability.
- Benchmark report with hardware details, settings, raw measurements, and evidence.
- Model license dossier: candidate model, license terms, weight rights, training-data rights, and distribution path.
- Updated architecture and unresolved-decision register after feasibility findings.

**Acceptance criteria:**

- CPU-only preview works on a machine without a dedicated graphics card.
- GPU path is demonstrably optional: failure or absence of GPU support does not block CPU operation.
- Live preview shows captured and processed frames with measurable FPS, end-to-end latency, and RAM use.
- The older HP reference machine (Intel Core i5-M520, 8 GB RAM, no dedicated GPU) is tested and reported honestly; 720p/30 FPS is **not** claimed for it.
- Any 720p/30 FPS claim is supported by recorded hardware, settings, and measurements and is limited to "suitable hardware".
- The selected model passes the licensing gate in [`MODEL_LICENSING.md`](MODEL_LICENSING.md) before distribution.
- No biometric data or video frames leave the machine during this phase.
- No payment code, full UI, cloud service, or virtual-camera driver is introduced.
- Explicit approval was recorded before implementation started.

## Phase 1 — Windows vertical slice with Telegram

**Objective:** deliver processed video from Roy'Swap into Telegram Desktop through a virtual camera.

**Deliverables:**

- Portable virtual-camera abstraction in the host and protocol layer.
- Windows-specific virtual-camera implementation with separate Windows 10 and Windows 11 feasibility outcomes.
- OBS fallback path validated against the same abstraction.
- Shared-memory or equivalent frame transport with backpressure and health checks.
- Telegram Desktop validation notes and procedure.
- Windows 10 and Windows 11 installation smoke-test report.

**Acceptance criteria:**

- Telegram Desktop can select a Roy'Swap-provided camera and display processed video.
- The fallback remains usable when the primary virtual camera is unavailable.
- Microphone audio remains the calling app's natural microphone input; no voice cloning or audio replacement occurs.
- The host, engine, and camera processes fail gracefully and report actionable errors.
- Windows-specific code remains isolated from the portable engine.

## Phase 2 — Windows product MVP

**Objective:** make the Windows slice a usable product with local profiles and subscription licensing.

**Deliverables:**

- Local SQLite profile and settings storage with protected biometric data.
- Multiple face profiles, including add, rename, select, and delete.
- Monthly and annual subscription entitlement flow through the FastAPI licensing service.
- Required online license check at every application launch with documented failure behavior.
- Settings for camera, virtual camera, quality mode, and backend selection.
- Basic diagnostics and privacy controls.
- Windows installer path and uninstall behavior.

**Acceptance criteria:**

- Processing and face data remain local by default.
- No face image, embedding, or frame is uploaded for licensing or normal operation.
- Entitlement decisions are enforced by the service, not trusted from the client.
- Users can understand and revoke active camera use.
- Local data deletion removes profile images and derived data.
- No cloud inference endpoint is exposed or used.

## Phase 3 — Quality, performance, and multi-face hardening

**Objective:** make quality adaptation and multi-face replacement reliable on real hardware.

**Deliverables:**

- Adaptive controller for resolution, frame rate, model complexity, number of tracked faces, and memory budgets.
- Hardware detection with explainable backend selection and manual override.
- Multi-face assignment and profile mapping.
- Performance regression suite and benchmark protocol.
- Memory-bound and long-session stability tests.
- Low-spec laptop optimization report.

**Acceptance criteria:**

- CPU-only operation remains supported after every adaptation change.
- Memory use stays within documented budgets under sustained load.
- Quality changes do not break frame continuity or camera registration.
- Results distinguish low-spec compatibility from the 720p/30 FPS target on suitable hardware.

## Phase 4 — Additional calling-app integrations

**Objective:** reuse the virtual-camera abstraction for Zoom, Discord, Google Meet, and Microsoft Teams.

**Deliverables:**

- Per-app integration validation notes.
- Any app-specific setup documentation.
- Compatibility results for supported Windows versions.

**Acceptance criteria:**

- A compatible app can select the Roy'Swap camera without a custom calling-platform integration.
- Natural microphone behavior is preserved in each tested app.
- Failures are documented per app and version; unsupported behavior is not claimed as supported.

## Phase 5 — Optional cloud/hybrid processing and administration

**Objective:** add optional cloud inference without changing the common processing interface or weakening local-first defaults.

**Deliverables:**

- Remote implementation of the common processing interface.
- Explicit, granular, revocable consent flow for cloud processing.
- Hybrid backend selection policy with local fallback.
- FastAPI cloud endpoints and PostgreSQL persistence where required.
- Web administration dashboard with authenticated access.
- Audit logging for consent and administrative actions.

**Acceptance criteria:**

- The application remains functional for local processing after the required launch license check.
- No video frame, face image, or biometric derivative is sent to the cloud without explicit consent.
- Cloud users can see what is sent, why, and how to disable it.
- Switching between local and cloud backends does not require UI or engine redesign.
- Local processing remains the default in all release configurations.

## Phase 6 — macOS and Linux expansion

**Objective:** port the portable engine and establish platform-specific virtual cameras outside Windows.

**Deliverables:**

- macOS and Linux platform adapters under `platform/`.
- OS-specific packaging and installation notes.
- Compatibility test matrix for each supported OS version.

**Acceptance criteria:**

- Portable engine code is shared; platform-specific code remains isolated.
- Confirmed privacy and CPU-only requirements hold on each platform.
- Platform support is claimed only for versions actually tested.

## Phase 7 — Proprietary model program

**Objective:** develop proprietary models that can replace or complement approved third-party models behind the same interface.

**Deliverables:**

- Research and evaluation records.
- Training-data rights and provenance documentation.
- Model packaging, integrity, and versioning through existing manifests.
- Comparative benchmark report against the approved baseline model.

**Acceptance criteria:**

- The common processing interface does not need to be redesigned for the new model.
- Training-data and output rights are documented before distribution.
- Local-first and CPU-only requirements are preserved unless a documented decision changes them.

## Ongoing — Maintenance and review

- Dependency and license review before each release.
- Model manifest and hash review.
- Security review of licensing, storage, and IPC boundaries.
- Windows 10/11 regression testing.
- Documentation updates whenever a decision changes.
- Changelog updates for every notable change.

## Rules for changing this roadmap

1. Do not silently remove or weaken confirmed product requirements.
2. Record the reason, scope, and consequences of any phase reordering.
3. Update affected architecture, security, privacy, testing, and structure documents in the same change.
4. Keep claims evidence-based; a planned capability is not a completed capability.
