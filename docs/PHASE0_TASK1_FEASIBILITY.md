# Phase 0 Task 1 — Technical feasibility and environment preflight

**Date:** 2026-11-28
**Phase:** Phase 0, Task 1
**Status:** Documentation and investigation only. No application code, model weights, or Windows-specific implementation was added.

This report records the evidence gathered for the approved Phase 0 feasibility preflight. It does **not** approve a face-swap model, resolve an unresolved decision, or claim that any Windows, camera, virtual-camera, inference, or performance test has passed.

## 1. Scope and boundaries

### Inspected before changes

The following project files were read before this report was created:

- `README.md`
- `CHANGELOG.md`
- `docs/ARCHITECTURE.md`
- `docs/PROJECT_STRUCTURE.md`
- `docs/ROADMAP.md`
- `docs/DEVELOPMENT.md`
- `docs/SECURITY.md`
- `docs/PRIVACY.md`
- `docs/MODEL_LICENSING.md`
- `docs/TESTING.md`

### Excluded from this task

No attempt was made to implement or validate:

- webcam capture or live preview;
- Windows virtual-camera drivers, DirectShow filters, or Media Foundation virtual cameras;
- OBS integration;
- desktop UI or Tauri host;
- payments or subscription enforcement;
- cloud or hybrid processing;
- Telegram integration;
- model downloads, weights, or generated model bundles;
- Windows/MSVC builds or hardware benchmarks.

The architecture decisions in `docs/ARCHITECTURE.md` remain unchanged. ADR-001 through ADR-012 are still the approved design constraints.

## 2. Environment inspection

### 2.1 Host and operating system

Inspected with `uname -a`, `getprop`, `/proc/cpuinfo`, `/proc/meminfo`, and `df -h .`.

| Item | Observed value |
| --- | --- |
| Kernel | `Linux localhost 4.14.141+ #1 SMP PREEMPT Mon Sep 19 16:49:25 CST 2022 aarch64 Android` |
| Android release | `10` |
| Android SDK | `29` |
| Device model | `Infinix X683` |
| SoC / hardware | `MT6769V/CU` |
| CPU count reported | `8` |
| Total memory | `5952024 kB` |
| Free filesystem space at repository mount | About `60G` available |

Interpretation: the environment is an Android/Termux authoring device on ARM64. It is **not** the Windows 10/11 production target and is not evidence for production performance.

### 2.2 Tool availability

Each executable was checked with `command -v <name>`.

| Tool | Result |
| --- | --- |
| `git` | Available in `PATH` |
| `curl` | Available in `PATH` |
| `python`, `python3` | Missing |
| `pip`, `pip3` | Missing |
| `cc`, `gcc`, `g++` | Missing |
| `clang`, `clang++` | Missing |
| `cmake` | Missing |
| `make`, `ninja` | Missing |
| `pkg-config` | Missing |
| `node`, `npm`, `npx` | Missing |
| `cargo`, `rustc` | Missing |
| `java`, `javac` | Missing |
| `wget` | Missing |

`pkg list-installed` produced no matching compiler, CMake, Python, ONNX Runtime, NumPy, make/Ninja, Rust, Node, or protobuf packages.

Consequences:

- No C/C++ compilation, CMake configure/build, native unit test, Python script, or Node-based Markdown lint can be run in the current image.
- ONNX Runtime native libraries, headers, and model inference cannot be exercised here.
- Documentation-level checks using `git`, `curl`, shell utilities, and relative-path inspection are possible.
- Toolchain provisioning is a prerequisite for the next portable code task.

### 2.3 Git state at inspection

Inspected with `git status --short --branch`, `git remote -v`, `git branch -a`, `git log`, `git config --get-regexp '^remote\.'`, `git config --get user.name`, and `git config --get user.email`.

| Item | Observed value |
| --- | --- |
| Branch | `master`, unborn (no commits yet) |
| Working tree | Untracked `CHANGELOG.md`, `README.md`, and `docs/` |
| Remotes | None configured |
| Commits | None |
| Git identity | `Royce Developer <studymart21@gmail.com>` |

The intended repository is `https://github.com/studymart-beep/ROY-SWAP.git` and the intended branch is `main`. Because no remote existed at inspection, adding `origin` later in this task does not overwrite or contradict an existing remote. No force-push is used.

## 3. Android/Termux versus Windows scope

### 3.1 Can be inspected or prepared in the current Termux environment

| Activity | Current status |
| --- | --- |
| Read and update documentation | Possible; done in this task |
| Repository status, diff, whitespace, and path checks | Possible; done after changes |
| Licensing research using `curl`/web access | Possible; done in this task |
| Author versioned C ABI headers and portable interfaces as text | Possible |
| Author deterministic fixture code | Possible, but **not testable** until a compiler/test runner exists |
| Run model-free, portable unit tests | Not currently possible; toolchain missing |
| Validate ONNX Runtime C/C++ linkage | Not currently possible; runtime and native SDK/toolchain missing |
| Validate model manifests and hashes | Not fully possible; no approved weights or hash source |

### 3.2 Requires Windows/MSVC

| Activity | Reason |
| --- | --- |
| MSVC C++20 builds | Requires Visual Studio/MSVC on Windows |
| CMake presets using Visual Studio generator | Requires Windows CMake and Visual Studio |
| ONNX Runtime Windows native package consumption | Requires Windows package restore and MSVC-compatible binaries |
| Camera capture and live preview path for the product | Production target is Windows; no webcam interface was built here |
| DirectShow / Media Foundation virtual camera | Windows-only system APIs |
| OBS fallback | Requires Windows OBS installation and virtual-camera behavior |
| Telegram Desktop camera selection | Requires Windows Telegram Desktop and a produced camera device |
| GPU execution-provider validation | Requires compatible Windows hardware and drivers |
| Installer, signing, and redistributable packaging | Windows-specific release work |
| 720p/30 FPS claims | Must come from measured suitable hardware; no benchmark was run |

Android ONNX Runtime documentation describes an `onnxruntime-android` AAR containing headers and `libonnxruntime.so`, but this is not a production target for Roy'Swap and cannot be used in the current Termux image without an NDK/compiler. It is not treated as validation of Windows behavior.

## 4. Model candidates and licensing evidence

No model is approved. The table records documentary evidence only. “Conditional candidate” means the evidence is promising enough to investigate, **not** that redistribution rights are approved.

| Candidate | Evidence gathered | Commercial / redistribution assessment | Decision |
| --- | --- | --- | --- |
| GHOST `ghost_1_256`, `ghost_2_256`, `ghost_3_256` | Upstream `ai-forever/ghost` license text is Apache License 2.0. Upstream README says pretrained weights are provided in a `weights` folder. FaceFusion metadata labels these three ONNX entries as vendor `ai-forever`, license `Apache-2.0`, year `2022`. | Apache-2.0 is not a non-commercial license and contains redistribution and patent-grant terms. However, the exact downloaded ONNX bundle provenance, coverage of the weights by the repository license, training-data rights, notices, and delivery path have not been independently recorded in a model dossier. | **Conditional candidate; not approved.** Best current lead for the Phase 0 licensing gate. |
| InsightFace `inswapper_128`, `inswapper_128_fp16`, `buffalo_l` | InsightFace README states code is MIT, but training data and models trained with those data are for non-commercial research purposes only; manual and auto-downloaded models follow that policy. It directs inswapper licensing questions to `contact@insightface.ai`. FaceFusion metadata labels inswapper entries `Non-Commercial`. | Explicit non-commercial restriction. A separate commercial license may exist but no such grant is documented here. | **Rejected for bundled commercial use unless a written commercial grant is obtained.** No weights downloaded. |
| SimSwap `simswap_256` | Upstream license is Creative Commons Attribution-NonCommercial 4.0 International. FaceFusion metadata labels `simswap_256` vendor `neuralchen`, license `Non-Commercial`. | CC BY-NC 4.0 restricts NonCommercial use; no commercial grant documented. | **Rejected for commercial preview distribution.** No weights downloaded. |
| HyperSwap `hyperswap_1a_256`, `1b_256`, `1c_256` | FaceFusion metadata labels all three vendor `FaceFusion`, license `ResearchRAIL`, year `2025`. FaceFusion source license is `OpenRAIL-AS`. | Research-oriented license family and third-party metadata only. Exact ResearchRAIL grant for commercial redistribution has not been reviewed and no rights are claimed. FaceFusion code is not proposed for import. | **Not approved.** Requires exact license text and rights review. |
| BlendSwap `blendswap_256` | FaceFusion metadata labels it `Non-Commercial`. | Non-commercial label; no commercial grant documented. | **Not approved.** |
| HiFace `hififace_unofficial_256`, UniFace `uniface_256` | FaceFusion metadata labels both `Unknown`. | No documented redistribution rights. | **Rejected until provenance and license are established.** |
| Proprietary or negotiated models | ADR-012 allows a later proprietary model program using the same manifest and integrity gates. | No specific vendor grant, contract, or distribution right is present in the repository. | **Out of scope for Task 1.** No claim made. |

### 4.1 Dependency licensing notes

| Dependency / source | Evidence | Assessment |
| --- | --- | --- |
| ONNX Runtime | NuGet package license text for `Microsoft.ML.OnnxRuntime` is MIT (Copyright Microsoft Corporation). ONNX Runtime documentation provides C/C++ CPU, CUDA, and DirectML packages. | Runtime license evidence is present. Third-party notices and exact version must still be recorded for release packaging. ONNX Runtime’s license does **not** grant rights to any model weights. |
| MediaPipe | Upstream `LICENSE` is Apache License 2.0. | Promising Apache-2.0 dependency for detection/tracking, but exact version, packaged artifacts, and notices remain unresolved under U-007. MediaPipe is not a face-swap model. |
| FaceFusion | Upstream `LICENSE.md` is `OpenRAIL-AS`. | Used here only as third-party metadata evidence. No FaceFusion source, model bundle, or derived artifact was added. Any future integration requires a separate license decision. |

### 4.2 Licensing conclusion

There is one promising direction — GHOST family models with Apache-2.0 evidence — but there is **no approved model**. Before a model can pass `docs/MODEL_LICENSING.md`, a dossier must record:

1. exact model identifier and immutable file hash;
2. exact source URL and provenance chain;
3. exact license text covering the weights;
4. commercial-use and subscription-use rights;
5. weight redistribution/download/installer rights;
6. derivative/export rights for any ONNX conversion or optimization;
7. training-data provenance and any applicable restrictions;
8. attribution and notice packaging;
9. delivery mechanism under U-019;
10. integrity verification and failure behavior.

No model weights were downloaded, generated, or committed.

## 5. ONNX Runtime compatibility findings

### 5.1 General runtime support

Evidence: ONNX Runtime documentation at `https://onnxruntime.ai/docs/execution-providers/` describes an extensible Execution Provider (EP) framework and lists **Default CPU** in the execution-provider summary.

Evidence: `https://onnxruntime.ai/docs/get-started/with-cpp.html` states:

- `Microsoft.ML.OnnxRuntime` is the CPU Release artifact and supports Windows, Linux, and Mac; x64, x86 on Windows only, and ARM64 on Windows only.
- `Microsoft.ML.OnnxRuntime.Gpu` is the CUDA Release artifact and supports x64.
- `Microsoft.ML.OnnxRuntime.DirectML` is the DirectML Release artifact and supports Windows 10 1709+.
- The C++ API is a thin wrapper around the C API.

Assessment: the documented CPU package and C/C++ API are compatible with the planned architecture, including the accepted C ABI boundary. No runtime package was installed or linked in this environment.

### 5.2 CPU execution provider

- Default CPU is documented as an execution provider.
- CPU packages exist for C/C++ on Windows and other desktop platforms.
- CPU execution does not require CUDA, DirectML, a dedicated GPU, cloud service, or network access.
- The CPU path should remain the first backend behind `ProcessingBackend`; GPU availability must be an optimization only, as required by ADR-005 and the confirmed product direction.
- No CPU inference benchmark was run. No claim is made about 720p/30 FPS on any machine.

### 5.3 Windows GPU providers

| Provider | Documented findings | Assessment |
| --- | --- | --- |
| DirectML | Windows-only. Package table lists Windows 10 1709+. DirectML page states DirectML was introduced in Windows 10 version 1903, currently uses DirectML 1.15.2, and supports ONNX opset 20 with exceptions including Gridsample 20: 5d and DeformConv. Documentation says DirectML is in sustained engineering and new Windows projects should consider or use WinML. | Possible optional path, but U-006 remains open. DML/WinML/CUDA choice must be made after Windows testing and operator compatibility checks. |
| CUDA | Requires NVIDIA hardware, CUDA, and cuDNN; C++ package listed as x64. | Possible optional path for NVIDIA machines only. Must never become a requirement. |
| Other EPs | ONNX Runtime lists many EPs, but none were evaluated for this product task. | No recommendation made. |

The difference between the DirectML package's Windows 10 1709+ listing and the DirectML page's Windows 10 1903 introduction should be reconciled on a Windows machine before choosing a baseline. This report does not resolve that discrepancy.

### 5.4 Android/Termux ONNX Runtime

Evidence: `https://onnxruntime.ai/docs/install/` describes downloading `com.microsoft.onnxruntime:onnxruntime-android` from Maven Central, renaming the AAR to `.zip`, and using headers plus the relevant `libonnxruntime.so`.

Assessment: an Android ARM64 native library exists, but the current Termux image lacks compiler, CMake, NDK, and the runtime package. Android is not the production target. This evidence does not validate Windows/MSVC compatibility or model performance.

### 5.5 Runtime licensing and versioning

- `Microsoft.ML.OnnxRuntime` license evidence is MIT, but third-party notices must be checked for release packaging.
- Pin one exact ONNX Runtime version in the eventual Windows build; do not use `latest`.
- Validate that candidate model ONNX opsets and custom operators are supported by that pinned version and chosen EP.
- No ONNX Runtime package was installed or verified locally.

## 6. C++20 and MSVC toolchain recommendation

The following is a **recommendation only** pending explicit acceptance under U-008. It does not close U-008 and has not been validated on Windows.

### 6.1 Candidate baseline

| Item | Recommended candidate baseline |
| --- | --- |
| IDE / toolset | A currently supported Visual Studio 2022 17.x installation with MSVC v143 / 14.4x |
| Windows SDK | A recent Windows 10/11 SDK, for example `10.0.22621.0` or newer, with explicit Windows 10 target macros and separate Windows 10/11 validation |
| Architecture | x64 first; x86 and ARM64 deferred until there is a concrete requirement |
| Language standard | C++20 via `/std:c++20` |
| Conformance | `/permissive-`, `/Zc:__cplusplus`, `/EHsc`, `/utf-8` |
| Warnings | `/W4 /WX` for the engine; document any narrowly scoped exceptions |
| Build system | CMake with presets; use a Visual Studio 2022 generator or Ninja on Windows; pin the minimum CMake version before implementation |
| ABI | Versioned C ABI at the Rust/C++ boundary; no C++ exceptions, STL types, or MSVC-specific ABI details across it |
| Runtime packaging | Track Visual C++ redistributable and third-party notices under U-012/U-016 |

### 6.2 Evidence and rationale

- Microsoft documents `/std:c++20` as the option that enables C++20 standard-specific behavior.
- Microsoft documents `/permissive-` as the standards-conformance option and notes it is required for C++20 modules support.
- C++20 is appropriate for the planned portable engine interfaces, but MSVC-specific extensions should be avoided so the same engine can later be built with other compilers.
- The C ABI decision in ADR-004 reduces compiler and runtime ABI coupling between the Rust host and C++ engine.
- A single x64 baseline reduces the first Windows compatibility matrix; Windows 10 and Windows 11 still require separate OS tests.

### 6.3 Not validated here

No Visual Studio, MSVC, Windows SDK, CMake, Ninja, or Windows runner is available in this environment. Therefore:

- no compiler option combination was tested;
- no CMake preset was generated;
- no ONNX Runtime native package was restored;
- no Windows binary was produced;
- no claim is made about MSVC build success.

## 7. CPU-only feasibility assessment

### 7.1 Feasible as a technical path

CPU-only inference is feasible as an architectural direction because:

- ONNX Runtime documents a default CPU execution provider and CPU C/C++ packages;
- the C++ API is a thin wrapper over a C API, fitting the accepted engine boundary;
- at least one candidate family — GHOST — has Apache-2.0 licensing evidence and ONNX-model metadata, although it is not yet approved;
- MediaPipe has Apache-2.0 source licensing evidence for a possible detection/tracking path;
- CPU processing is already a confirmed product requirement and must remain the default.

### 7.2 Not yet proven

The CPU path is **not proven** for Roy'Swap because:

- no model is approved and no weights were downloaded;
- no compiler, runtime, or test runner exists in the current environment;
- no ONNX session was created;
- no frame pipeline was implemented;
- no webcam or live preview was tested;
- no detection/tracking/fusion benchmark was run;
- the Windows reference machines were not available;
- U-005 has no measured thresholds;
- 720p/30 FPS is only a conditional target on suitable hardware.

The older HP reference machine (`Intel Core i5-M520`, `8 GB RAM`, no dedicated GPU) remains a low-spec compatibility machine. No performance claim is made for it.

### 7.3 Risk summary

| Risk | Effect | Mitigation |
| --- | --- | --- |
| CPU model latency exceeds frame budget | Live preview drops frames or increases latency | Measure full pipeline on target hardware; adapt resolution/FPS/model complexity; preserve CPU-safe defaults |
| Detection/tracking plus swap overhead | End-to-end cost greater than swap model alone | Benchmark complete pipeline, not isolated model only |
| Missing model rights | Product cannot legally ship | Complete model dossier before distribution; no weights in git |
| Unknown ONNX operator support | Model cannot run on pinned EP | Check opset/custom operators on Windows with pinned ONNX Runtime |
| Toolchain absence | No portable code can be compiled/tested here | Provision minimal toolchain in a separate approved task |
| Windows-only behavior | Termux cannot validate camera/camera driver paths | Keep Windows checks separate and explicit |

## 8. Blockers and unresolved decisions

### 8.1 Open decision register items affected by Task 1

Nothing in this report silently resolves an architecture U-ID.

| ID | Status after Task 1 | Next evidence needed |
| --- | --- | --- |
| U-003 | Open; no model approved | Signed/licensed model dossier with exact weights, rights, and provenance |
| U-005 | Open; no benchmarks run | Hardware matrix, settings, raw FPS/latency/RAM measurements, and threshold definition |
| U-006 | Open; no GPU EP chosen | Windows tests comparing CPU fallback, DirectML/WinML, CUDA if applicable, and operator support |
| U-007 | Open; MediaPipe not packaged or version-pinned here | Exact artifact, version, license notices, and distribution method |
| U-008 | Open; recommendation only above | Explicit acceptance of C++20/MSVC baseline after a Windows build spike |
| U-019 | Open; no delivery mechanism chosen | Decision on bundled, downloaded, or user-supplied models after rights review |

### 8.2 Practical blockers

1. **No build toolchain in Termux.** C/C++ code and ONNX Runtime cannot currently be compiled or tested here.
2. **No approved model.** Commercial redistribution rights, training-data rights, exact ONNX provenance, and notices are not fully documented.
3. **No Windows validation environment.** MSVC builds, camera preview, virtual camera, OBS, Telegram, and GPU EPs cannot be tested from Termux.
4. **No performance evidence.** The 720p/30 FPS target remains conditional on suitable hardware and measured results.
5. **Model delivery unresolved.** U-019 affects installer size, updater behavior, offline operation, and redistribution rights.
6. **Dependency notices incomplete.** Exact ONNX Runtime/MediaPipe versions and third-party notices must be recorded for release packaging.
7. **Remote push may still require credentials/network.** At inspection no remote existed; adding `origin` is safe, but authentication and connectivity can only be confirmed by the push attempt.

## 9. Precise next implementation task

### Proposed Phase 0 Task 2 — portable engine boundary and fixture backend

This task should begin only after explicit approval and after a minimal portable toolchain is available. It does not require model weights, Windows APIs, ONNX Runtime, MediaPipe, camera access, or UI.

**Deliverables:**

1. Add a versioned public C ABI header under `engine/include/roy/` with explicit ABI version, handle types, frame metadata, status codes, and ownership rules.
2. Add a common `ProcessingBackend` interface in portable C++ with initialization, frame processing, metrics, and shutdown operations.
3. Add a deterministic in-memory fixture backend that returns predictable output frames and metrics without inference.
4. Add portable unit tests for:
   - ABI version/structure-size negotiation;
   - invalid handle and invalid argument behavior;
   - frame metadata validation;
   - backend lifecycle and shutdown idempotence;
   - deterministic fixture output and metrics.
5. Add a minimal CMake setup with a portable test target. Any MSVC preset must remain a documented candidate until U-008 is accepted.
6. Update `CHANGELOG.md`, `PROJECT_STRUCTURE.md`, and `TESTING.md` in the same change.

**Acceptance criteria:**

- builds and tests run in an environment with a C++20 compiler and test runner;
- no Windows headers or APIs are used;
- no ONNX Runtime or model dependency is introduced;
- no weights or biometric data are added;
- all Termux limitations are recorded honestly;
- U-003, U-005, U-006, U-007, U-008, and U-019 remain open.

### Separate portable proposal — not started

A text-only model evidence manifest under `models/manifests/` could be authored and shell-checked in Termux without a compiler:

- record candidate IDs, evidence URLs, license labels, source/provenance fields, and hash placeholders;
- add a small shell check for relative paths, duplicate IDs, and completed required fields;
- keep all rights fields as `UNVERIFIED` unless documentary evidence is attached;
- add no weights and approve no model.

This is proposed separately and was **not** implemented in Task 1 because the task requested a proposal before proceeding and no model has passed the licensing gate.

## 10. Evidence register

All external evidence was accessed on 2026-11-28.

| Source URL | What it supports |
| --- | --- |
| `https://raw.githubusercontent.com/deepinsight/insightface/master/README.md` | InsightFace code MIT; models/training data non-commercial research only; inswapper licensing contact |
| `https://raw.githubusercontent.com/ai-forever/ghost/master/LICENSE` | GHOST upstream Apache License 2.0 text |
| `https://raw.githubusercontent.com/ai-forever/ghost/master/README.md` | GHOST pretrained weights are provided in a `weights` folder |
| `https://raw.githubusercontent.com/facefusion/facefusion/master/facefusion/processors/modules/face_swapper/core.py` | Metadata labels for GHOST, HyperSwap, inswapper, SimSwap, BlendSwap, HiFace, and UniFace model entries |
| `https://raw.githubusercontent.com/facefusion/facefusion/master/LICENSE.md` | FaceFusion source license is OpenRAIL-AS |
| `https://raw.githubusercontent.com/neuralchen/SimSwap/main/LICENSE` | SimSwap license is CC BY-NC 4.0 |
| `https://raw.githubusercontent.com/google-ai-edge/mediapipe/master/LICENSE` | MediaPipe source license is Apache License 2.0 |
| `https://www.nuget.org/packages/Microsoft.ML.OnnxRuntime/1.32.0/License` | ONNX Runtime NuGet license evidence is MIT |
| `https://onnxruntime.ai/docs/execution-providers/` | EP framework and Default CPU provider |
| `https://onnxruntime.ai/docs/install/` | Desktop and Android install guidance; `onnxruntime-android` AAR with headers and `libonnxruntime.so` |
| `https://onnxruntime.ai/docs/get-started/with-cpp.html` | C/C++ package matrix, CPU/CUDA/DirectML artifacts, and C++ API as thin wrapper over C API |
| `https://onnxruntime.ai/docs/execution-providers/DirectML-ExecutionProvider.html` | DirectML sustained-engineering note, version 1.15.2, opset 20, Windows 10 1903 note |
| `https://learn.microsoft.com/en-us/cpp/build/reference/std-specify-language-standard-version?view=msvc-170` | `/std:c++20` documentation |
| `https://learn.microsoft.com/en-us/cpp/build/reference/permissive-standards-conformance?view=msvc-170` | `/permissive-` standards-conformance documentation |

## 11. Final feasibility statement

The CPU-first architecture remains technically plausible: ONNX Runtime has documented C/C++ CPU support, the selected C ABI boundary fits the native engine design, and no GPU is required by the runtime. A conditional model direction exists with GHOST, but no model is approved and no weights were obtained.

The current environment can support documentation and limited portable authoring, but not native compilation, inference, Windows builds, camera behavior, or performance evidence. The next safe implementation step is a model-free portable engine boundary with fixture tests, preceded by explicit approval and toolchain provisioning.
