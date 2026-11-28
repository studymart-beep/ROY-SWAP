#include "pipeline.hpp"

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace roy::engine {

class PipelineStage {
 public:
  PipelineStage() = default;
  virtual ~PipelineStage() = default;
  PipelineStage(const PipelineStage&) = delete;
  PipelineStage& operator=(const PipelineStage&) = delete;

  virtual StageId id() const noexcept = 0;
  virtual Status execute(PipelineContext& context, std::string& detail) = 0;
};

namespace {

class InputValidationStage final : public PipelineStage {
 public:
  StageId id() const noexcept override { return StageId::InputValidation; }

  Status execute(PipelineContext& context, std::string& detail) override {
    const Status status = validate_frame(context.processing.input, detail);
    if (status != Status::Ok) {
      return status;
    }
    if (context.processing.input.face_count > context.config.max_faces) {
      detail = "frame face_count exceeds configured max_faces";
      return Status::InvalidArgument;
    }
    return Status::Ok;
  }
};

class FrameNormalizationStage final : public PipelineStage {
 public:
  StageId id() const noexcept override { return StageId::FrameNormalization; }

  Status execute(PipelineContext& context, std::string& detail) override {
    const bool has_target = context.processing.target_width != 0U ||
                            context.processing.target_height != 0U;
    if (has_target &&
        (context.processing.input.width != context.processing.target_width ||
         context.processing.input.height != context.processing.target_height)) {
      detail = "frame resizing is not implemented in this foundation";
      return Status::Unsupported;
    }

    context.processing.normalized = context.processing.input;
    detail.clear();
    return Status::Ok;
  }
};

// Explicit structural test double. This stage intentionally performs no AI
// work; it exists so the stage boundary can be tested independently.
class StructuralPassthroughStage final : public PipelineStage {
 public:
  explicit StructuralPassthroughStage(StageId stage) noexcept : stage_(stage) {}

  StageId id() const noexcept override { return stage_; }

  Status execute(PipelineContext& context, std::string& detail) override {
    if (stage_ == StageId::FaceDetection) {
      context.processing.faces.clear();
    }
    detail.clear();
    return Status::Ok;
  }

 private:
  StageId stage_;
};

class ModelInferenceStage final : public PipelineStage {
 public:
  StageId id() const noexcept override { return StageId::ModelInference; }

  Status execute(PipelineContext& context, std::string& detail) override {
    ProcessingBackend* backend = context.processing.backend;
    if (backend == nullptr) {
      detail = "no processing backend is selected";
      return Status::NotFound;
    }

    const bool test_double =
        (context.processing.flags & ROY_ENGINE_FLAG_TEST_DOUBLE) != 0U;
    const ModelManifest* model_for_backend =
        test_double ? nullptr : context.processing.model;
    const Status prepared =
        backend->prepare(model_for_backend, context.hardware, detail);
    if (prepared != Status::Ok) {
      return prepared;
    }

    return backend->process(context.processing, detail);
  }
};

class OutputGenerationStage final : public PipelineStage {
 public:
  StageId id() const noexcept override { return StageId::OutputGeneration; }

  Status execute(PipelineContext& context, std::string& detail) override {
    const Status status = validate_frame(context.processing.output, detail);
    if (status != Status::Ok) {
      return status;
    }
    if (context.processing.bytes_written == 0U) {
      detail = "backend reported no output bytes";
      return Status::RuntimeFailure;
    }
    if (context.processing.bytes_written > context.processing.output.data_size) {
      detail = "backend reported more bytes than the output capacity";
      return Status::CapacityExceeded;
    }
    return Status::Ok;
  }
};

}  // namespace

FramePipeline::FramePipeline(BackendRegistry& registry,
                             PerformanceMonitor& monitor)
    : registry_(registry), monitor_(monitor) {
  stages_.push_back(std::make_unique<InputValidationStage>());
  stages_.push_back(std::make_unique<FrameNormalizationStage>());
  stages_.push_back(
      std::make_unique<StructuralPassthroughStage>(StageId::FaceDetection));
  stages_.push_back(
      std::make_unique<StructuralPassthroughStage>(StageId::FaceTracking));
  stages_.push_back(
      std::make_unique<StructuralPassthroughStage>(StageId::FaceAlignment));
  stages_.push_back(std::make_unique<ModelInferenceStage>());
  stages_.push_back(
      std::make_unique<StructuralPassthroughStage>(StageId::FaceCompositing));
  stages_.push_back(std::make_unique<StructuralPassthroughStage>(
      StageId::TemporalStabilization));
  stages_.push_back(std::make_unique<OutputGenerationStage>());
}

FramePipeline::~FramePipeline() = default;

Status FramePipeline::process(PipelineContext& context, std::string& detail) {
  detail.clear();

  if (context.processing.backend == nullptr) {
    context.processing.backend = registry_.select(context.processing.backend_id);
    if (context.processing.backend == nullptr) {
      detail = "requested backend is not registered";
      return Status::NotFound;
    }
  }

  for (const auto& stage : stages_) {
    ScopedStageTimer timer(monitor_, stage->id());
    const Status status = stage->execute(context, detail);
    if (status != Status::Ok) {
      return status;
    }
  }

  return Status::Ok;
}

std::array<const char*, kStageCount> FramePipeline::stage_names() noexcept {
  std::array<const char*, kStageCount> names{};
  for (std::size_t index = 0U; index < kStageCount; ++index) {
    names[index] = stage_name(static_cast<StageId>(index));
  }
  return names;
}

}  // namespace roy::engine
