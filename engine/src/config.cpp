#include "config.hpp"

namespace roy::engine {

EngineConfig engine_config_from_public(const RoyEngineConfig& config) noexcept {
  EngineConfig result;
  result.target_width = config.target_width;
  result.target_height = config.target_height;
  result.target_fps = config.target_fps;
  result.max_faces = config.max_faces;
  result.preferred_backend_kind = config.preferred_backend;
  return result;
}

Status validate_engine_config(const EngineConfig& config, std::string& detail) {
  detail.clear();

  if (config.target_width > 8192U) {
    detail = "target_width exceeds the supported maximum of 8192";
    return Status::InvalidArgument;
  }
  if (config.target_height > 8192U) {
    detail = "target_height exceeds the supported maximum of 8192";
    return Status::InvalidArgument;
  }
  if ((config.target_width == 0U) != (config.target_height == 0U)) {
    detail = "target_width and target_height must both be zero or both be non-zero";
    return Status::InvalidArgument;
  }
  if (config.target_fps == 0U || config.target_fps > 240U) {
    detail = "target_fps must be between 1 and 240";
    return Status::InvalidArgument;
  }
  if (config.max_faces == 0U || config.max_faces > 64U) {
    detail = "max_faces must be between 1 and 64";
    return Status::InvalidArgument;
  }

  switch (config.preferred_backend_kind) {
    case ROY_BACKEND_KIND_LOCAL_CPU:
    case ROY_BACKEND_KIND_LOCAL_GPU:
    case ROY_BACKEND_KIND_CLOUD:
      break;
    default:
      detail = "preferred_backend is not a recognized backend kind";
      return Status::InvalidArgument;
  }

  return Status::Ok;
}

}  // namespace roy::engine
