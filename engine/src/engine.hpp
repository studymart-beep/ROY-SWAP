#ifndef ROY_ENGINE_ENGINE_HPP
#define ROY_ENGINE_ENGINE_HPP

#include "config.hpp"
#include "error.hpp"
#include "frame.hpp"
#include "hardware.hpp"
#include "metrics.hpp"
#include "model.hpp"
#include "pipeline.hpp"
#include "roy/roy_engine.h"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>

namespace roy::engine {

struct EngineFrameRequest {
  FrameView frame;
  std::string model_id;
  std::string backend_id;
  std::uint32_t flags{0};
};

struct EngineFrameResult {
  FrameView frame;
  std::uint64_t bytes_written{0};
  MetricsSnapshot metrics;
};

class Engine {
 public:
  explicit Engine(const EngineConfig& config);
  ~Engine() = default;

  Engine(const Engine&) = delete;
  Engine& operator=(const Engine&) = delete;

  Status initialize(std::string& detail);
  void shutdown() noexcept;
  bool is_initialized() const noexcept;

  Status register_model_manifest(const std::filesystem::path& path,
                                 std::string& detail);

  Status process(const EngineFrameRequest& request,
                 std::uint8_t* output_bytes,
                 std::uint32_t output_capacity,
                 EngineFrameResult& result,
                 std::string& detail);

  BackendRegistry& backends() noexcept;
  const ModelRegistry& models() const noexcept;
  HardwareCapabilities hardware() const;
  MetricsSnapshot metrics_snapshot() const;
  PerformanceMonitor& monitor() noexcept;
  const EngineConfig& config() const noexcept;

 private:
  mutable std::mutex mutex_;
  EngineConfig config_;
  HardwareCapabilities hardware_;
  BackendRegistry backends_;
  ModelRegistry models_;
  PerformanceMonitor monitor_;
  std::unique_ptr<FramePipeline> pipeline_;
  std::string active_backend_id_;
  bool initialized_{false};
};

}  // namespace roy::engine

#endif  // ROY_ENGINE_ENGINE_HPP
