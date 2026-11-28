#include "processing_backend.hpp"

#include "hardware.hpp"

#include <cstring>
#include <utility>

namespace roy::engine {

Status BackendRegistry::register_backend(
    std::unique_ptr<ProcessingBackend> backend, std::string& detail) {
  detail.clear();
  if (!backend) {
    detail = "backend pointer is null";
    return Status::InvalidArgument;
  }

  const std::string& id = backend->capabilities().id;
  if (id.empty()) {
    detail = "backend id is empty";
    return Status::InvalidArgument;
  }
  if (select(id) != nullptr) {
    detail = "a backend with this id is already registered";
    return Status::InvalidArgument;
  }

  backends_.push_back(std::move(backend));
  return Status::Ok;
}

ProcessingBackend* BackendRegistry::select(std::string_view id) noexcept {
  for (const auto& backend : backends_) {
    if (backend->capabilities().id == id) {
      return backend.get();
    }
  }
  return nullptr;
}

const ProcessingBackend* BackendRegistry::select(std::string_view id) const noexcept {
  for (const auto& backend : backends_) {
    if (backend->capabilities().id == id) {
      return backend.get();
    }
  }
  return nullptr;
}

std::vector<BackendCapabilities> BackendRegistry::list() const {
  std::vector<BackendCapabilities> result;
  result.reserve(backends_.size());
  for (const auto& backend : backends_) {
    result.push_back(backend->capabilities());
  }
  return result;
}

std::size_t BackendRegistry::size() const noexcept {
  return backends_.size();
}

PassthroughCpuBackend::PassthroughCpuBackend(std::uint32_t max_faces) {
  capabilities_.id = "local-cpu";
  capabilities_.kind = BackendKind::LocalCpu;
  capabilities_.available = true;
  capabilities_.max_faces = max_faces;
  capabilities_.requires_consent = false;
  capabilities_.description =
      "Structural passthrough/test double; copies frames and is not AI inference.";
}

const BackendCapabilities& PassthroughCpuBackend::capabilities() const noexcept {
  return capabilities_;
}

Status PassthroughCpuBackend::prepare(const ModelManifest* model,
                                      const HardwareCapabilities& hardware,
                                      std::string& detail) {
  detail.clear();
  if (model != nullptr && model->approval_status != ApprovalStatus::Approved) {
    detail = "model manifest is not approved for processing";
    return Status::ModelNotApproved;
  }
  if (!supports_provider(hardware, ExecutionProvider::Cpu)) {
    detail = "CPU execution provider is unavailable";
    return Status::Unsupported;
  }
  return Status::Ok;
}

Status PassthroughCpuBackend::process(ProcessingContext& context,
                                      std::string& detail) {
  detail.clear();
  context.bytes_written = 0U;
  context.faces.clear();

  const Status normalized_status = validate_frame(context.normalized, detail);
  if (normalized_status != Status::Ok) {
    return normalized_status;
  }

  const Status output_status = validate_frame(context.output, detail);
  if (output_status != Status::Ok) {
    return output_status;
  }

  if (context.normalized.format != context.output.format) {
    detail = "normalized and output pixel formats differ";
    return Status::Unsupported;
  }

  const std::uint32_t bytes_per_row =
      bytes_per_pixel(context.output.format) * context.output.width;
  for (std::uint32_t row = 0U; row < context.output.height; ++row) {
    const std::size_t source_offset =
        static_cast<std::size_t>(row) * context.normalized.stride_bytes;
    const std::size_t destination_offset =
        static_cast<std::size_t>(row) * context.output.stride_bytes;
    std::memcpy(context.output.data + destination_offset,
                context.normalized.data + source_offset,
                bytes_per_row);
  }

  context.bytes_written = required_frame_bytes(
      context.output.width, context.output.height,
      context.output.stride_bytes, context.output.format);
  // Metadata hint only: no detector or tracker ran.
  context.output.face_count = context.input.face_count;
  return Status::Ok;
}

BackendKind backend_kind_from_public(std::uint32_t value) noexcept {
  switch (value) {
    case ROY_BACKEND_KIND_LOCAL_GPU: return BackendKind::LocalGpu;
    case ROY_BACKEND_KIND_CLOUD: return BackendKind::Cloud;
    case ROY_BACKEND_KIND_TEST_DOUBLE: return BackendKind::TestDouble;
    case ROY_BACKEND_KIND_LOCAL_CPU:
    default: return BackendKind::LocalCpu;
  }
}

std::uint32_t backend_kind_to_public(BackendKind kind) noexcept {
  switch (kind) {
    case BackendKind::LocalGpu: return ROY_BACKEND_KIND_LOCAL_GPU;
    case BackendKind::Cloud: return ROY_BACKEND_KIND_CLOUD;
    case BackendKind::TestDouble: return ROY_BACKEND_KIND_TEST_DOUBLE;
    case BackendKind::LocalCpu:
      return ROY_BACKEND_KIND_LOCAL_CPU;
  }
  return ROY_BACKEND_KIND_LOCAL_CPU;
}

const char* backend_kind_name(BackendKind kind) noexcept {
  switch (kind) {
    case BackendKind::LocalCpu: return "local-cpu";
    case BackendKind::LocalGpu: return "local-gpu";
    case BackendKind::Cloud: return "cloud";
    case BackendKind::TestDouble: return "test-double";
  }
  return "unknown";
}

}  // namespace roy::engine
