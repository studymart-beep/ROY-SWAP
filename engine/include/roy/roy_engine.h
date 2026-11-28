#ifndef ROY_ENGINE_H
#define ROY_ENGINE_H

#include <stddef.h>
#include <stdint.h>

/*
 * Roy'Swap engine C ABI.
 *
 * This is the stable native boundary between the future Rust desktop host and
 * the C++ engine. It exposes only fixed-width integers, C strings, POD
 * structs, and opaque handles. No C++ classes, templates, STL types, or
 * exceptions cross this boundary.
 *
 * Versioning rules:
 *   - Public structs have a fixed layout within a MAJOR version.
 *   - Adding, removing, reordering, or resizing a public field is incompatible
 *     and requires a MAJOR version change.
 *   - PATCH is for compatible implementation fixes. MINOR is reserved for
 *     compatible additions that do not change any existing struct layout or
 *     function signature.
 *   - Callers must set every struct_size field to sizeof(the struct) for this
 *     version; unknown larger or truncated smaller structs are rejected.
 *   - While MAJOR is 0, MAJOR, MINOR, and PATCH must all match exactly.
 *
 * Memory ownership:
 *   - roy_engine_create() returns an opaque handle owned by the caller. The
 *     caller must release it exactly once with roy_engine_destroy().
 *   - Input and output frame buffers remain owned by the caller. The engine
 *     copies what it needs during roy_engine_process(); it does not retain
 *     caller buffer pointers after the call returns. The engine derives the
 *     required input byte count from RoyFrameDescription; callers must supply
 *     at least that many readable bytes.
 *   - Output buffers are written by roy_engine_process() up to the supplied
 *     output_capacity. RoyFrameResult.bytes_written reports the actual count.
 *   - String results are copied into caller-provided fixed-size char arrays.
 *
 * Thread safety:
 *   - Individual C ABI calls on one handle are serialized inside the engine.
 *   - The engine object itself is not intended for direct concurrent C++ use.
 *   - Callers must not destroy a handle while another thread is using it.
 *   - Input/output buffers must not be mutated or shared with another call
 *     until the call returns.
 *
 * Error handling:
 *   - Functions return a RoyStatus code. For calls made with a valid handle,
 *     call roy_engine_get_last_error() for an actionable message.
 *   - Failures before a handle exists, such as roy_engine_create() rejection,
 *     return a status only; there is no handle on which to store last_error.
 *   - No C++ exception is allowed to escape any exported function.
 */

#if defined(_WIN32) && defined(ROY_ENGINE_BUILDING_SHARED)
  #define ROY_ENGINE_API __declspec(dllexport)
#elif defined(_WIN32) && defined(ROY_ENGINE_USING_SHARED)
  #define ROY_ENGINE_API __declspec(dllimport)
#elif defined(__GNUC__) || defined(__clang__)
  #define ROY_ENGINE_API __attribute__((visibility("default")))
#else
  #define ROY_ENGINE_API
#endif

#define ROY_ENGINE_ABI_VERSION_MAJOR 0u
#define ROY_ENGINE_ABI_VERSION_MINOR 1u
#define ROY_ENGINE_ABI_VERSION_PATCH 0u
#define ROY_ENGINE_ABI_VERSION \
  ((ROY_ENGINE_ABI_VERSION_MAJOR << 16) | \
   (ROY_ENGINE_ABI_VERSION_MINOR << 8) | \
   ROY_ENGINE_ABI_VERSION_PATCH)

#define ROY_ENGINE_MAX_ID_LENGTH 128u
#define ROY_ENGINE_MAX_ERROR_LENGTH 256u
#define ROY_ENGINE_STAGE_COUNT 9u

/* Explicit opt-in for structural passthrough/test-double processing. Results
 * produced with this flag are not AI inference. */
#define ROY_ENGINE_FLAG_TEST_DOUBLE 0x1u

typedef struct RoyEngineHandleOpaque RoyEngineHandleOpaque;
typedef RoyEngineHandleOpaque* RoyEngineHandle;

typedef enum RoyStatus {
  ROY_STATUS_OK = 0,
  ROY_STATUS_INVALID_ARGUMENT = 1,
  ROY_STATUS_INVALID_HANDLE = 2,
  ROY_STATUS_NOT_INITIALIZED = 3,
  ROY_STATUS_ALREADY_INITIALIZED = 4,
  ROY_STATUS_NOT_FOUND = 5,
  ROY_STATUS_UNSUPPORTED = 6,
  ROY_STATUS_CAPACITY_EXCEEDED = 7,
  ROY_STATUS_INTEGRITY_MISMATCH = 8,
  ROY_STATUS_MODEL_NOT_APPROVED = 9,
  ROY_STATUS_RUNTIME_FAILURE = 10,
  ROY_STATUS_NOT_IMPLEMENTED = 11
} RoyStatus;

typedef enum RoyBackendKind {
  ROY_BACKEND_KIND_LOCAL_CPU = 1,
  ROY_BACKEND_KIND_LOCAL_GPU = 2,
  ROY_BACKEND_KIND_CLOUD = 3,
  ROY_BACKEND_KIND_TEST_DOUBLE = 4
} RoyBackendKind;

typedef enum RoyPixelFormat {
  ROY_PIXEL_FORMAT_UNKNOWN = 0,
  ROY_PIXEL_FORMAT_RGBA8 = 1,
  ROY_PIXEL_FORMAT_BGRA8 = 2,
  ROY_PIXEL_FORMAT_GRAY8 = 3
} RoyPixelFormat;

typedef struct RoyAbiVersion {
  uint32_t struct_size;
  uint32_t major;
  uint32_t minor;
  uint32_t patch;
  uint32_t packed;
} RoyAbiVersion;

typedef struct RoyEngineConfig {
  uint32_t struct_size;
  uint32_t target_width;
  uint32_t target_height;
  uint32_t target_fps;
  uint32_t max_faces;
  uint32_t preferred_backend; /* RoyBackendKind value; CPU fallback is guaranteed. */
} RoyEngineConfig;

typedef struct RoyFrameDescription {
  uint32_t struct_size;
  uint32_t width;
  uint32_t height;
  uint32_t stride_bytes;
  uint32_t pixel_format;
  uint64_t timestamp_ns;
  uint64_t frame_id;
  uint32_t face_count;
} RoyFrameDescription;

typedef struct RoyProcessingRequest {
  uint32_t struct_size;
  RoyFrameDescription frame;
  char model_id[ROY_ENGINE_MAX_ID_LENGTH];
  char backend_id[ROY_ENGINE_MAX_ID_LENGTH];
  uint32_t flags;
} RoyProcessingRequest;

typedef struct RoyEngineMetrics {
  uint32_t struct_size;
  uint64_t frames_submitted;
  uint64_t frames_completed;
  uint64_t frames_dropped;
  uint64_t errors;
  double average_fps;
  double average_latency_ms;
  uint64_t peak_rss_bytes;
  /* Index order: validation, normalization, detection, tracking, alignment,
   * inference, compositing, stabilization, output. */
  double stage_latency_ms[ROY_ENGINE_STAGE_COUNT];
} RoyEngineMetrics;

typedef struct RoyFrameResult {
  uint32_t struct_size;
  uint32_t width;
  uint32_t height;
  uint32_t stride_bytes;
  uint32_t pixel_format;
  uint64_t timestamp_ns;
  uint64_t frame_id;
  uint32_t face_count;
  uint64_t bytes_written;
  RoyEngineMetrics metrics;
} RoyFrameResult;

typedef struct RoyBackendInfo {
  uint32_t struct_size;
  uint32_t kind;
  char id[ROY_ENGINE_MAX_ID_LENGTH];
  uint32_t available;
  uint32_t max_faces;
  uint32_t requires_consent;
} RoyBackendInfo;

typedef struct RoyErrorInfo {
  uint32_t struct_size;
  uint32_t code;
  char message[ROY_ENGINE_MAX_ERROR_LENGTH];
} RoyErrorInfo;

#ifdef __cplusplus
extern "C" {
#endif

ROY_ENGINE_API uint32_t roy_engine_abi_version(void);

ROY_ENGINE_API RoyStatus roy_engine_get_abi_version(RoyAbiVersion* out_version);

ROY_ENGINE_API RoyStatus roy_engine_check_abi(uint32_t packed_abi_version);

ROY_ENGINE_API RoyStatus roy_engine_create(
    const RoyEngineConfig* config,
    RoyEngineHandle* out_handle);

ROY_ENGINE_API RoyStatus roy_engine_shutdown(RoyEngineHandle handle);

ROY_ENGINE_API RoyStatus roy_engine_destroy(RoyEngineHandle handle);

ROY_ENGINE_API RoyStatus roy_engine_get_last_error(
    RoyEngineHandle handle,
    RoyErrorInfo* out_error);

ROY_ENGINE_API RoyStatus roy_engine_register_model_manifest(
    RoyEngineHandle handle,
    const char* manifest_path);

ROY_ENGINE_API RoyStatus roy_engine_get_backend_count(
    RoyEngineHandle handle,
    uint32_t* out_count);

ROY_ENGINE_API RoyStatus roy_engine_get_backend_info(
    RoyEngineHandle handle,
    uint32_t index,
    RoyBackendInfo* out_info);

ROY_ENGINE_API RoyStatus roy_engine_process(
    RoyEngineHandle handle,
    const RoyProcessingRequest* request,
    const uint8_t* input_bytes,
    uint8_t* output_bytes,
    uint32_t output_capacity,
    RoyFrameResult* out_result);

ROY_ENGINE_API RoyStatus roy_engine_get_metrics(
    RoyEngineHandle handle,
    RoyEngineMetrics* out_metrics);

#ifdef __cplusplus
}
#endif

#endif /* ROY_ENGINE_H */
