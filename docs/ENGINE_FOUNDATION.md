# Engine foundation — Phase 1, Task 1

- **Date:** 2026-11-29
- **Status:** Implemented and tested in Termux only. This is a portable C++20 foundation, not a production face-swap engine.

This document records what the first engine task actually built. It does not approve a model, resolve an unresolved decision, or claim Windows/MSVC, camera, virtual-camera, GPU, cloud, or real AI inference behavior.

## 1. Scope

The engine is independent of the future React/Tauri desktop host and the Windows virtual-camera implementation. It has no UI, camera capture, camera driver, OBS, licensing, payment, cloud, or network code.

Phase 1 Task 1 explicitly requested C++20 for this portable foundation. U-008 (C++ standard and MSVC toolchain baseline) remains open: the Windows preset is a candidate only and has not been validated on the HP laptop or with MSVC.

## 2. Repository additions

```text
CMakeLists.txt
CMakePresets.json
.gitignore
engine/
  include/roy/roy_engine.h
  src/                         # config, error, frame, hardware, metrics, model,
                               # SHA-256, backend contract, pipeline, engine,
                               # quality decision helper, C ABI
  tests/                       # dependency-free portable test harness and tests
models/manifests/
  README.md
  roy.passthrough-test.v1.manifest
docs/ENGINE_FOUNDATION.md
```

No model weights, image data, embeddings, or private biometric data are included.

## 3. Versioned C ABI

`engine/include/roy/roy_engine.h` is plain C-compatible POD data: fixed-width integers, C strings, enums, structs, and one opaque handle. No C++ classes, templates, STL containers, or exceptions cross the boundary. The CMake build also compiles the header from a `.c` translation unit as a compatibility check.

The ABI introduces:

- `ROY_ENGINE_ABI_VERSION_MAJOR/MINOR/PATCH` and packed-version helpers.
- `roy_engine_abi_version()`, `roy_engine_get_abi_version()`, and `roy_engine_check_abi()`.
- `roy_engine_create()`, `roy_engine_shutdown()`, and `roy_engine_destroy()`.
- `RoyEngineConfig`, `RoyProcessingRequest`, `RoyFrameResult`, `RoyBackendInfo`, `RoyEngineMetrics`, and `RoyErrorInfo`.
- `roy_engine_process()`, `roy_engine_get_metrics()`, `roy_engine_get_backend_count()`, `roy_engine_get_backend_info()`, and `roy_engine_register_model_manifest()`.
- `roy_engine_get_last_error()` for actionable failures reported through a valid handle; create-time failures return a status only.

Rules:

- Every public struct has a `struct_size` field. This version requires the exact `sizeof` value; unknown larger or truncated smaller structs are rejected. Adding a public field is therefore incompatible and requires a MAJOR ABI change.
- `roy_engine_create()` returns a caller-owned handle. `roy_engine_destroy()` releases it. A live-handle registry rejects null and unregistered handles; callers must not reuse a destroyed handle value or destroy one concurrently with another call.
- Input and output frame buffers remain caller-owned. The engine derives the required input size from `RoyFrameDescription` and cannot verify the caller's actual allocation; callers must supply enough readable bytes. The engine does not retain caller pointers after a call.
- Output bytes are written up to `output_capacity`; `RoyFrameResult.bytes_written` reports the actual count.
- Individual C ABI calls on one handle are serialized. Callers must not destroy a handle while another thread is using it and must not mutate buffers during a call.
- Exported functions catch C++ exceptions and return status codes.
- Business logic stays in the C++ engine; the C ABI layer converts POD inputs/outputs and errors.

`ROY_ENGINE_FLAG_TEST_DOUBLE` is an explicit opt-in for structural passthrough. Without an approved model or that flag, processing returns `ROY_STATUS_MODEL_NOT_APPROVED`.

## 4. Backend contract

`ProcessingBackend` defines `capabilities()`, `prepare()`, and `process()`. `BackendRegistry` registers and selects backends without changing the pipeline.

Implemented:

- `PassthroughCpuBackend` with id `local-cpu`, always logically available, bounded by configured `max_faces`.

Not implemented, but representable by the contract:

- `LocalGpuBackend`, `CloudBackend`, and real ONNX Runtime or MediaPipe execution.

The passthrough backend copies frame rows and preserves frame metadata. It is a wiring/test double and is explicitly **not AI inference**.

## 5. Hardware capability abstraction

Hardware detection reports only facts it can establish on the current platform:

- CPU architecture from compile-time targets.
- Logical core hint from `std::thread::hardware_concurrency()`.
- Compile-time SIMD flags, labeled as compile-time only.
- Total physical memory from `/proc/meminfo`, `GlobalMemoryStatusEx`, or Apple `sysctl`; available memory from Linux `/proc/meminfo` and Windows `GlobalMemoryStatusEx` where exposed. Apple currently reports total memory only.
- CPU provider is always registered. GPU capability list is empty and no GPU backend is claimed.

Detection notes are included in `HardwareCapabilities` so callers do not mistake missing data for a capability.

## 6. Model manifests and integrity

`ModelRegistry` loads, validates, stores, and looks up manifest metadata. The parser is dependency-free and accepts comments plus `key = value` lines. Lists use `[a, b, c]`.

Supported metadata includes model id, version, format, approval status, source/license references, input/output names, dimensions and dtypes, minimum memory/cores, execution providers, hash algorithm, SHA-256 digest, expected file size, and notes.

`verify_model_file()` checks file size and SHA-256 against a manifest. It does not download, unpack, write, or distribute model files. It is an internal helper only in this task: registration parses and validates manifest metadata but does not accept a model-file path, so file integrity verification is not yet exposed through the C ABI and no `ROY_STATUS_INTEGRITY_MISMATCH` path is reachable there.

Approval values are `candidate`, `test_double`, and `approved`. Only `approved` manifests can be processed without `ROY_ENGINE_FLAG_TEST_DOUBLE`; a `test_double` manifest requires the flag. No model is approved. `models/manifests/roy.passthrough-test.v1.manifest` is a structural fixture with placeholder integrity fields and no weight artifact.

## 7. Frame representation and nine stages

`FrameView` is platform-independent: width, height, stride, pixel format, timestamps, frame id, face-count hint, caller-owned bytes, and buffer size. Validation checks dimensions, format, stride, null pointers, overflow, and buffer capacity. RGBA8, BGRA8, and GRAY8 are represented; arbitrary resizing and format conversion are not implemented.

`FramePipeline` runs exactly nine instrumented stages:

| # | Stage | Implemented behavior in this task |
| --- | --- | --- |
| 1 | Input frame validation | Real geometry, pointer, overflow, and `max_faces` checks |
| 2 | Frame normalization | Passthrough when input matches configured dimensions; rejects unimplemented resize |
| 3 | Face detection | Structural test double; no detection |
| 4 | Face tracking | Structural test double; no tracking |
| 5 | Face alignment | Structural test double; no alignment |
| 6 | Model inference | Calls the selected backend; CPU backend copies the frame |
| 7 | Face compositing | Structural test double; no compositing |
| 8 | Temporal stabilization | Structural test double; no stabilization |
| 9 | Output frame generation | Real output validation and byte-count reporting |

`FaceRecord` fields reserve a place for future multi-face track/profile results. The current pipeline does not populate them.

## 8. Performance monitoring and adaptive decisions

`PerformanceMonitor` records submitted, completed, dropped, and errored frames; FPS; average/total latency; per-stage sample count, average, last, and maximum latency; and process RSS/high-water mark where the OS exposes it. The public `RoyEngineMetrics.stage_latency_ms[9]` array exposes average per-stage latency in the documented stage order.

`QualitySettings` and `evaluate_quality()` are advisory decision helpers using simulated/current metrics. They do not resize frames or change a running pipeline. Actual adaptive control remains for a later subsystem.

## 9. Tests executed in Termux

Environment: Android Termux, Clang 21.1.8, CMake 4.5.1, Ninja 1.13.2, C++20, Release, warnings as errors.

Commands:

```sh
cmake --preset termux-ninja
cmake --build build/termux --parallel 4
ctest --test-dir build/termux --output-on-failure
build/termux/engine/tests/roy_engine_tests
```

Result: 1 CTest target and 17 individual checks passed, 0 failed. Coverage includes ABI version and struct-size checks, init/shutdown, null/invalid/double-destroy handle handling, invalid inputs, backend registration/selection, CPU passthrough, frame validation, hardware reporting, SHA-256, manifest parsing/validation, direct helper-level file integrity, all nine stage timings, face-count rejection, resize rejection, and an adaptive quality decision with simulated metrics. There is no ABI-level manifest-registration, integrity-mismatch, concurrency, or stale-pointer-reuse test.

## 10. Not validated here

Termux results do not validate Windows/MSVC builds, Windows 10/11 behavior, virtual cameras, OBS, Telegram, camera capture, GPU execution providers, cloud processing, model licensing, real inference, visual quality, or the 720p/30 FPS target. Those remain separate work and must be reported with the actual Windows environment and hardware. The C ABI currently accepts narrow `const char*` paths; Windows UTF-8 path handling is a future portability consideration.

U-003, U-005, U-006, U-007, U-008, U-019, and all other entries in [`ARCHITECTURE.md`](ARCHITECTURE.md) remain unresolved unless that document explicitly says otherwise.
