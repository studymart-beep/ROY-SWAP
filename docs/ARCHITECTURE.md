# Architecture

## 1. Purpose and scope

This document defines the engineering architecture for Roy'Swap: module boundaries, responsibilities, communication paths, local-first processing, and the path to future cloud/hybrid processing.

It is a design foundation plus the implemented portable engine foundation from Phase 1 Task 1. Nodes marked "future" or "planned" still do not exist. Implementation is limited to what [`ENGINE_FOUNDATION.md`](ENGINE_FOUNDATION.md) records; Windows-specific work and real model inference remain unvalidated.

## 2. Confirmed constraints driving the design

| Constraint | Architectural consequence |
| --- | --- |
| Windows 10 and Windows 11 first | Windows-specific code is isolated under `platform/windows/`; portable engine code stays OS-independent |
| Telegram Desktop first | Integration happens by camera-device selection; no calling-platform API is required |
| Build our own virtual camera; OBS fallback | A virtual-camera port abstraction has at least one native Windows provider and one OBS fallback provider |
| CPU-only is first-class | Local CPU inference must work with no dedicated GPU; GPU presence is an optimization only |
| Optional GPU acceleration | GPU backends implement the same processing interface and fail back to CPU |
| Local processing initially | Face images, derived biometric data, and frames do not leave the machine by default |
| Future optional cloud/hybrid | Cloud is another backend behind the same interface, gated by explicit consent |
| Adaptive quality | A controller adjusts resolution, frame rate, model complexity, face count, and memory use |
| 720p/30 FPS target | Target applies only to suitable hardware and must be supported by measurements |
| Single- and multi-face support | The pipeline models face tracks and profile assignments from the start; Phase 0 must only prove the core path |
| Natural microphone audio | Audio never enters the engine; the calling app continues to use the real microphone |
| Monthly/annual subscriptions | Licensing is a separate service and client concern, not an engine concern |
| Launch-time internet licensing check | Online check is required at launch even though processing remains local; preview-build enforcement is unresolved (U-017) |
| Existing models first, proprietary later | Start with commercially usable third-party models; proprietary models must fit the same interface and licensing gates |

## 3. High-level system view

```mermaid
flowchart LR
  subgraph Desktop["Roy'Swap desktop application (Windows first; planned)"]
    UI["React + TypeScript UI<br/>inside Tauri webview"]
    HOST["Tauri 2 Rust host<br/>lifecycle, policy, storage, supervision"]
    ABI["Versioned C ABI"]
    ENGINE["C++ processing engine<br/>capture, detection, tracking, inference, compositing"]
    LOCAL["Local backends<br/>CPU required / GPU optional"]
    STORE[("Local SQLite + secure storage")]
    VCAM["Virtual camera port<br/>native Windows providers"]
    OBS["OBS fallback provider"]
  end

  CALL["Telegram Desktop / other calling app"]
  MIC["Natural microphone<br/>unchanged"]
  API["FastAPI services<br/>licensing now; optional inference later"]
  DB[("PostgreSQL cloud database")]
  ADMIN["Web admin dashboard"]
  CLOUD["Future cloud inference backend"]

  UI -->|typed commands and events| HOST
  HOST -->|safe Rust wrapper| ABI
  ABI --> ENGINE
  ENGINE -->|backend contract| LOCAL
  ENGINE -.->|backend contract; future opt-in only| CLOUD
  HOST --> STORE
  HOST -->|control + processed frames| VCAM
  HOST -.->|fallback selection| OBS
  VCAM -->|video camera device| CALL
  OBS -->|video camera device| CALL
  MIC -->|audio untouched| CALL
  HOST -->|HTTPS launch license check| API
  CLOUD --> API
  API --> DB
  ADMIN --> API
```

The diagram describes the intended system. The implemented portion today is the portable C++ engine foundation and C ABI inside the `ENGINE` node; the desktop host, capture adapter, UI, backends with real inference, camera providers, and services are still planned.

## 4. Component responsibilities

| Component | Owns | Does not own |
| --- | --- | --- |
| React/TypeScript UI | Screens, local view state, typed commands to the host, user consent prompts, status display | Camera access, database access, inference, licensing decisions, direct cloud calls |
| Tauri 2 Rust host | Application lifecycle, permission boundaries, local SQLite and secure-storage access, hardware detection, backend selection policy, engine supervisor, virtual-camera controller, metrics aggregation, licensing client | Inference kernels, face-model internals, calling-platform features |
| Versioned C ABI | Stable binary contract, opaque handles, POD structs, error codes, explicit memory ownership, ABI version negotiation | C++ templates/exceptions crossing the boundary, business policy |
| C++ processing engine | Portable frame model, versioned ABI implementation, nine-stage orchestration, backend registry, manifest/integrity helpers, frame metrics, advisory quality decisions | Capture adapter, real face detection/tracking/inference/compositing, OS virtual-camera drivers, licensing, UI, network services |
| Local CPU backend | Planned ONNX Runtime CPU Execution Provider execution; current `local-cpu` registration is a structural passthrough test double, not AI inference | Network access, GPU-only assumptions |
| Local GPU backend | Compatible ONNX Runtime GPU execution when available; capability reporting | Being required for startup; direct virtual-camera access |
| Future cloud backend | Remote execution behind the same backend contract; consent and residency metadata | Default processing, silent uploads, local profile ownership |
| Virtual camera port | Common control/publish contract for camera providers | Face processing, licensing, calling-app behavior |
| Native Windows providers | OS-specific camera device installation and frame publication | Portable pipeline logic |
| OBS fallback | A usable processed-video camera path when the native provider is unavailable | Primary implementation status or licensing approval by default |
| FastAPI services | Licensing, subscription entitlement, admin API, future cloud endpoints | Local biometric data and local video frames by default |
| PostgreSQL | Cloud-side structured records when required | Local profile or frame storage |
| Admin dashboard | Authenticated support/administration workflows | End-user desktop UI and local data |

## 5. Module boundaries and dependency direction

The intended dependency direction is one-way:

```text
UI (React/TS)
  → Tauri host (Rust)
    → safe engine wrapper (Rust)
      → raw FFI crate (Rust)
        → C ABI
          → C++ engine
            → processing backends
```

Additional boundaries:

- `crates/roy-platform/` provides hardware and OS capability facts to the host. It does not select product policy.
- `crates/roy-ipc/` defines frame/control messages shared by the host and camera processes. It performs no inference.
- `platform/windows/` contains Windows-only code. The portable engine must not include Windows headers.
- `integrations/telegram/` contains validation notes and setup procedures, not a calling platform.
- No module imports from a module above it in the chain. No circular dependencies are allowed.

## 6. Communication between modules

| From → To | Mechanism | Rules |
| --- | --- | --- |
| UI → host | Typed Tauri commands with validated payloads | UI never reads/writes SQLite, camera devices, model files, or network endpoints directly |
| Host → UI | Typed events for state, metrics, errors, and consent prompts | Events carry status and identifiers, not raw face images |
| Host → engine | Versioned C ABI through a safe Rust wrapper | Opaque handles, explicit error codes, no C++ exceptions across the ABI |
| Engine → host | callbacks/events for frame results and metrics | Metrics are aggregated; raw frames go to the camera transport, not the UI |
| Host ↔ camera providers | Control channel plus shared frame transport | Local authenticated channel, version negotiation, health checks, backpressure |
| Engine → local backends | In-process interface calls | CPU must be available; GPU is optional and fail-safe |
| Engine → cloud backend (future) | Same processing interface over a remote transport | Only after explicit consent; local fallback remains available |
| Host → SQLite/secure storage | Local-only storage services | Keys from OS-backed storage; no secrets hardcoded |
| Host → FastAPI | HTTPS launch licensing check | Minimal license/device metadata; no biometrics, images, or frames |
| Admin dashboard → FastAPI | Authenticated web API | Separate from end-user client; audited |
| Calling app → virtual camera | OS camera device | Video only; microphone is never routed through Roy'Swap |

### Frame flow

1. Webcam frames enter the engine through a capture adapter.
2. Detection and tracking produce face regions and stable track identifiers.
3. The selected backend applies the active face profile(s).
4. Results are composited into an output frame.
5. The frame is published to the active virtual-camera provider.
6. Metrics are emitted to the host for display and diagnostics.
7. If the provider is unavailable and OBS fallback is enabled, the host switches providers without restarting the engine.

## 7. Processing engine and backends

### 7.1 Common processing interface

All execution backends implement one conceptual contract:

```text
ProcessingBackend {
  id()
  capabilities()
  initialize(config)
  prepare(faceProfiles)
  process(frameBatch, sessionPolicy) -> { frames, metrics }
  applyQualityDecision(decision)
  shutdown()
}
```

- `frameBatch` carries frame data, timestamps, frame identifiers, face tracks, and profile assignments.
- `sessionPolicy` carries quality constraints, local/cloud consent state, and data-residency requirements.
- `capabilities` reports supported resolutions, frame rates, maximum faces, latency class, memory needs, and whether consent is required.
- `applyQualityDecision` is the control surface for the adaptive controller.
- A backend returns structured errors; it never partially succeeds silently.

The implemented C++ contract is narrower than the conceptual interface above: it provides `capabilities()`, `prepare()`, and `process()`, with registration and selection through `BackendRegistry`. No runtime, face-profile, quality-control, or capture adapter is implemented. See [`ENGINE_FOUNDATION.md`](ENGINE_FOUNDATION.md) for the exact built surface.

### 7.2 Backend implementations

| Backend | Location | Status | Notes |
| --- | --- | --- | --- |
| `LocalCpuBackend` | In-process | Contract required; structural test double implemented | Planned ONNX Runtime CPU Execution Provider. Current `local-cpu` registration only copies synthetic frames and is not inference |
| `LocalGpuBackend` | In-process | Planned, not implemented | Compatible ONNX Runtime execution provider when available; must fall back to CPU |
| `CloudBackend` | Remote | Future, not implemented | Same interface; explicit opt-in; never a default path |

### 7.3 Backend selection

The intended hardware detection gathers OS version, CPU capabilities, RAM, available ONNX Runtime providers, and virtual-camera capability. Capability negotiation then ranks supported paths:

1. Prefer a local backend that meets the current quality budget.
2. Use local GPU only when present, supported, and beneficial.
3. Otherwise use local CPU.
4. Consider cloud only when the user has explicitly consented and the policy permits it.

Selections are explainable in the UI. A manual override does not remove safety gates or consent requirements.

Current Phase 1 Task 1 detection records compile-time CPU architecture/SIMD facts, a logical-core hint, and OS-provided memory where available. It registers only the CPU provider, reports no GPU capability, and performs no ranking or virtual-camera detection.

### 7.4 Adaptive quality controller

Inputs: measured FPS, capture-to-present latency, RAM use, backend capabilities, face count, and user preference.

Adjustable knobs:

- input/processing resolution;
- target frame rate;
- model complexity variant;
- number of simultaneously replaced faces;
- memory pool limits and frame queue depth;
- backend selection when more than one eligible local backend exists.

Policy intent:

- prefer stable video continuity over perfect frames;
- drop or degrade frames before allowing unbounded latency;
- never exceed documented memory budgets;
- preserve CPU-only operation;
- never change cloud/consent state for performance reasons;
- expose the active quality mode to the user.

The 720p/30 FPS target is conditional on suitable hardware and recorded measurements. It is not a promise for all machines.

Current Phase 1 Task 1 provides only an advisory decision helper driven by simulated or measured metrics. It does not resize frames, switch backends, or alter a running pipeline.

## 8. Virtual-camera subsystem

### 8.1 Port abstraction

The portable contract exposes provider discovery, start/stop, health status, and frame publication:

```text
VirtualCameraPort {
  enumerateProviders()
  select(providerId)
  start(config)
  publish(frame)
  status()
  stop()
}
```

Providers are interchangeable from the host's perspective. The engine never calls a provider directly.

### 8.2 Windows strategy

| Provider | Target | Status | Constraint |
| --- | --- | --- | --- |
| Native DirectShow-style virtual camera candidate | Windows 10 baseline | Proposed; feasibility pending | May require filter installation, administrative rights, and signing |
| Windows 11 Media Foundation Virtual Camera API candidate | Windows 11 | Feasibility pending | Must **not** be assumed to work on Windows 10 |
| OBS fallback | Windows first | Required fallback, licensing/distribution unresolved | May be user-installed or separately packaged after license review |
| macOS / Linux providers | Later platforms | Not started | Must implement the same port abstraction |

The Windows 10 and Windows 11 paths remain separate until compatibility is demonstrated. A shared abstraction does not prove OS API compatibility.

### 8.3 Frame transport

- Processed frames move through a shared-memory ring or equivalent zero-copy transport with frame metadata.
- The control channel is local, authenticated, and version-negotiated.
- Backpressure policy drops stale frames rather than growing memory without bound.
- Provider health is monitored; the host can switch to the OBS fallback.
- Audio is not part of this transport.

## 9. Local-first data design

| Data | Default location | Default network behavior |
| --- | --- | --- |
| Face images | Local protected profile store | Never uploaded by default |
| Derived biometric data/embeddings | Local protected profile store | Never uploaded by default |
| Webcam/processed frames | Memory and temporary local buffers | Never uploaded by default |
| Settings and quality preferences | Local SQLite | Not uploaded by default |
| License/entitlement metadata | Local cache plus FastAPI service | Required launch-time check; contents must be minimized and documented |
| Diagnostics | Local | No image or embedding content in logs; any future upload requires a decision |

Local-first means processing and biometric storage are local. It does **not** mean the application works without the required launch-time licensing check. Cloud processing is separate from licensing.

## 10. Future cloud and hybrid design

Cloud support is an architectural extension, not a current feature:

- `CloudBackend` implements `ProcessingBackend`, so the pipeline, UI states, and quality controller do not need redesign.
- A policy/consent layer gates every remote call. Cloud is opt-in, purpose-limited, and revocable.
- Session policy records whether a frame may leave the device and which region/storage rules apply.
- Local processing remains the default; local fallback is available when consent is absent, the network fails, or the remote backend is unhealthy.
- Session-level backend selection is a proposed starting point, not a confirmed decision. Per-frame hybrid switching and final selection granularity remain unresolved (U-010) because they increase privacy and consistency risk.
- Cloud endpoints and admin tooling belong to the FastAPI/PostgreSQL services and are not part of Phase 0.

## 11. Licensing and services architecture

- The Tauri host performs an HTTPS license check at every application launch for production builds.
- Subscription entitlement (monthly and annual) is decided by the FastAPI service. The client treats entitlement responses as data, not as a trust root.
- No API keys, secrets, or private signing material are embedded in the client.
- The admin dashboard authenticates against the same service with separate admin credentials and audit logging.
- Enforcement for internal Phase 0/Phase 1 preview builds before any external distribution is unresolved (U-017).
- The exact check payload, offline behavior, grace policy, and update mechanism are unresolved.

## 12. Security and privacy boundaries

- The C ABI is a hardening boundary: validate handles, sizes, enums, and buffer lifetimes. The implemented Phase 1 Task 1 boundary covers registered handles, exact struct sizes, enums, geometry, capacity, and documented buffer ownership. Callers must supply genuinely readable input buffers; IPC hardening remains future work.
- The UI is not trusted with direct access to biometric data.
- Model bundles must be versioned, hashed, and verified before loading. Phase 1 Task 1 provides internal manifest size/hash helpers but does not load bundles or expose verification through the C ABI.
- Secrets must come from secure storage or environment configuration, never source code.
- Detailed requirements are in [`SECURITY.md`](SECURITY.md) and [`PRIVACY.md`](PRIVACY.md).

## 13. Cross-platform and development-environment strategy

- Windows is the production target; Android Termux with OpenCode is the current authoring environment only.
- Portable engine code must not depend on Windows headers, registry, or installed Windows services.
- Windows-specific implementations live under `platform/windows/` and are validated only on Windows.
- No Android-only production dependency is added to the repository.
- Tests are split into portable checks and Windows-only checks; see [`TESTING.md`](TESTING.md).
- Passing a Termux check must never be reported as Windows hardware or virtual-camera verification.

## 14. Architecture decision records

Status "Accepted" means accepted as a design constraint now, not that code exists.

| ID | Decision | Status | Rationale / consequence |
| --- | --- | --- | --- |
| ADR-001 | Local-first processing and biometric storage | Accepted | Privacy requirement; cloud must be opt-in and gated |
| ADR-002 | Integrate through a virtual camera instead of a calling platform | Accepted | Keeps Telegram and future apps separate from Roy'Swap |
| ADR-003 | All processing backends share one processing interface | Accepted | Allows local CPU, local GPU, and future cloud without redesign |
| ADR-004 | C ABI between Rust host and C++ engine | Accepted | Stable boundary with explicit ownership and versioning |
| ADR-005 | Adaptive quality controller with CPU-safe defaults | Accepted | Supports ordinary/older laptops and the conditional performance target |
| ADR-006 | Windows 10/11 first; macOS/Linux later | Accepted | Focuses platform-specific virtual-camera work |
| ADR-007 | OBS remains an available fallback | Accepted as requirement | Distribution/licensing details remain unresolved |
| ADR-008 | Online licensing check at every production launch | Accepted as requirement | Preview enforcement U-017; offline handling and payload details remain unresolved |
| ADR-009 | Cloud/hybrid is a later, optional backend | Accepted | Prevents local-first architecture from being replaced later |
| ADR-010 | Microphone/audio never enters the engine | Accepted | Preserves natural audio; no voice cloning |
| ADR-011 | Documentation-first foundation with no implementation before approval | Accepted | Commercial product foundation must be reviewable |
| ADR-012 | Start with existing commercially usable models; proprietary models later | Accepted | Reduces initial licensing/model risk; proprietary models must reuse the processing interface and manifest gates |

## 15. Unresolved decisions

These are open questions. Do not silently choose an answer during implementation.

| ID | Question | Needed before | Impact |
| --- | --- | --- | --- |
| U-001 | Final Windows 10 and Windows 11 native virtual-camera implementation and driver/filter signing strategy | Phase 1 | Installability, admin rights, OS support |
| U-002 | Whether OBS is user-installed, bundled, or integrated another way | Phase 1 | Licensing and distribution |
| U-003 | Specific face-swap model(s) and commercial redistribution rights | Phase 0 model gate | Product legality and quality |
| U-004 | Exact license-check payload, device identifier policy, and offline/grace behavior | Phase 2 | Privacy and licensing UX |
| U-005 | Definition of "suitable hardware" and documented benchmark thresholds | Phase 0 report | Performance claims |
| U-006 | Which ONNX Runtime GPU execution providers to support | Phase 0 GPU spike | Backend matrix and dependencies |
| U-007 | MediaPipe packaging/distribution and exact license terms for the chosen version | Phase 0 dependency review | Compliance |
| U-008 | C++ language standard and MSVC toolchain baseline | Phase 0 build spike | Build reproducibility |
| U-009 | Exact OS-backed key/secure-storage mechanism and key-loss behavior | Phase 2 | Profile recovery and security |
| U-010 | Session-level vs per-frame hybrid backend switching | Phase 5 | Privacy, latency, consistency |
| U-011 | Cloud regions, retention, and deletion policy | Phase 5 | Consent text and operations |
| U-012 | Installer, updater, and signature strategy | Phase 1/2 | Release security |
| U-013 | Multi-face profile assignment UX and limits | Phase 3 | Usability and performance |
| U-014 | Admin authentication/authorization model | Phase 5 | Dashboard security |
| U-015 | How diagnostics may be collected, if at all, without biometric leakage | Phase 2/5 | Privacy disclosure |
| U-016 | Attribution and notice packaging format for release installers | Phase 2 | Release compliance |
| U-017 | Whether internal Phase 0/Phase 1 preview builds enforce launch licensing before any external distribution | Phase 0/1 | Licensing consistency and preview distribution |
| U-018 | Cloud/provider terms if models are ever hosted remotely | Phase 5 | Model licensing and cloud deployment |
| U-019 | Model delivery mechanism: bundled, downloaded on demand, or supplied by the user | Phase 0/2 | Installer, updater, offline behavior, and rights |

## 16. Explicit non-goals for the current phase

- No calling platform.
- No voice cloning or audio modification.
- No cloud processing or biometric upload.
- No payment processing or full subscription UI.
- No complete end-user UI.
- No virtual-camera driver implementation.
- No claim that Windows tests or hardware benchmarks have passed.
- No Phase 0 implementation without explicit approval.
