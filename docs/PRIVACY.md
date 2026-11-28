# Privacy

## Scope and status

This document defines privacy commitments and data boundaries for Roy'Swap. It is a design foundation, not a claim that implementation or verification is complete.

The core privacy position is **local-first**: face images, derived biometric data, and video frames stay on the user's computer by default. The required online licensing check is a separate, minimal network action and is not processing.

## Data inventory

| Data | Where it exists by default | Uploaded by default? | Notes |
| --- | --- | --- | --- |
| Face profile images | Local protected storage | No | User-created face images |
| Derived biometric data/embeddings | Local protected storage | No | Treated as sensitive as the source image |
| Webcam frames | Memory/temporary local buffers | No | Used only during an active session |
| Processed frames | Memory and virtual-camera transport | No | Sent to the local virtual camera, not to Roy'Swap services |
| Face tracks/detection metadata | Memory | No | Temporary processing data |
| Settings and quality preferences | Local SQLite | No | Not biometric data |
| License/subscription metadata | Local cache and licensing service | Required launch check | Exact fields unresolved (U-004); must exclude biometric content |
| Diagnostics | Local by default | No | Must exclude images, embeddings, and frames |
| Cloud inference data | Remote only if explicitly enabled in future | No | Consent required before any transmission |

## Local-first data handling

- Processing runs entirely on the customer's computer initially.
- Face images and derived biometric data remain local by default.
- No face image, embedding, or video frame is used for licensing, analytics, or model improvement by default.
- Local storage is owned by the Tauri host and protected according to [`SECURITY.md`](SECURITY.md).
- Users can create multiple face profiles and remove them locally.
- Deleting a profile must remove its image and derived data under the application's control.
- Logs and crash reports must not contain biometric content or raw frames.
- Model files on disk are local assets verified by manifest; they do not contain user biometric data.

## Camera privacy

- Webcam access occurs only after the user starts a session.
- The UI shows which camera is active and provides a clear stop control.
- No background capture, recording, or upload is part of the current design.
- Camera selection is explicit; device capability is reported to the user.
- Virtual camera output stays on the local machine and is exposed only to the calling app through the OS camera device.
- Telegram Desktop and other calling apps select Roy'Swap as a normal camera; Roy'Swap does not join or observe calls through an app API.

## Microphone privacy

- Natural microphone audio is preserved.
- The calling app continues to use the real microphone directly.
- Roy'Swap does not capture, clone, transform, or forward voice audio.
- The engine and virtual-camera frame transport carry video only.

## Cloud-data boundaries

- Cloud processing does not exist in the current product.
- Future cloud inference will be optional and disabled by default.
- No biometric data or video frame may leave the device without explicit, informed consent.
- Consent must state what data is sent, for what purpose, where it is processed, and how to revoke it.
- Local processing must continue to work when cloud is disabled or unavailable, subject only to the required launch licensing check.
- Cloud data regions, retention, and deletion are unresolved (U-011) and must be documented before release.
- Admin access to cloud records must be authenticated and audited.

## Future optional cloud-processing consent

The consent design must meet these requirements:

1. **Explicit:** no pre-checked defaults, and no implied consent from merely using the app.
2. **Granular:** separate consent for cloud processing from licensing and from any diagnostic feature.
3. **Purpose-limited:** data is used only to deliver the user-requested processing.
4. **Revocable:** users can disable cloud processing without losing local functionality.
5. **Explainable:** the UI states which data would be transmitted before enabling it.
6. **Recorded:** consent decisions and changes are auditable without storing face images or frames in the audit log.
7. **Safe default:** absence of consent means local-only processing.

## Licensing network check

- The application requires internet access at every production launch for licensing; internal preview-build enforcement is unresolved (U-017).
- This check must be minimal and must not include face images, embeddings, frames, or model outputs.
- License responses must not become a hidden channel for biometric collection.
- The exact payload, device identifier approach, and offline behavior are unresolved (U-004) and must be published before implementation.

## User controls planned

- Add, rename, select, and delete face profiles.
- Choose camera device and virtual-camera provider.
- Start and stop processing explicitly.
- Choose local CPU, available local GPU, and later cloud only when consented.
- View active quality mode and diagnostics.
- Revoke future cloud consent at any time.

## Privacy rules for agents and changes

1. Do not add network transmission of images, embeddings, or frames without a documented product decision and consent design.
2. Do not add analytics that include biometric content.
3. Do not place face data in logs, tests fixtures from real users, crash dumps, or sample repositories.
4. Do not weaken local-first defaults for convenience.
5. Update this document and [`SECURITY.md`](SECURITY.md) together when data flows change.
