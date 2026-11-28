#include "test_support.hpp"

#include "metrics.hpp"
#include "pipeline.hpp"
#include "processing_backend.hpp"
#include "quality.hpp"

#include <array>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace {

roy::engine::PipelineContext make_context(std::vector<std::uint8_t>& input,
                                          std::vector<std::uint8_t>& output,
                                          roy::engine::PerformanceMonitor& monitor) {
  roy::engine::PipelineContext context;
  context.config.target_width = 0U;
  context.config.target_height = 0U;
  context.config.target_fps = 30U;
  context.config.max_faces = 4U;
  context.config.preferred_backend_kind = ROY_BACKEND_KIND_LOCAL_CPU;
  context.hardware = roy::engine::detect_hardware();
  context.monitor = &monitor;
  context.test_double = true;

  roy::engine::FrameView frame{};
  frame.width = 2U;
  frame.height = 2U;
  frame.stride_bytes = 8U;
  frame.format = roy::engine::PixelFormat::Rgba8;
  frame.timestamp_ns = 5U;
  frame.frame_id = 11U;
  frame.face_count = 2U;
  frame.data = input.data();
  frame.data_size = input.size();

  context.processing.input = frame;
  context.processing.output = frame;
  context.processing.output.data = output.data();
  context.processing.output.data_size = output.size();
  context.processing.backend_id = "local-cpu";
  context.processing.flags = ROY_ENGINE_FLAG_TEST_DOUBLE;
  return context;
}

}  // namespace

ROY_TEST(pipeline_runs_nine_stages_and_records_metrics) {
  std::vector<std::uint8_t> input(16U, 0U);
  std::vector<std::uint8_t> output(16U, 0U);
  for (std::size_t index = 0U; index < input.size(); ++index) {
    input[index] = static_cast<std::uint8_t>(index + 4U);
  }

  roy::engine::BackendRegistry registry;
  roy::engine::PerformanceMonitor monitor;
  std::string detail;
  ROY_REQUIRE_EQ(registry.register_backend(
                     std::make_unique<roy::engine::PassthroughCpuBackend>(4U), detail),
                 roy::engine::Status::Ok);

  auto context = make_context(input, output, monitor);
  context.processing.hardware = &context.hardware;
  roy::engine::FramePipeline pipeline(registry, monitor);
  ROY_REQUIRE_EQ(pipeline.process(context, detail), roy::engine::Status::Ok);
  ROY_REQUIRE_EQ(context.processing.bytes_written, 16U);
  ROY_REQUIRE(std::memcmp(input.data(), output.data(), output.size()) == 0);

  const auto names = roy::engine::FramePipeline::stage_names();
  ROY_REQUIRE_EQ(names.size(), 9U);
  ROY_REQUIRE(std::string(names[0]) == "input_validation");
  ROY_REQUIRE(std::string(names[5]) == "model_inference");
  ROY_REQUIRE(std::string(names[8]) == "output_generation");

  const auto metrics = monitor.snapshot();
  for (std::size_t index = 0U; index < roy::engine::kStageCount; ++index) {
    ROY_REQUIRE_EQ(metrics.stages[index].samples, 1U);
  }
  ROY_REQUIRE(metrics.stages[0].last_ms >= 0.0);
}

ROY_TEST(pipeline_rejects_excess_faces_and_unimplemented_resize) {
  std::vector<std::uint8_t> input(16U, 1U);
  std::vector<std::uint8_t> output(16U, 0U);
  roy::engine::BackendRegistry registry;
  roy::engine::PerformanceMonitor monitor;
  std::string detail;
  ROY_REQUIRE_EQ(registry.register_backend(
                     std::make_unique<roy::engine::PassthroughCpuBackend>(4U), detail),
                 roy::engine::Status::Ok);

  auto context = make_context(input, output, monitor);
  context.processing.hardware = &context.hardware;
  roy::engine::FramePipeline pipeline(registry, monitor);
  context.processing.input.face_count = 5U;
  ROY_REQUIRE_EQ(pipeline.process(context, detail),
                 roy::engine::Status::InvalidArgument);

  context = make_context(input, output, monitor);
  context.processing.hardware = &context.hardware;
  context.processing.target_width = 4U;
  context.processing.target_height = 2U;
  ROY_REQUIRE_EQ(pipeline.process(context, detail), roy::engine::Status::Unsupported);
  ROY_REQUIRE(detail.find("resizing is not implemented") != std::string::npos);
}

ROY_TEST(adaptive_quality_helper_downshifts_on_low_measured_fps) {
  roy::engine::MetricsSnapshot metrics;
  metrics.frames_completed = 30U;
  metrics.average_fps = 10.0;
  metrics.average_latency_ms = 100.0;

  roy::engine::EngineConfig config;
  config.target_fps = 30U;
  config.max_faces = 4U;

  const roy::engine::HardwareCapabilities hardware =
      roy::engine::detect_hardware();
  roy::engine::QualitySettings current;
  current.level = roy::engine::QualityLevel::High;
  current.target_fps = 30U;

  const roy::engine::QualityDecision decision =
      roy::engine::evaluate_quality(metrics, config, hardware, current);
  ROY_REQUIRE_EQ(decision.change, true);
  ROY_REQUIRE_EQ(decision.settings.level, roy::engine::QualityLevel::Medium);
  ROY_REQUIRE(decision.reason.find("advisory") == std::string::npos ||
              decision.reason.find("not implemented") != std::string::npos);

  roy::engine::MetricsSnapshot insufficient;
  insufficient.frames_completed = 2U;
  const roy::engine::QualityDecision wait =
      roy::engine::evaluate_quality(insufficient, config, hardware, current);
  ROY_REQUIRE_EQ(wait.change, false);
}
