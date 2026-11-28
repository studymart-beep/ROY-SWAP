# Model manifests

This directory contains model **metadata only**. It does not contain model weights, bundles, checkpoints, or binaries.

No model has been approved for commercial use or redistribution. Do not add weights to the repository until every gate in [`docs/MODEL_LICENSING.md`](../../docs/MODEL_LICENSING.md) is satisfied and recorded. Unresolved model decisions are tracked in [`docs/ARCHITECTURE.md`](../../docs/ARCHITECTURE.md), including U-003 and U-019.

## Manifest format

The engine parser is intentionally simple and dependency-free. Each line is either a comment (`# ...`) or `key = value`. String values may be quoted. Lists use `[a, b, c]`. Numeric values are decimal integers.

Required keys:

- `model_id`, `version`, `format`
- `approval_status` (`candidate`, `test_double`, or `approved`)
- `input_name`, `input_dims`, `input_dtype`
- `output_name`, `output_dims`, `output_dtype`
- `min_memory_bytes`, `min_logical_cores`, `providers`
- `hash_algorithm` (`sha256`), `sha256`, `expected_file_size`

Optional keys: `source_url`, `license_reference`, `license_summary`, `notes`. They are required by validation when `approval_status = approved`.

Integrity verification reads the referenced model file, checks `expected_file_size`, computes SHA-256, and compares it with `sha256`. The engine never downloads, extracts, or writes model files.

## Existing file

- `roy.passthrough-test.v1.manifest` is a **structural test double**. It describes no trained model and no downloadable artifact. Its integrity fields are placeholders, and processing with it requires `ROY_ENGINE_FLAG_TEST_DOUBLE`. Results from this path are frame copies, not AI inference.
