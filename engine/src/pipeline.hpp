#ifndef ROY_ENGINE_PIPELINE_HPP
#define ROY_ENGINE_PIPELINE_HPP

#include "config.hpp"
#include "error.hpp"
#include "hardware.hpp"
#include "metrics.hpp"
#include "processing_backend.hpp"

#include <array>
#include <cstddef>
#include <memory>
#include <string>

namespace roy::engine {

class PipelineStage;

struct PipelineContext {
  ProcessingContext processing;
  EngineConfig config;
  HardwareCapabilities hardware;
  PerformanceMonitor* monitor{nullptr};
  bool test_double{false};
};

class FramePipeline {
 public:
  FramePipeline(BackendRegistry& registry, PerformanceMonitor& monitor);
  ~FramePipeline();

  FramePipeline(const FramePipeline&) = delete;
  FramePipeline& operator=(const FramePipeline&) = delete;

  Status process(PipelineContext& context, std::string& detail);

  static std::array<const char*, kStageCount> stage_names() noexcept;

 private:
  BackendRegistry& registry_;
  PerformanceMonitor& monitor_;
  std::vector<std::unique_ptr<PipelineStage>> stages_;
};

}  // namespace roy::engine

#endif  // ROY_ENGINE_PIPELINE_HPP
