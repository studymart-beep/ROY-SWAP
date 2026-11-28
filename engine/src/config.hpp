#ifndef ROY_ENGINE_CONFIG_HPP
#define ROY_ENGINE_CONFIG_HPP

#include "error.hpp"
#include "roy/roy_engine.h"

#include <cstdint>
#include <string>

namespace roy::engine {

struct EngineConfig {
  // Zero means "use the input frame dimensions"; no resizing is implemented.
  std::uint32_t target_width{0};
  std::uint32_t target_height{0};
  std::uint32_t target_fps{30};
  std::uint32_t max_faces{4};
  std::uint32_t preferred_backend_kind{ROY_BACKEND_KIND_LOCAL_CPU};
};

EngineConfig engine_config_from_public(const RoyEngineConfig& config) noexcept;
Status validate_engine_config(const EngineConfig& config, std::string& detail);

}  // namespace roy::engine

#endif  // ROY_ENGINE_CONFIG_HPP
