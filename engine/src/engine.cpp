#include "engine.hpp"

#include <algorithm>
#include <chrono>
#include <memory>
#include <utility>

namespace roy::engine {

Engine::Engine(const EngineConfig& config) : config_(config) {}

Status Engine::initialize(std::string& detail) {
  detail.clear();
  std::lock_guard<std::mutex> lock(mutex_);

  if (initialized_) {
    detail = "engine is already initialized";
    return Status::AlreadyInitialized;
  }

  const Status config_status = validate_engine_config(config_, detail);
  if (config_status != Status::Ok) {
    return config_status;
  }

  hardware_ = detect_hardware();
  if (!supports_provider(hardware_, ExecutionProvider::Cpu)) {
    detail = "CPU execution provider is unavailable";
    return Status::Unsupported;
  }

  if (backends_.size() == 0U) {
    const Status backend_status = backends_.register_backend(
        std::make_unique<PassthroughCpuBackend>(config_.max_faces), detail);
    if (backend_status != Status::Ok) {
      return backend_status;
    }
  }

  active_backend_id_ = "local-cpu";
  const char* preferred_id = nullptr;
  switch (config_.preferred_backend_kind) {
    case ROY_BACKEND_KIND_LOCAL_CPU:
      preferred_id = "local-cpu";
      break;
    case ROY_BACKEND_KIND_LOCAL_GPU:
      preferred_id = "local-gpu";
      break;
    case ROY_BACKEND_KIND_CLOUD:
      preferred_id = "cloud";
      break;
    default:
      break;
  }

  if (preferred_id != nullptr && backends_.select(preferred_id) == nullptr) {
    hardware_.notes += " Requested backend '";
    hardware_.notes += preferred_id;
    hardware_.notes += "' is not registered; using local-cpu.";
  }

  pipeline_ = std::make_unique<FramePipeline>(backends_, monitor_);
  initialized_ = true;
  return Status::Ok;
}

void Engine::shutdown() noexcept {
  std::lock_guard<std::mutex> lock(mutex_);
  if (!initialized_) {
    return;
  }
  pipeline_.reset();
  active_backend_id_.clear();
  initialized_ = false;
}

bool Engine::is_initialized() const noexcept {
  std::lock_guard<std::mutex> lock(mutex_);
  return initialized_;
}

Status Engine::register_model_manifest(const std::filesystem::path& path,
                                       std::string& detail) {
  detail.clear();
  std::lock_guard<std::mutex> lock(mutex_);
  if (!initialized_) {
    detail = "engine is not initialized";
    return Status::NotInitialized;
  }
  return models_.register_from_file(path, detail);
}

Status Engine::process(const EngineFrameRequest& request,
                       std::uint8_t* output_bytes,
                       std::uint32_t output_capacity,
                       EngineFrameResult& result,
                       std::string& detail) {
  detail.clear();
  std::lock_guard<std::mutex> lock(mutex_);
  if (!initialized_) {
    detail = "engine is not initialized";
    return Status::NotInitialized;
  }

  monitor_.note_frame_submitted();
  const auto started = std::chrono::steady_clock::now();

  auto fail = [this, &detail](Status status, std::string message) {
    monitor_.note_error();
    monitor_.note_frame_dropped();
    detail = std::move(message);
    return status;
  };

  if (output_bytes == nullptr || output_capacity == 0U) {
    return fail(Status::InvalidArgument, "output buffer is null or empty");
  }

  std::string frame_detail;
  const Status frame_status = validate_frame(request.frame, frame_detail);
  if (frame_status != Status::Ok) {
    return fail(frame_status, frame_detail);
  }

  const std::uint64_t required_output = required_frame_bytes(
      request.frame.width, request.frame.height,
      request.frame.stride_bytes, request.frame.format);
  if (required_output == 0U || output_capacity < required_output) {
    return fail(Status::CapacityExceeded,
                "output capacity is smaller than the frame requires");
  }

  const bool test_double =
      (request.flags & ROY_ENGINE_FLAG_TEST_DOUBLE) != 0U;
  const ModelManifest* model = nullptr;

  if (!request.model_id.empty()) {
    model = models_.find(request.model_id);
    if (model == nullptr) {
      return fail(Status::NotFound, "model_id is not registered");
    }
    const bool approved = model->approval_status == ApprovalStatus::Approved;
    const bool allowed_test_double =
        test_double && model->approval_status == ApprovalStatus::TestDouble;
    if (!approved && !allowed_test_double) {
      return fail(Status::ModelNotApproved,
                  "model manifest is not approved for processing");
    }

    if (std::find(model->providers.begin(), model->providers.end(),
                  std::string("cpu")) == model->providers.end()) {
      return fail(Status::Unsupported,
                  "model manifest does not declare a cpu provider");
    }
    if (hardware_.total_memory_bytes != 0U &&
        hardware_.total_memory_bytes < model->min_memory_bytes) {
      return fail(Status::Unsupported,
                  "hardware does not meet the model memory requirement");
    }
    if (hardware_.logical_cores != 0U &&
        hardware_.logical_cores < model->min_logical_cores) {
      return fail(Status::Unsupported,
                  "hardware does not meet the model core requirement");
    }
  } else if (!test_double) {
    return fail(Status::ModelNotApproved,
                "no approved model selected; structural passthrough requires "
                "ROY_ENGINE_FLAG_TEST_DOUBLE");
  }

  const std::string backend_id = request.backend_id.empty()
                                     ? active_backend_id_
                                     : request.backend_id;
  ProcessingBackend* backend = backends_.select(backend_id);
  if (backend == nullptr) {
    return fail(Status::NotFound, "requested backend is not registered");
  }

  PipelineContext context;
  context.config = config_;
  context.hardware = hardware_;
  context.monitor = &monitor_;
  context.test_double = test_double;
  context.processing.input = request.frame;
  context.processing.output = request.frame;
  context.processing.output.data = output_bytes;
  context.processing.output.data_size = static_cast<std::size_t>(output_capacity);
  context.processing.output.face_count = request.frame.face_count;
  context.processing.model = model;
  context.processing.hardware = &context.hardware;
  context.processing.backend = backend;
  context.processing.backend_id = backend_id;
  context.processing.target_width = config_.target_width;
  context.processing.target_height = config_.target_height;
  context.processing.flags = request.flags;

  std::string pipeline_detail;
  const Status pipeline_status = pipeline_->process(context, pipeline_detail);
  if (pipeline_status != Status::Ok) {
    return fail(pipeline_status, pipeline_detail);
  }

  const auto elapsed = std::chrono::steady_clock::now() - started;
  const double latency_ms =
      std::chrono::duration<double, std::milli>(elapsed).count();
  monitor_.note_frame_completed(latency_ms);

  result.frame = context.processing.output;
  result.frame.data_size =
      static_cast<std::size_t>(context.processing.bytes_written);
  result.bytes_written = context.processing.bytes_written;
  result.metrics = monitor_.snapshot();
  return Status::Ok;
}

BackendRegistry& Engine::backends() noexcept {
  return backends_;
}

const ModelRegistry& Engine::models() const noexcept {
  return models_;
}

HardwareCapabilities Engine::hardware() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return hardware_;
}

MetricsSnapshot Engine::metrics_snapshot() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return monitor_.snapshot();
}

PerformanceMonitor& Engine::monitor() noexcept {
  return monitor_;
}

const EngineConfig& Engine::config() const noexcept {
  return config_;
}

}  // namespace roy::engine
