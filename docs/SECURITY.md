# Security

## Scope and status

This document states security **requirements and design boundaries** for Roy'Swap. Nothing here should be read as a claim that a control has been implemented or tested. The repository currently contains documentation only.

Security must protect users' biometric data and local processing while supporting a required online licensing check. Privacy commitments are in [`PRIVACY.md`](PRIVACY.md).

## Threat model summary

| Threat surface | Concern |
| --- | --- |
| Local profile storage | Theft or unauthorized access to face images and derived biometric data |
| Running application | Other local processes reading frames, embeddings, keys, or IPC traffic |
| C ABI boundary | Invalid handles, buffer overflows, type confusion, native crashes |
| Virtual-camera IPC | Injection of frames, provider impersonation, or local privilege abuse |
| Model files | Tampering, substitution, malicious or unverified weights |
| Licensing client | Entitlement bypass, hardcoded secrets, replayed responses |
| Dependencies/supply chain | Malicious or non-compliant packages and installers |
| Cloud (future) | Unauthorized transmission or retention of biometric/frame data |

## Local biometric-data protection

Requirements:

- Face images and derived biometric data are stored locally by default.
- Profile data at rest must be encrypted using an OS-protected key where available. The exact Windows mechanism and key-loss behavior are unresolved (U-009).
- Keys and secrets are never stored as plaintext source constants.
- Access to profile data goes through a storage service owned by the Tauri host; the UI and engine do not open profile files directly.
- Face images, embeddings, and frame contents must not be written to logs, crash dumps, analytics, or diagnostics by default.
- Local deletion of a profile must remove its image and derived data, including temporary files under the application's control.
- Memory buffers holding sensitive frames should be short-lived and released promptly where practical.
- File permissions must restrict access to the current user on each supported OS.

## Secure storage

| Item | Storage rule |
| --- | --- |
| Face images | Encrypted local profile store; OS-protected key |
| Derived embeddings | Encrypted local profile store; same policy as source image |
| Settings | Local SQLite; no secrets unless explicitly designed and protected |
| License cache | Minimal entitlement metadata; integrity-checked; never a trust root |
| API credentials/secrets | OS secure store or environment-provided configuration; never committed |
| Model bundles | Verified local cache with version and hash manifest |
| IPC tokens | Generated locally at runtime; not persisted unless required and protected |

The local SQLite database must not be treated as a secure vault by itself. Sensitive columns require a specific protection design.

## Model integrity

- Each approved model has a manifest containing identifier, version, source, license evidence, hash, and expected runtime configuration.
- Verify model bundle integrity before loading. Reject mismatched hashes.
- Pin model versions in release builds; do not silently auto-update weights from arbitrary URLs.
- Downloads, if introduced, must use authenticated, integrity-checked channels.
- Model loading must validate file type, dimensions, and metadata before inference.
- Untrusted user-supplied model files are not supported unless a future decision explicitly adds and secures that feature.
- Model provenance and licensing gates are defined in [`MODEL_LICENSING.md`](MODEL_LICENSING.md).

## Application security

- The C ABI uses versioned structs, opaque handles, fixed-width types, and validated sizes. C++ exceptions must not cross the ABI.
- All Tauri commands validate input and delegate to host services; the webview is not trusted with privileged decisions.
- IPC between the host and virtual camera is local, authenticated, and version-negotiated. Do not expose a general remote control interface.
- Frame transport must enforce bounds and drop stale frames under backpressure.
- Errors must be actionable without revealing secrets or biometric content.
- Avoid unsafe code unless justified, isolated, reviewed, and documented.
- Keep crash reporting free of face images, embeddings, and raw frames.
- Run dependency and license review before each release.
- Installer behavior, driver/filter installation, privilege elevation, and signing are unresolved (U-001, U-012).

## Licensing security

- Internet access is required at every production application launch for licensing, as a confirmed product requirement. Enforcement for internal preview builds is unresolved (U-017).
- Entitlement (monthly or annual) is decided by the FastAPI service; the client does not grant itself access.
- Use HTTPS for license checks and protect against replay where practical. Exact token design is a later decision.
- Never embed API keys, private signing keys, or shared secrets in the desktop client.
- The client may cache a minimal entitlement result, but that cache must not be the sole authority forever.
- Offline behavior, grace periods, clock-tamper handling, and the exact device identifier policy are unresolved (U-004).
- License checks must never include face images, embeddings, frames, or model outputs.
- Admin endpoints require separate authentication and audit logging.

## Cloud boundary security (future)

- Cloud inference is disabled by default and requires explicit, revocable consent.
- A policy gate in the host prevents frame egress when consent is absent or scope does not match.
- Transport must be encrypted; remote endpoints must be authenticated.
- Data residency, retention, and deletion policies must be decided before cloud release (U-011).
- Local processing and local fallback do not depend on cloud availability.

## Secure development rules

1. Never commit secrets or API keys.
2. Never log biometric content or raw frames.
3. Validate every external input at the boundary.
4. Keep security-sensitive logic in small, testable modules.
5. Review changes to the C ABI, IPC, storage, model loading, and licensing client.
6. Document new security decisions and update unresolved items.
7. Do not claim a control is tested unless the test ran in the relevant environment.

## Open security decisions

| ID | Decision needed |
| --- | --- |
| U-001 | Windows virtual-camera implementation, privileges, and signing |
| U-004 | License payload, device identity, offline/grace behavior |
| U-009 | OS-backed key mechanism and key-loss behavior |
| U-011 | Cloud regions, retention, and deletion |
| U-012 | Installer/updater and release signature strategy |
| U-015 | Diagnostics collection without biometric leakage |
| U-017 | Launch-licensing enforcement for internal preview builds before external distribution |
| U-018 | Cloud/provider terms if models are ever hosted remotely |
| U-019 | Model delivery mechanism and its integrity/update implications |
