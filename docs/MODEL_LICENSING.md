# Model licensing

## Status

This document defines licensing **requirements**. No AI model, model weight set, or model bundle has been approved. Do not add weights to the repository or distribute a model until every gate below is satisfied and recorded. Phase 0 evaluates existing commercially usable models; proprietary models are a later program using the same manifest and integrity gates.

## Purpose

Roy'Swap is a commercial product. Model selection must consider not only technical quality but also the rights to use, modify, package, distribute, and run models in a paid desktop application.

## Commercial-use gates

A candidate model may proceed to Phase 0 evaluation only if all gates have documented answers:

| Gate | Required answer |
| --- | --- |
| Commercial use | The license permits use in a commercial, paid product |
| Subscription context | The license permits offering the capability through a subscription |
| Weight redistribution | Explicitly permitted if weights are bundled, downloaded, or shipped inside an installer |
| Derivative/export rights | ONNX export, conversion, quantization, or fine-tuning is permitted if planned |
| Attribution | Required notices and attribution are identified |
| Field-of-use restrictions | No restriction conflicts with video-call use or intended platforms |
| Territory restrictions | No unresolved territory limitation |
| Training-data rights | Vendor/provider documentation supports lawful training-data provenance |
| Evaluation-data rights | Test images/videos may be used for internal evaluation |
| Security updates | Vendor or internal process can address model-supply issues |
| Exit path | Licensing terms allow replacement if rights change |

"Open source" or "research use" is not sufficient evidence by itself. Record exact license text, version, source URL, and review date.

## Model-weight licensing

Weights are a distribution decision, not just a file:

- Record whether weights are bundled with the installer, downloaded on demand, or supplied by the user.
- Do not assume that model code and model weights share the same license. Review both separately.
- Record rights for derived weights (quantized, pruned, exported, or fine-tuned versions).
- Do not redistribute third-party weights from repositories whose license prohibits redistribution.
- Do not use weights whose provenance or permitted use cannot be documented.
- Do not include user-generated face images or embeddings in model artifacts.
- If proprietary models are developed later, record their data provenance and ownership in the same manifest system.

## Dependency licensing

Preliminary notes below are **not legal conclusions**. Exact versions, transitive dependencies, and runtime components must be verified before release.

| Component | Proposed role | Preliminary note | Required action |
| --- | --- | --- | --- |
| Tauri 2 | Desktop shell/Rust host | Commonly permissive licensed | Verify exact crates, transitive dependencies, and webview components |
| React + TypeScript | UI | React is commonly MIT licensed | Verify versions and UI library licenses |
| MediaPipe | Face detection/tracking | Commonly Apache-2.0 for core project | Verify chosen build, generated artifacts, platform packages, and transitive deps |
| ONNX Runtime | Inference | Commonly MIT licensed | Verify chosen version, execution-provider components, and native runtime packages |
| ONNX Runtime GPU providers | Optional acceleration | Provider-specific native libraries may have extra terms | Verify DirectML/CUDA/other provider dependencies before enabling |
| SQLite | Local database | Commonly public domain; integration crates vary | Verify Rust/Python bindings and distribution terms |
| Python + FastAPI | Licensing/cloud services | FastAPI and many deps are permissive | Run full dependency license audit |
| PostgreSQL | Cloud database | PostgreSQL license is permissive | Verify client libraries and operational tooling |
| OBS fallback | Fallback virtual camera | Copyleft concerns are possible | Legal review before bundling; may need to remain user-installed |
| Model weights | Core capability | Varies by model | Per-model license dossier required |

Rules:

- Pin dependency versions and record license evidence.
- Review transitive dependencies, native binaries, bundled runtimes, and installer payloads.
- Do not vendor third-party source without explicit approval and a license record.
- Do not bundle OBS until its distribution implications are resolved.
- Do not let a copyleft dependency impose unintended obligations on proprietary components without review.

## Training-data rights

For each candidate model, document:

1. Who trained the model and under what authority.
2. The dataset source and its license or lawful basis.
3. Whether face images or identifiable people were included and with what rights/consent.
4. Whether the model vendor grants downstream commercial use of outputs.
5. Whether fine-tuning or distillation is permitted.
6. Whether evaluation fixtures can be retained internally and for how long.
7. Any territorial, time-limited, or field-of-use restrictions.

If training-data provenance cannot be established, the model is not approved. This is especially important for face models because personal data and biometric concerns may apply.

## Distribution and integrity requirements

- Store only manifests in git: model ID, version, source, license file reference, hash, size, expected runtime, and approval date.
- Never commit model binaries to the repository.
- Model bundles used in builds must match an approved manifest hash.
- Verify integrity before loading a model at runtime.
- Reject unexpected versions, hashes, or metadata.
- Do not silently download replacement weights.
- Release artifacts must include required notices and attribution.
- Keep a recorded rollback path if a model version is withdrawn or rights change.

## Manifest fields (planned)

```text
model_id
version
source_url
license_reference
license_summary
weight_redistribution_rights
training_data_reference
allowed_use
hash_algorithm
hash
expected_file_size
runtime_requirements
approval_date
approved_by
notes
```

## Prohibited actions

- Adding model weights without an approved manifest.
- Assuming a permissive license for code implies permissive weights.
- Using a model licensed only for research or non-commercial use.
- Distributing OBS or any copyleft component without review.
- Copying evaluation images/videos of real people into the repository without rights.
- Changing model versions in a release without updating manifests, hashes, notices, and changelog.
- Claiming training-data rights that have not been documented.

## Unresolved decisions

| ID | Decision needed | Needed before |
| --- | --- | --- |
| U-003 | Specific commercially usable model(s) and weight rights | Phase 0 model gate |
| U-007 | MediaPipe packaging and exact license terms for the chosen version | Phase 0 dependency review |
| U-002 | OBS distribution approach | Phase 1 |
| U-016 | Attribution and notice packaging format for release installers | Phase 2 |
| U-017 | Launch-licensing enforcement for internal preview builds before external distribution | Phase 0/1 |
| U-018 | Cloud/provider terms if models are ever hosted remotely | Phase 5 |
| U-019 | Whether weights are bundled, downloaded on demand, or user-supplied | Phase 0/2 |

## Approval rule

A model is approved only when the license dossier, dependency review, integrity manifest, and training-data record are all complete. Technical benchmark success alone is not approval.
