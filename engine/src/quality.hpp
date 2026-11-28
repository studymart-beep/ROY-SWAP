#ifndef ROY_ENGINE_QUALITY_HPP
#define ROY_ENGINE_QUALITY_HPP

#include "config.hpp"
#include "hardware.hpp"
#include "metrics.hpp"

#include <cstdint>
#include <string>

namespace roy::engine {

enum class QualityLevel : std::uint32_t {
  Low = 1,
  Medium = 2,
  High = 3
};

struct QualitySettings {
  QualityLevel level{QualityLevel::Medium};
  std::uint32_t target_width{0};
  std::uint32_t target_height{0};
  std::uint32_t target_fps{30};
};

struct QualityDecision {
  bool change{false};
  QualitySettings settings;
  std::string reason;
};

// Decision helper only: it does not resize frames or change a running
// pipeline. A future host/controller can apply the returned settings.
QualityDecision evaluate_quality(const MetricsSnapshot& metrics,
                                 const EngineConfig& config,
                                 const HardwareCapabilities& hardware,
                                 const QualitySettings& current);

const char* quality_level_name(QualityLevel level) noexcept;

}  // namespace roy::engine

#endif  // ROY_ENGINE_QUALITY_HPP
