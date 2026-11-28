# Roy'Swap

Roy'Swap is a planned desktop application for real-time AI face swapping in video calls. It will work with existing calling applications by exposing a virtual camera. Roy'Swap will **not** build its own calling platform.

> **Current status: engineering foundation plus portable engine foundation.** The repository contains documentation, a portable C++20 engine foundation, a versioned C ABI, and automated tests that pass in Termux. No desktop UI, camera or virtual-camera implementation, approved model, real AI inference, payment system, cloud inference, or OBS integration has been implemented. Windows/MSVC validation has not been performed.

## Vision

Roy'Swap will let a user join a normal video call as their chosen face profile while keeping the experience private, local, and practical on ordinary hardware:

- **Local-first:** face images, derived biometric data, and video processing stay on the user's computer by default.
- **CPU-first:** CPU-only operation is a first-class requirement. A dedicated graphics card is never required.
- **Optional acceleration:** supported GPU execution paths are used when available and beneficial.
- **Adaptive:** the application detects hardware and adjusts resolution, frame rate, model complexity, and memory use.
- **Compatible:** users keep their existing calling apps; Roy'Swap only supplies processed video.
- **Extensible:** local processing now, optional cloud/hybrid processing later without rebuilding the application.

## Confirmed product direction

| Area | Decision |
| --- | --- |
| Product name | Roy'Swap |
| First platform | Windows 10 and Windows 11 |
| Later platforms | macOS and Linux |
| First calling-app integration | Telegram Desktop |
| Later calling-app integrations | Zoom, Discord, Google Meet, Microsoft Teams, and other compatible apps |
| Virtual camera | Build our own; retain OBS as a fallback |
| AI models | Start with existing commercially usable models; develop proprietary models later |
| Processing location | Entirely local initially; optional cloud later |
| Execution | CPU required, optional GPU acceleration |
| Highest initial target | 720p at 30 FPS on suitable hardware; not a universal guarantee |
| Faces | Single-face and multiple-face replacement |
| Audio | Preserve natural microphone audio; no voice cloning |
| Profiles | Multiple local face profiles per user |
| Data | Face images and derived biometric data remain local by default |
| Monetization | Monthly and annual subscriptions |
| Licensing check | Internet connection required at every production application launch; internal preview enforcement is unresolved (U-017) |
| Backend | Python/FastAPI services; PostgreSQL for cloud data; web admin dashboard |

Unresolved decisions are listed in [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md). Do not treat them as decided.

## Planned capabilities

- Webcam capture with a live processed-video preview.
- Face detection, tracking, and replacement using a replaceable inference backend.
- Local CPU inference through ONNX Runtime CPU Execution Provider.
- Optional local GPU inference through compatible execution providers.
- A common processing interface for local CPU, local GPU, and future optional cloud inference.
- Hardware detection with automatic quality adaptation.
- Single-face and multiple-face replacement.
- Multiple local face profiles with privacy-preserving storage.
- A Windows virtual-camera abstraction with an OBS fallback.
- Integration with Telegram Desktop by selecting Roy'Swap as the camera device.
- Natural microphone passthrough through the calling app; no voice cloning.
- FPS, latency, and RAM monitoring.
- Subscription licensing with a required launch-time online check.
- Future optional cloud processing behind explicit consent and the same processing interface.

## Platform and test status

- Development is currently performed from Android Termux using OpenCode. This is an **authoring environment**, not the production target.
- The production target is Windows 10 and Windows 11. Windows-specific builds, virtual-camera drivers, and hardware performance tests have **not** been run in this environment.
- The first reference compatibility machine is an older HP laptop with an Intel Core i5-M520, 8 GB RAM, and no dedicated graphics card. It is a **low-spec compatibility test machine**, not evidence that 720p/30 FPS will be achieved.
- Portable C++20 engine configuration, build, and unit tests have been run in Termux with Clang/CMake/Ninja; 17 checks passed. See [`docs/ENGINE_FOUNDATION.md`](docs/ENGINE_FOUNDATION.md) and [`docs/TESTING.md`](docs/TESTING.md).
- Phase 0 Task 1 environment and licensing findings are recorded in [`docs/PHASE0_TASK1_FEASIBILITY.md`](docs/PHASE0_TASK1_FEASIBILITY.md). No model is approved and no Windows runtime test was performed.
- Phase 0 and Phase 1 builds are internal previews. Licensing enforcement for any external preview distribution is unresolved (U-017); production launches must enforce the confirmed launch-time check.

## Repository map

Current files:

```text
README.md
CHANGELOG.md
CMakeLists.txt
CMakePresets.json
.gitignore
engine/
  include/roy/roy_engine.h
  src/
  tests/
models/
  manifests/
docs/
  ARCHITECTURE.md
  DEVELOPMENT.md
  ENGINE_FOUNDATION.md
  MODEL_LICENSING.md
  PHASE0_TASK1_FEASIBILITY.md
  PRIVACY.md
  PROJECT_STRUCTURE.md
  ROADMAP.md
  SECURITY.md
  TESTING.md
```

The proposed implementation layout is documented in [`docs/PROJECT_STRUCTURE.md`](docs/PROJECT_STRUCTURE.md). Directories are created only when the files that belong in them exist; empty placeholder directories are avoided.

## Portable engine build

From the repository root with Clang, CMake, and Ninja available:

```sh
cmake --preset termux-ninja
cmake --build build/termux --parallel 4
ctest --test-dir build/termux --output-on-failure
```

The `windows-msvc-candidate` preset is a candidate only. It has not been validated on Windows and does not resolve U-008.

## Documentation

| Document | Purpose |
| --- | --- |
| [Architecture](docs/ARCHITECTURE.md) | System boundaries, module communication, local-first design, future cloud design, and decision records |
| [Engine foundation](docs/ENGINE_FOUNDATION.md) | Phase 1 Task 1 C++20 engine implementation, C ABI, backends, pipeline stages, metrics, and test evidence |
| [Project structure](docs/PROJECT_STRUCTURE.md) | Proposed repository layout and directory responsibilities |
| [Roadmap](docs/ROADMAP.md) | Development phases, objectives, deliverables, and acceptance criteria |
| [Development](docs/DEVELOPMENT.md) | Coding standards, workflow, testing rules, and AI-agent rules |
| [Security](docs/SECURITY.md) | Biometric data protection, secure storage, model integrity, app and licensing security |
| [Privacy](docs/PRIVACY.md) | Local-first data handling, camera/microphone privacy, cloud boundaries, and consent |
| [Model licensing](docs/MODEL_LICENSING.md) | Model, weight, training-data, and dependency licensing requirements |
| [Phase 0 Task 1 feasibility](docs/PHASE0_TASK1_FEASIBILITY.md) | Environment preflight, model and runtime evidence, CPU feasibility, blockers, and next task |
| [Testing](docs/TESTING.md) | Test strategy, CPU-only tests, benchmarks, and Windows compatibility matrix |
| [Changelog](CHANGELOG.md) | Record of project changes |

## Legal and model notice

No AI model has been selected or approved for redistribution. Model weights must not be added to the repository until licensing, training-data rights, and distribution rights are verified. See [`docs/MODEL_LICENSING.md`](docs/MODEL_LICENSING.md).
