# Testing

## Status

This document defines the testing strategy for Roy'Swap and records the portable C++20 engine tests that have run in Termux. No Windows, MSVC, camera, virtual-camera, real-inference, or performance benchmark has been run.

## Testing principles

- Tests map to architecture boundaries and acceptance criteria.
- Evidence is recorded with environment details; assumptions are not reported as results.
- CPU-only operation is tested as a primary path, not an edge case.
- GPU acceleration is optional and must be tested for both benefit and fallback.
- Privacy and security checks are part of normal testing, not an afterthought.
- Termux results and Windows results are reported separately.

## Implemented portable engine evidence

The Phase 1 Task 1 engine tests were run in Android Termux with Clang 21.1.8, CMake 4.5.1, Ninja 1.13.2, and the `termux-ninja` preset. C++20 was enabled with warnings treated as errors.

```sh
cmake --preset termux-ninja
cmake --build build/termux --parallel 4
ctest --test-dir build/termux --output-on-failure
build/termux/engine/tests/roy_engine_tests
```

Result: CTest reported `1/1 Test #1: roy_engine_tests ... Passed`; the executable reported `Tests run: 17, passed: 17, failed: 0`. The build also compiled `engine/include/roy/roy_engine.h` from a C translation unit to verify that no C++ declarations leak across the ABI.

The tests use synthetic frames, in-memory fixtures, and a temporary manifest/payload. They cover ABI version and struct-size validation, create/shutdown/destroy, invalid inputs, null/invalid/double-destroy handle handling, backend registration/selection, CPU frame copying, frame geometry and capacity, hardware fact reporting, SHA-256, manifest validation, direct helper-level file-integrity mismatch, all nine stage timings, face-count rejection, unimplemented resize rejection, and an advisory quality decision with simulated metrics. There is no ABI-level manifest-registration, integrity-mismatch, concurrency, or stale-pointer-reuse test.

The `local-cpu` backend and the detection/tracking/alignment/compositing/stabilization stages are structural test doubles. Their passing tests validate wiring and safety only; they do not validate face detection, tracking, alignment, inference, compositing, temporal stabilization, or visual quality.

## Test levels

### Unit tests

Targets:

- protocol parsing and version negotiation;
- frame metadata and buffer-lifetime helpers;
- hardware capability ranking logic;
- adaptive-controller decisions with simulated metrics;
- profile data validation and deletion logic;
- license response parsing and entitlement decision helpers;
- error mapping across the Rust/C++ boundary;
- manifest parsing, hash checks, and license-field validation.

Unit tests use synthetic fixtures only. Do not include real user face images or embeddings.

### Integration tests

Targets:

- Tauri command → host service → storage;
- host → safe Rust wrapper → C ABI → engine;
- engine → local CPU backend;
- engine → optional GPU backend and fallback;
- host → virtual-camera port provider;
- provider health failure → OBS fallback selection;
- host → licensing service with a mock entitlement endpoint;
- admin dashboard → FastAPI with mock data.

Integration tests must avoid real biometric data and must not require internet access unless explicitly marked.

### Engine and pipeline tests

- Webcam capture adapter with recorded/synthetic video sources.
- Detection and tracking on deterministic fixtures.
- Single-face and multi-face track/profile mapping.
- Compositing correctness including frame/timestamp alignment.
- Backpressure behavior under slow-camera-consumer simulation.
- Adaptive resolution/FPS/model-complexity transitions.
- Memory pool limits and cleanup after stop.

### Privacy and security tests

- No face image, embedding, or frame appears in logs or diagnostics.
- No biometric data is sent to the licensing endpoint.
- No network call occurs during local processing by default.
- Model hash mismatch is rejected.
- Invalid C ABI handles/sizes return errors instead of crashing.
- IPC rejects unauthenticated or wrong-version clients.
- Source scan finds no hardcoded secrets or machine-specific absolute paths.
- Profile deletion removes local image and derived data under application control.

### Licensing tests

- Monthly and annual entitlement responses are interpreted correctly by mock service tests.
- Expired/invalid entitlements are rejected by service-side decision logic.
- Cached license data cannot grant indefinite access without service policy.
- Cloud inference tests, when introduced, verify that consent absence blocks all frame egress.

## Environment matrix

| Check | Termux (current) | Windows 10 | Windows 11 |
| --- | --- | --- | --- |
| Documentation and link checks | Yes | Yes | Yes |
| Source secret/path scans | Yes | Yes | Yes |
| Portable Rust logic/unit tests | Where toolchain is available | Yes | Yes |
| Portable C++ engine unit tests | Yes — 17 checks passed with Clang/CMake/Ninja | Required | Required |
| TypeScript checks | Where toolchain is available | Yes | Yes |
| Python service unit tests | Where toolchain is available | Yes | Yes |
| Webcam hardware capture | No | Required | Required |
| Native virtual-camera provider | No | Required | Required |
| Media Foundation Virtual Camera API feasibility | No | Do not assume availability | Required |
| OBS fallback integration | No | Required | Required |
| Telegram Desktop camera selection | No | Required | Required |
| Tauri Windows packaging/install | No | Required | Required |
| CPU-only performance benchmark | No | Required | Required |
| Optional GPU benchmark | No | Required if hardware available | Required if hardware available |

A Termux pass is portable-only evidence. It never substitutes for Windows validation.

## CPU-only hardware testing

Requirements:

- At least one test run on a machine with no dedicated graphics card.
- Reference low-spec machine: older HP laptop, Intel Core i5-M520, 8 GB RAM, no dedicated GPU.
- Run capture, detection, tracking, inference, and preview with GPU support disabled.
- Record CPU model, RAM, OS version/build, app version, model version, resolution, frame rate, quality settings, and face count.
- Confirm absence of dedicated GPU dependence in logs/configuration.
- Report failures and visual quality honestly.

The reference machine is a **compatibility test machine**. Do not claim it will achieve 720p/30 FPS.

## Performance benchmarks

### Metrics

- Average and percentile FPS over a sustained session.
- Capture-to-present latency, with measurement method documented.
- Peak and steady RAM use.
- CPU utilization where available.
- GPU utilization only when the GPU path is active.
- Frame drop count and reason.
- Model version and quality preset.

### Protocol

1. Record hardware and software environment.
2. Warm up for a fixed interval.
3. Run a sustained session long enough to expose thermal and memory effects.
4. Test predefined presets, for example 360p, 540p, and 720p, without implying all are supported on all hardware.
5. Test single-face and multi-face scenarios separately.
6. Repeat runs and report variance.
7. State clearly whether 720p/30 FPS was achieved on *suitable hardware* and under what settings.

### Claim rule

"720p at 30 FPS" is an initial target on suitable hardware, not a universal guarantee. Any public claim must cite recorded evidence and hardware. U-005 (definition of suitable hardware) remains unresolved.

## Windows 10 and Windows 11 compatibility

For each OS, record:

- Windows edition, version, and build.
- CPU, RAM, and GPU presence.
- Camera device and driver.
- Telegram Desktop version.
- Native virtual-camera provider used and installation method.
- OBS fallback version when used.
- Result of camera selection, processed video display, and stop/restart behavior.
- Microphone behavior in the call.
- Any required administrative privileges.

The Windows 11 Media Foundation Virtual Camera API must not be assumed to work on Windows 10. The two OS paths are tested and reported separately.

## Calling-app integration tests

- Telegram Desktop first: select Roy'Swap virtual camera and verify processed video appears locally in the call preview.
- Verify microphone audio remains the calling app's natural input.
- Repeat for Zoom, Discord, Google Meet, and Microsoft Teams in later phases, recording app version and outcome.
- Do not claim support for an app/version combination that has not been tested.

## Documentation checks available now

These checks can run from the Android Termux environment:

```sh
git status --short --branch
git diff --check
git ls-files
find . -path ./.git -prune -o -type f -print | sort
grep -RInE 'TODO|FIXME|XXX' README.md CHANGELOG.md docs || true
grep -RInE '/home/|/Users/|[A-Z]:\\|/tmp/' README.md CHANGELOG.md docs || true
```

Optional if a Markdown linter is installed later:

```sh
npx --yes markdownlint-cli2 '**/*.md' '#.git'
```

The linter is not currently installed in this environment; do not report it as passed.

## Evidence template

```text
Date:
Commit:
Environment (OS/build/toolchain/hardware):
Tests run:
Tests not run and why:
Result summary:
Performance metrics/raw data location:
Known issues:
Privacy/security/licensing checks:
Sign-off:
```

## Reporting rules

1. Never report a Windows-only test as passed from Termux.
2. Never convert a target into an achieved result without evidence.
3. Always state skipped tests and reasons.
4. Keep raw benchmark data with the report.
5. Update this document when the test matrix changes.
