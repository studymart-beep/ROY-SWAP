#include "engine.hpp"
#include "error.hpp"
#include "frame.hpp"
#include "processing_backend.hpp"
#include "roy/roy_engine.h"

#include <algorithm>
#include <cstring>
#include <exception>
#include <limits>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

constexpr std::uint64_t kHandleMagic = 0x524F59534E474E31ULL;

// Definition of the opaque type declared by the public C header. It exists
// only in this translation unit; C++ types never cross the ABI boundary.
struct RoyEngineHandleOpaque {
  std::uint64_t magic{kHandleMagic};
  std::mutex mutex;
  std::unique_ptr<roy::engine::Engine> engine;
  std::string last_error;
  RoyStatus last_code{ROY_STATUS_OK};
};

namespace {

using HandlePtr = std::shared_ptr<RoyEngineHandleOpaque>;

std::mutex& registry_mutex() {
  static std::mutex mutex;
  return mutex;
}

std::unordered_map<RoyEngineHandle, HandlePtr>& live_handles() {
  static std::unordered_map<RoyEngineHandle, HandlePtr> handles;
  return handles;
}

HandlePtr find_handle(RoyEngineHandle handle) noexcept {
  if (handle == nullptr) {
    return {};
  }
  try {
    std::lock_guard<std::mutex> lock(registry_mutex());
    const auto found = live_handles().find(handle);
    if (found == live_handles().end()) {
      return {};
    }
    return found->second;
  } catch (...) {
    return {};
  }
}

template <typename T>
bool valid_struct_size(std::uint32_t size) noexcept {
  return size == static_cast<std::uint32_t>(sizeof(T));
}

std::string bounded_string(const char* data, std::size_t capacity) {
  const std::string_view view(data, capacity);
  const std::size_t terminator = view.find('\0');
  return std::string(terminator == std::string_view::npos
                         ? view
                         : view.substr(0U, terminator));
}

void copy_to_c_string(char* destination,
                      std::size_t capacity,
                      std::string_view source) noexcept {
  if (capacity == 0U || destination == nullptr) {
    return;
  }
  const std::size_t count = std::min(capacity - 1U, source.size());
  if (count > 0U) {
    std::memcpy(destination, source.data(), count);
  }
  destination[count] = '\0';
}

void set_error(RoyEngineHandleOpaque& wrapper,
               RoyStatus code,
               const std::string& detail) noexcept {
  wrapper.last_code = code;
  try {
    std::string message(roy::engine::public_status_name(code));
    if (!detail.empty()) {
      message.append(": ");
      message.append(detail);
    }
    wrapper.last_error = std::move(message);
  } catch (...) {
    wrapper.last_error.clear();
  }
}

RoyStatus map_status(const HandlePtr& wrapper,
                     roy::engine::Status status,
                     const std::string& detail) {
  const RoyStatus public_status = roy::engine::to_public_status(status);
  set_error(*wrapper, public_status, detail);
  return public_status;
}

void fill_metrics(const roy::engine::MetricsSnapshot& source,
                  RoyEngineMetrics& destination) noexcept {
  static_assert(ROY_ENGINE_STAGE_COUNT == roy::engine::kStageCount,
                "C ABI stage count must match the internal pipeline");

  destination.struct_size = static_cast<std::uint32_t>(sizeof(RoyEngineMetrics));
  destination.frames_submitted = source.frames_submitted;
  destination.frames_completed = source.frames_completed;
  destination.frames_dropped = source.frames_dropped;
  destination.errors = source.errors;
  destination.average_fps = source.average_fps;
  destination.average_latency_ms = source.average_latency_ms;
  destination.peak_rss_bytes = source.peak_rss_bytes;

  for (std::size_t index = 0U; index < ROY_ENGINE_STAGE_COUNT; ++index) {
    const roy::engine::StageStats& stats = source.stages[index];
    destination.stage_latency_ms[index] =
        stats.samples == 0U
            ? 0.0
            : stats.total_ms / static_cast<double>(stats.samples);
  }
}

void fill_result(const roy::engine::EngineFrameResult& source,
                 RoyFrameResult& destination) noexcept {
  destination.struct_size = static_cast<std::uint32_t>(sizeof(RoyFrameResult));
  destination.width = source.frame.width;
  destination.height = source.frame.height;
  destination.stride_bytes = source.frame.stride_bytes;
  destination.pixel_format =
      roy::engine::pixel_format_to_public(source.frame.format);
  destination.timestamp_ns = source.frame.timestamp_ns;
  destination.frame_id = source.frame.frame_id;
  destination.face_count = source.frame.face_count;
  destination.bytes_written = source.bytes_written;
  fill_metrics(source.metrics, destination.metrics);
}

}  // namespace

extern "C" {

ROY_ENGINE_API uint32_t roy_engine_abi_version(void) {
  return ROY_ENGINE_ABI_VERSION;
}

ROY_ENGINE_API RoyStatus roy_engine_get_abi_version(RoyAbiVersion* out_version) {
  if (out_version == nullptr ||
      !valid_struct_size<RoyAbiVersion>(out_version->struct_size)) {
    return ROY_STATUS_INVALID_ARGUMENT;
  }
  out_version->major = ROY_ENGINE_ABI_VERSION_MAJOR;
  out_version->minor = ROY_ENGINE_ABI_VERSION_MINOR;
  out_version->patch = ROY_ENGINE_ABI_VERSION_PATCH;
  out_version->packed = ROY_ENGINE_ABI_VERSION;
  return ROY_STATUS_OK;
}

ROY_ENGINE_API RoyStatus roy_engine_check_abi(std::uint32_t packed_abi_version) {
  // While MAJOR is 0, all components must match exactly.
  return packed_abi_version == ROY_ENGINE_ABI_VERSION ? ROY_STATUS_OK
                                                      : ROY_STATUS_INVALID_ARGUMENT;
}

ROY_ENGINE_API RoyStatus roy_engine_create(const RoyEngineConfig* config,
                                           RoyEngineHandle* out_handle) {
  try {
    if (out_handle == nullptr) {
      return ROY_STATUS_INVALID_ARGUMENT;
    }
    *out_handle = nullptr;
    if (config == nullptr ||
        !valid_struct_size<RoyEngineConfig>(config->struct_size)) {
      return ROY_STATUS_INVALID_ARGUMENT;
    }

    const roy::engine::EngineConfig engine_config =
        roy::engine::engine_config_from_public(*config);
    std::string detail;
    const roy::engine::Status config_status =
        roy::engine::validate_engine_config(engine_config, detail);
    if (config_status != roy::engine::Status::Ok) {
      return roy::engine::to_public_status(config_status);
    }

    auto wrapper = std::make_shared<RoyEngineHandleOpaque>();
    wrapper->engine = std::make_unique<roy::engine::Engine>(engine_config);
    const roy::engine::Status init_status = wrapper->engine->initialize(detail);
    if (init_status != roy::engine::Status::Ok) {
      return roy::engine::to_public_status(init_status);
    }

    RoyEngineHandle handle = static_cast<RoyEngineHandle>(wrapper.get());
    {
      std::lock_guard<std::mutex> lock(registry_mutex());
      live_handles().emplace(handle, std::move(wrapper));
    }
    *out_handle = handle;
    return ROY_STATUS_OK;
  } catch (...) {
    return ROY_STATUS_RUNTIME_FAILURE;
  }
}

ROY_ENGINE_API RoyStatus roy_engine_shutdown(RoyEngineHandle handle) {
  try {
    const HandlePtr wrapper = find_handle(handle);
    if (!wrapper || wrapper->magic != kHandleMagic) {
      return ROY_STATUS_INVALID_HANDLE;
    }
    std::lock_guard<std::mutex> lock(wrapper->mutex);
    if (wrapper->engine == nullptr || !wrapper->engine->is_initialized()) {
      set_error(*wrapper, ROY_STATUS_NOT_INITIALIZED, "engine is not initialized");
      return ROY_STATUS_NOT_INITIALIZED;
    }
    wrapper->engine->shutdown();
    set_error(*wrapper, ROY_STATUS_OK, {});
    return ROY_STATUS_OK;
  } catch (...) {
    return ROY_STATUS_RUNTIME_FAILURE;
  }
}

ROY_ENGINE_API RoyStatus roy_engine_destroy(RoyEngineHandle handle) {
  try {
    const HandlePtr wrapper = find_handle(handle);
    if (!wrapper || wrapper->magic != kHandleMagic) {
      return ROY_STATUS_INVALID_HANDLE;
    }
    std::lock_guard<std::mutex> lock(wrapper->mutex);
    {
      std::lock_guard<std::mutex> registry_lock(registry_mutex());
      live_handles().erase(handle);
    }
    wrapper->magic = 0U;
    if (wrapper->engine != nullptr) {
      wrapper->engine->shutdown();
      wrapper->engine.reset();
    }
    set_error(*wrapper, ROY_STATUS_OK, {});
    return ROY_STATUS_OK;
  } catch (...) {
    return ROY_STATUS_RUNTIME_FAILURE;
  }
}

ROY_ENGINE_API RoyStatus roy_engine_get_last_error(RoyEngineHandle handle,
                                                   RoyErrorInfo* out_error) {
  try {
    const HandlePtr wrapper = find_handle(handle);
    if (!wrapper || wrapper->magic != kHandleMagic) {
      return ROY_STATUS_INVALID_HANDLE;
    }
    std::lock_guard<std::mutex> lock(wrapper->mutex);
    if (out_error == nullptr ||
        !valid_struct_size<RoyErrorInfo>(out_error->struct_size)) {
      set_error(*wrapper, ROY_STATUS_INVALID_ARGUMENT,
                "RoyErrorInfo struct_size is invalid");
      return ROY_STATUS_INVALID_ARGUMENT;
    }

    out_error->struct_size = static_cast<std::uint32_t>(sizeof(RoyErrorInfo));
    out_error->code = static_cast<std::uint32_t>(wrapper->last_code);
    copy_to_c_string(out_error->message, ROY_ENGINE_MAX_ERROR_LENGTH,
                     wrapper->last_error);
    return ROY_STATUS_OK;
  } catch (...) {
    return ROY_STATUS_RUNTIME_FAILURE;
  }
}

ROY_ENGINE_API RoyStatus roy_engine_register_model_manifest(
    RoyEngineHandle handle, const char* manifest_path) {
  try {
    const HandlePtr wrapper = find_handle(handle);
    if (!wrapper || wrapper->magic != kHandleMagic) {
      return ROY_STATUS_INVALID_HANDLE;
    }
    std::lock_guard<std::mutex> lock(wrapper->mutex);
    if (wrapper->engine == nullptr || !wrapper->engine->is_initialized()) {
      return map_status(wrapper, roy::engine::Status::NotInitialized,
                        "engine is not initialized");
    }
    if (manifest_path == nullptr || manifest_path[0] == '\0') {
      return map_status(wrapper, roy::engine::Status::InvalidArgument,
                        "manifest_path is null or empty");
    }

    std::string detail;
    const roy::engine::Status status =
        wrapper->engine->register_model_manifest(manifest_path, detail);
    return map_status(wrapper, status, detail);
  } catch (...) {
    return ROY_STATUS_RUNTIME_FAILURE;
  }
}

ROY_ENGINE_API RoyStatus roy_engine_get_backend_count(RoyEngineHandle handle,
                                                      std::uint32_t* out_count) {
  try {
    const HandlePtr wrapper = find_handle(handle);
    if (!wrapper || wrapper->magic != kHandleMagic) {
      return ROY_STATUS_INVALID_HANDLE;
    }
    std::lock_guard<std::mutex> lock(wrapper->mutex);
    if (out_count == nullptr) {
      return map_status(wrapper, roy::engine::Status::InvalidArgument,
                        "out_count is null");
    }
    if (wrapper->engine == nullptr || !wrapper->engine->is_initialized()) {
      return map_status(wrapper, roy::engine::Status::NotInitialized,
                        "engine is not initialized");
    }

    *out_count = static_cast<std::uint32_t>(wrapper->engine->backends().size());
    set_error(*wrapper, ROY_STATUS_OK, {});
    return ROY_STATUS_OK;
  } catch (...) {
    return ROY_STATUS_RUNTIME_FAILURE;
  }
}

ROY_ENGINE_API RoyStatus roy_engine_get_backend_info(RoyEngineHandle handle,
                                                     std::uint32_t index,
                                                     RoyBackendInfo* out_info) {
  try {
    const HandlePtr wrapper = find_handle(handle);
    if (!wrapper || wrapper->magic != kHandleMagic) {
      return ROY_STATUS_INVALID_HANDLE;
    }
    std::lock_guard<std::mutex> lock(wrapper->mutex);
    if (out_info == nullptr ||
        !valid_struct_size<RoyBackendInfo>(out_info->struct_size)) {
      return map_status(wrapper, roy::engine::Status::InvalidArgument,
                        "RoyBackendInfo struct_size is invalid");
    }
    if (wrapper->engine == nullptr || !wrapper->engine->is_initialized()) {
      return map_status(wrapper, roy::engine::Status::NotInitialized,
                        "engine is not initialized");
    }

    const auto backends = wrapper->engine->backends().list();
    if (index >= backends.size()) {
      return map_status(wrapper, roy::engine::Status::NotFound,
                        "backend index is out of range");
    }

    const roy::engine::BackendCapabilities& capabilities = backends[index];
    out_info->struct_size = static_cast<std::uint32_t>(sizeof(RoyBackendInfo));
    out_info->kind = roy::engine::backend_kind_to_public(capabilities.kind);
    copy_to_c_string(out_info->id, ROY_ENGINE_MAX_ID_LENGTH, capabilities.id);
    out_info->available = capabilities.available ? 1U : 0U;
    out_info->max_faces = capabilities.max_faces;
    out_info->requires_consent = capabilities.requires_consent ? 1U : 0U;
    set_error(*wrapper, ROY_STATUS_OK, {});
    return ROY_STATUS_OK;
  } catch (...) {
    return ROY_STATUS_RUNTIME_FAILURE;
  }
}

ROY_ENGINE_API RoyStatus roy_engine_process(
    RoyEngineHandle handle,
    const RoyProcessingRequest* request,
    const std::uint8_t* input_bytes,
    std::uint8_t* output_bytes,
    std::uint32_t output_capacity,
    RoyFrameResult* out_result) {
  try {
    const HandlePtr wrapper = find_handle(handle);
    if (!wrapper || wrapper->magic != kHandleMagic) {
      return ROY_STATUS_INVALID_HANDLE;
    }
    std::lock_guard<std::mutex> lock(wrapper->mutex);

    if (request == nullptr || input_bytes == nullptr || output_bytes == nullptr ||
        out_result == nullptr ||
        !valid_struct_size<RoyProcessingRequest>(request->struct_size) ||
        !valid_struct_size<RoyFrameDescription>(request->frame.struct_size) ||
        !valid_struct_size<RoyFrameResult>(out_result->struct_size) ||
        !valid_struct_size<RoyEngineMetrics>(out_result->metrics.struct_size)) {
      return map_status(wrapper, roy::engine::Status::InvalidArgument,
                        "processing request or buffer argument is invalid");
    }
    if (wrapper->engine == nullptr || !wrapper->engine->is_initialized()) {
      return map_status(wrapper, roy::engine::Status::NotInitialized,
                        "engine is not initialized");
    }

    const std::uint64_t required_input = roy::engine::required_frame_bytes(
        request->frame.width, request->frame.height,
        request->frame.stride_bytes,
        roy::engine::pixel_format_from_public(request->frame.pixel_format));
    const std::size_t input_size =
        required_input > static_cast<std::uint64_t>(
                             std::numeric_limits<std::size_t>::max())
            ? 0U
            : static_cast<std::size_t>(required_input);

    roy::engine::EngineFrameRequest engine_request;
    engine_request.frame = roy::engine::frame_view_from_public(
        request->frame, input_bytes, input_size);
    engine_request.model_id =
        bounded_string(request->model_id, ROY_ENGINE_MAX_ID_LENGTH);
    engine_request.backend_id =
        bounded_string(request->backend_id, ROY_ENGINE_MAX_ID_LENGTH);
    engine_request.flags = request->flags;

    std::string detail;
    roy::engine::EngineFrameResult engine_result;
    const roy::engine::Status status = wrapper->engine->process(
        engine_request, output_bytes, output_capacity, engine_result, detail);
    if (status != roy::engine::Status::Ok) {
      return map_status(wrapper, status, detail);
    }

    fill_result(engine_result, *out_result);
    set_error(*wrapper, ROY_STATUS_OK, {});
    return ROY_STATUS_OK;
  } catch (...) {
    return ROY_STATUS_RUNTIME_FAILURE;
  }
}

ROY_ENGINE_API RoyStatus roy_engine_get_metrics(RoyEngineHandle handle,
                                                RoyEngineMetrics* out_metrics) {
  try {
    const HandlePtr wrapper = find_handle(handle);
    if (!wrapper || wrapper->magic != kHandleMagic) {
      return ROY_STATUS_INVALID_HANDLE;
    }
    std::lock_guard<std::mutex> lock(wrapper->mutex);
    if (out_metrics == nullptr ||
        !valid_struct_size<RoyEngineMetrics>(out_metrics->struct_size)) {
      return map_status(wrapper, roy::engine::Status::InvalidArgument,
                        "RoyEngineMetrics struct_size is invalid");
    }
    if (wrapper->engine == nullptr || !wrapper->engine->is_initialized()) {
      return map_status(wrapper, roy::engine::Status::NotInitialized,
                        "engine is not initialized");
    }

    fill_metrics(wrapper->engine->metrics_snapshot(), *out_metrics);
    set_error(*wrapper, ROY_STATUS_OK, {});
    return ROY_STATUS_OK;
  } catch (...) {
    return ROY_STATUS_RUNTIME_FAILURE;
  }
}

}  // extern "C"
