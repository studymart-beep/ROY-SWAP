# Proposed project structure

This document describes the **current** repository layout and the **proposed** future layout for Roy'Swap. The current tree lists committed paths as of the Phase 1 Task 1 engine foundation. Other directories are created when the first real file belongs in them; empty placeholder directories are intentionally avoided.

## Current structure

```text
RoySwap/
├── .gitignore
├── README.md
├── CHANGELOG.md
├── CMakeLists.txt
├── CMakePresets.json
├── docs/
│   ├── ARCHITECTURE.md
│   ├── DEVELOPMENT.md
│   ├── ENGINE_FOUNDATION.md
│   ├── MODEL_LICENSING.md
│   ├── PHASE0_TASK1_FEASIBILITY.md
│   ├── PRIVACY.md
│   ├── PROJECT_STRUCTURE.md
│   ├── ROADMAP.md
│   ├── SECURITY.md
│   └── TESTING.md
├── engine/
│   ├── CMakeLists.txt
│   ├── include/roy/roy_engine.h
│   ├── src/                           # portable engine modules and C ABI implementation
│   └── tests/                         # dependency-free C++ tests and test harness
└── models/
    └── manifests/
        ├── README.md
        └── roy.passthrough-test.v1.manifest
```

## Proposed structure

```text
RoySwap/
├── README.md
├── CHANGELOG.md
├── CMakeLists.txt                     # portable C/C++ build entry point
├── CMakePresets.json                  # authoring and candidate platform presets
├── .gitignore                         # build output and local caches
├── docs/                              # durable engineering documentation
│   ├── ARCHITECTURE.md
│   ├── DEVELOPMENT.md
│   ├── ENGINE_FOUNDATION.md
│   ├── MODEL_LICENSING.md
│   ├── PHASE0_TASK1_FEASIBILITY.md
│   ├── PRIVACY.md
│   ├── PROJECT_STRUCTURE.md
│   ├── ROADMAP.md
│   ├── SECURITY.md
│   └── TESTING.md
├── apps/
│   ├── desktop/
│   │   ├── ui/                        # React + TypeScript frontend
│   │   └── src-tauri/                 # Tauri 2 Rust host, commands, and services
│   ├── license-service/               # Python/FastAPI licensing and entitlement service
│   └── admin-dashboard/               # Future web administration dashboard
├── engine/
│   ├── include/roy/                   # Versioned public C ABI headers
│   ├── src/                           # Portable C++ pipeline, backends, and adapters
│   └── tests/                         # Portable engine unit tests
├── crates/
│   ├── roy-engine-sys/                # Raw Rust FFI bindings to the C ABI
│   ├── roy-engine/                    # Safe Rust wrapper around raw bindings
│   ├── roy-ipc/                       # Frame transport and control protocol shared by host and camera
│   └── roy-platform/                  # Hardware detection and OS capability abstractions
├── platform/
│   ├── windows/
│   │   ├── virtual-camera/            # Windows-native virtual-camera implementations
│   │   └── install/                   # Windows installer resources and manifests
│   ├── macos/                         # Future macOS-specific integrations
│   └── linux/                         # Future Linux-specific integrations
├── integrations/
│   ├── obs/                           # OBS fallback adapter and configuration notes
│   └── telegram/                      # Telegram Desktop integration validation notes
├── models/
│   ├── manifests/                     # Model metadata, license records, versions, hashes
│   └── runtime/                       # Ignored local cache for model bundles; no weights in git
├── resources/
│   ├── branding/                      # Logos and product assets
│   └── icons/                         # Application and tray icons
├── scripts/
│   ├── check-docs.sh                  # Portable documentation checks
│   └── check-licenses.sh              # Future manifest/dependency license checks
└── .github/
    └── workflows/                     # Future CI definitions
```

## Directory responsibilities

| Path | Responsibility | Explicitly does not own |
| --- | --- | --- |
| `docs/` | Decisions, architecture, process, testing strategy, privacy/security requirements | Runtime code or generated reports |
| `apps/desktop/ui/` | React/TypeScript screens, local state, typed calls to the Tauri host | Direct database access, direct camera access, biometric processing, direct cloud calls |
| `apps/desktop/src-tauri/` | Tauri 2 host lifecycle, command/event boundary, local SQLite access, secure storage client, licensing client, engine supervisor, virtual-camera controller, metrics aggregation | Inference kernels, calling-platform features, model training |
| `apps/license-service/` | FastAPI licensing, subscription entitlement, validation endpoints, admin API surface | Biometric data, video frames, local profile data |
| `apps/admin-dashboard/` | Web administration for support and entitlement management | End-user desktop UI, local user data |
| `engine/include/roy/` | Stable, versioned C ABI header(s) and public data types | C++ internals leaking across the ABI |
| `engine/src/` | Portable C++ frame/geometry helpers, hardware facts, manifest parsing/integrity, backend contract, nine-stage pipeline, performance metrics, advisory quality decisions, C ABI implementation | OS-specific virtual-camera code, licensing, UI, networking, real inference and installed runtime dependencies |
| `engine/tests/` | Portable engine unit tests, synthetic frames, and deterministic fixtures | Windows-only driver tests, real biometric data, claims of AI inference |
| `crates/roy-engine-sys/` | Generated or hand-maintained raw FFI declarations and link configuration | Safety guarantees or business policy |
| `crates/roy-engine/` | Safe Rust API for frame/control calls and error translation | Business rules that belong in the host |
| `crates/roy-ipc/` | Shared frame/control message definitions, transport helpers, version negotiation | Video processing logic |
| `crates/roy-platform/` | Hardware and OS capability detection behind portable interfaces | Vendor-specific inference implementations |
| `platform/windows/virtual-camera/` | Windows virtual-camera providers (for example DirectShow filter and Windows 11 Media Foundation feasibility work) | Portable engine logic |
| `platform/windows/install/` | Windows packaging, manifests, driver/filter registration resources, signing inputs (references only, never secrets) | Source of truth for product policy |
| `platform/macos/`, `platform/linux/` | Future OS-specific camera and packaging implementations | Current Windows deliverables |
| `integrations/obs/` | OBS fallback configuration, adapter code, and licensing notes | Primary virtual-camera implementation |
| `integrations/telegram/` | Validation notes and test procedures for Telegram Desktop camera selection | Telegram calling implementation; Roy'Swap never becomes the calling platform |
| `models/manifests/` | Metadata, license evidence, version pins, hashes, provenance, and clearly labeled non-production fixtures | Large binary weights or approved-model claims before the licensing gate passes |
| `models/runtime/` | Ignored local model cache on a developer or user machine | Committed source of truth |
| `resources/` | Branding and icons referenced by builds | Licensing records or binaries with unclear rights |
| `scripts/` | Cross-platform developer checks where practical | Product business logic |
| `.github/workflows/` | Future continuous integration definitions | Manual-only release approvals |

## Layout rules

1. **Keep Windows-specific code under `platform/windows/`.** Portable engine code must remain buildable and testable without Windows headers.
2. **Keep one direction of dependency.** UI → Tauri host → safe engine wrapper → raw FFI → C++ engine. The engine never imports Rust host types and never calls the UI.
3. **No empty directories.** Create a directory only with its first committed file.
4. **No committed secrets or machine-specific absolute paths.** Use project-relative paths and environment variables.
5. **No model weights in git.** Store manifests and hashes; keep binary bundles in ignored caches or release artifacts until rights and integrity checks are complete.
6. **No generated build output in source directories.** Add ignore rules before the first build system is introduced.
7. **Place tests near their module or in its designated `tests/` directory.** Avoid a single unrelated test dump.
8. **Document any new top-level directory** in this file in the same change that creates it.
9. **Do not add third-party source trees** to this repository without a licensing decision recorded in [`MODEL_LICENSING.md`](MODEL_LICENSING.md).

## Portability notes for the current environment

- The repository is authored from Android Termux with OpenCode and will later be cloned to Windows.
- Prefer UTF-8 text, LF line endings, relative paths, and case-consistent filenames.
- Termux can validate documentation and portable C++ engine logic. It cannot validate MSVC/Windows builds, Windows virtual-camera drivers, Media Foundation/DirectShow behavior, Tauri Windows packaging, or real hardware performance.
- Do not add Android-only production dependencies. Termux tooling is for authoring and portable checks only.
