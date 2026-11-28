#ifndef ROY_ENGINE_METRICS_HPP
#define ROY_ENGINE_METRICS_HPP

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <mutex>

namespace roy::engine {

enum class StageId : std::size_t {
  InputValidation = 0,
  FrameNormalization = 1,
  FaceDetection = 2,
  FaceTracking = 3,
  FaceAlignment = 4,
  ModelInference = 5,
  FaceCompositing = 6,
  TemporalStabilization = 7,
  OutputGeneration = 8
};

inline constexpr std::size_t kStageCount = 9;

const char* stage_name(StageId stage) noexcept;

struct StageStats {
  std::uint64_t samples{0};
  double total_ms{0.0};
  double last_ms{0.0};
  double max_ms{0.0};
};

struct MetricsSnapshot {
  std::uint64_t frames_submitted{0};
  std::uint64_t frames_completed{0};
  std::uint64_t frames_dropped{0};
  std::uint64_t errors{0};
  double average_fps{0.0};
  double average_latency_ms{0.0};
  double total_latency_ms{0.0};
  std::uint64_t peak_rss_bytes{0};
  std::array<StageStats, kStageCount> stages{};
};

class PerformanceMonitor {
 public:
  void note_frame_submitted() noexcept;
  void note_frame_completed(double latency_ms) noexcept;
  void note_frame_dropped() noexcept;
  void note_error() noexcept;
  void note_stage(StageId stage, double duration_ms) noexcept;
  MetricsSnapshot snapshot() const;
  void reset() noexcept;

 private:
  mutable std::mutex mutex_;
  MetricsSnapshot snapshot_;
  std::chrono::steady_clock::time_point first_completion_{};
  std::chrono::steady_clock::time_point last_completion_{};
};

class ScopedStageTimer {
 public:
  ScopedStageTimer(PerformanceMonitor& monitor, StageId stage) noexcept
      : monitor_(monitor),
        stage_(stage),
        start_(std::chrono::steady_clock::now()) {}

  ~ScopedStageTimer() {
    const auto elapsed = std::chrono::steady_clock::now() - start_;
    const double ms =
        std::chrono::duration<double, std::milli>(elapsed).count();
    monitor_.note_stage(stage_, ms);
  }

  ScopedStageTimer(const ScopedStageTimer&) = delete;
  ScopedStageTimer& operator=(const ScopedStageTimer&) = delete;

 private:
  PerformanceMonitor& monitor_;
  StageId stage_;
  std::chrono::steady_clock::time_point start_;
};

std::uint64_t current_process_rss_bytes() noexcept;
std::uint64_t current_process_peak_rss_bytes() noexcept;

}  // namespace roy::engine

#endif  // ROY_ENGINE_METRICS_HPP
