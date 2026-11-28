#include "quality.hpp"

namespace roy::engine {
namespace {

const char* const kStageOrderNote =
    "Quality decisions are advisory; frame resizing is not implemented.";

std::uint32_t default_width(QualityLevel level) noexcept {
  switch (level) {
    case QualityLevel::Low: return 320U;
    case QualityLevel::Medium: return 640U;
    case QualityLevel::High: return 1280U;
  }
  return 640U;
}

std::uint32_t default_height(QualityLevel level) noexcept {
  switch (level) {
    case QualityLevel::Low: return 240U;
    case QualityLevel::Medium: return 480U;
    case QualityLevel::High: return 720U;
  }
  return 480U;
}

}  // namespace

const char* quality_level_name(QualityLevel level) noexcept {
  switch (level) {
    case QualityLevel::Low: return "low";
    case QualityLevel::Medium: return "medium";
    case QualityLevel::High: return "high";
  }
  return "unknown";
}

QualityDecision evaluate_quality(const MetricsSnapshot& metrics,
                                 const EngineConfig& config,
                                 const HardwareCapabilities& hardware,
                                 const QualitySettings& current) {
  QualityDecision decision;
  decision.settings = current;

  std::uint32_t target_fps = config.target_fps;
  if (target_fps == 0U) {
    target_fps = current.target_fps != 0U ? current.target_fps : 30U;
  }
  decision.settings.target_fps = target_fps;

  if (metrics.frames_completed < 10U) {
    decision.reason = "insufficient samples";
    return decision;
  }

  const double target_latency_ms = 1000.0 / static_cast<double>(target_fps);
  const bool too_slow =
      metrics.average_fps < static_cast<double>(target_fps) * 0.75 ||
      metrics.average_latency_ms > target_latency_ms * 1.5;

  if (too_slow && current.level != QualityLevel::Low) {
    decision.change = true;
    decision.settings.level = current.level == QualityLevel::High
                                  ? QualityLevel::Medium
                                  : QualityLevel::Low;
    decision.settings.target_width = config.target_width != 0U
                                         ? config.target_width
                                         : default_width(decision.settings.level);
    decision.settings.target_height = config.target_height != 0U
                                          ? config.target_height
                                          : default_height(decision.settings.level);
    decision.reason = std::string("measured performance below target; ") +
                      kStageOrderNote;
    return decision;
  }

  const bool memory_allows_upshift =
      hardware.total_memory_bytes == 0U ||
      metrics.peak_rss_bytes == 0U ||
      static_cast<double>(metrics.peak_rss_bytes) * 3.0 <
          static_cast<double>(hardware.total_memory_bytes) * 2.0;
  const bool fast_enough =
      metrics.average_fps > static_cast<double>(target_fps) * 1.1 &&
      metrics.average_latency_ms < target_latency_ms * 0.7;

  if (!too_slow && fast_enough && memory_allows_upshift &&
      current.level != QualityLevel::High) {
    decision.change = true;
    decision.settings.level = current.level == QualityLevel::Low
                                  ? QualityLevel::Medium
                                  : QualityLevel::High;
    decision.settings.target_width = config.target_width != 0U
                                         ? config.target_width
                                         : default_width(decision.settings.level);
    decision.settings.target_height = config.target_height != 0U
                                          ? config.target_height
                                          : default_height(decision.settings.level);
    decision.reason = std::string("measured performance above target; ") +
                      kStageOrderNote;
  }

  return decision;
}

}  // namespace roy::engine
