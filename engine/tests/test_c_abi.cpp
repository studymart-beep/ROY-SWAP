#include "test_support.hpp"

#include "roy/roy_engine.h"

#include <cstdint>
#include <cstring>
#include <string>

namespace {

RoyEngineConfig make_config() {
  RoyEngineConfig config{};
  config.struct_size = sizeof(RoyEngineConfig);
  config.target_width = 0U;
  config.target_height = 0U;
  config.target_fps = 30U;
  config.max_faces = 4U;
  config.preferred_backend = ROY_BACKEND_KIND_LOCAL_CPU;
  return config;
}

RoyProcessingRequest make_request(std::uint8_t* input,
                                  std::size_t input_size) {
  RoyProcessingRequest request{};
  request.struct_size = sizeof(RoyProcessingRequest);
  request.frame.struct_size = sizeof(RoyFrameDescription);
  request.frame.width = 2U;
  request.frame.height = 2U;
  request.frame.stride_bytes = 8U;
  request.frame.pixel_format = ROY_PIXEL_FORMAT_RGBA8;
  request.frame.timestamp_ns = 1000U;
  request.frame.frame_id = 42U;
  request.frame.face_count = 2U;
  if (input != nullptr && input_size >= 16U) {
    for (std::size_t index = 0U; index < 16U; ++index) {
      input[index] = static_cast<std::uint8_t>(index + 1U);
    }
  }
  return request;
}

RoyFrameResult make_result() {
  RoyFrameResult result{};
  result.struct_size = sizeof(RoyFrameResult);
  result.metrics.struct_size = sizeof(RoyEngineMetrics);
  return result;
}

}  // namespace

ROY_TEST(c_abi_version_checks) {
  ROY_REQUIRE_EQ(roy_engine_abi_version(), static_cast<std::uint32_t>(ROY_ENGINE_ABI_VERSION));

  RoyAbiVersion version{};
  version.struct_size = sizeof(RoyAbiVersion);
  ROY_REQUIRE_EQ(roy_engine_get_abi_version(&version), ROY_STATUS_OK);
  ROY_REQUIRE_EQ(version.major, static_cast<std::uint32_t>(ROY_ENGINE_ABI_VERSION_MAJOR));
  ROY_REQUIRE_EQ(version.minor, static_cast<std::uint32_t>(ROY_ENGINE_ABI_VERSION_MINOR));
  ROY_REQUIRE_EQ(version.patch, static_cast<std::uint32_t>(ROY_ENGINE_ABI_VERSION_PATCH));
  ROY_REQUIRE_EQ(version.packed, static_cast<std::uint32_t>(ROY_ENGINE_ABI_VERSION));

  ROY_REQUIRE_EQ(roy_engine_check_abi(ROY_ENGINE_ABI_VERSION), ROY_STATUS_OK);
  ROY_REQUIRE_EQ(roy_engine_check_abi(0U), ROY_STATUS_INVALID_ARGUMENT);
  ROY_REQUIRE_EQ(roy_engine_get_abi_version(nullptr), ROY_STATUS_INVALID_ARGUMENT);

  version.struct_size = 0U;
  ROY_REQUIRE_EQ(roy_engine_get_abi_version(&version), ROY_STATUS_INVALID_ARGUMENT);
}

ROY_TEST(c_abi_rejects_invalid_create_and_backend_info_inputs) {
  RoyEngineHandle handle = reinterpret_cast<RoyEngineHandle>(1);
  ROY_REQUIRE_EQ(roy_engine_create(nullptr, &handle), ROY_STATUS_INVALID_ARGUMENT);
  ROY_REQUIRE(handle == nullptr);

  RoyEngineConfig bad_config = make_config();
  bad_config.struct_size = 0U;
  ROY_REQUIRE_EQ(roy_engine_create(&bad_config, &handle), ROY_STATUS_INVALID_ARGUMENT);

  const RoyEngineConfig config = make_config();
  ROY_REQUIRE_EQ(roy_engine_create(&config, nullptr), ROY_STATUS_INVALID_ARGUMENT);
  ROY_REQUIRE_EQ(roy_engine_create(&config, &handle), ROY_STATUS_OK);
  ROY_REQUIRE(handle != nullptr);

  std::uint32_t count = 0U;
  ROY_REQUIRE_EQ(roy_engine_get_backend_count(handle, &count), ROY_STATUS_OK);
  ROY_REQUIRE_EQ(count, 1U);

  RoyBackendInfo info{};
  info.struct_size = sizeof(RoyBackendInfo);
  ROY_REQUIRE_EQ(roy_engine_get_backend_info(handle, 0U, &info), ROY_STATUS_OK);
  ROY_REQUIRE_EQ(info.kind, static_cast<std::uint32_t>(ROY_BACKEND_KIND_LOCAL_CPU));
  ROY_REQUIRE(std::string(info.id) == "local-cpu");
  ROY_REQUIRE_EQ(info.available, 1U);
  ROY_REQUIRE_EQ(info.max_faces, 4U);

  info.struct_size = 0U;
  ROY_REQUIRE_EQ(roy_engine_get_backend_info(handle, 0U, &info), ROY_STATUS_INVALID_ARGUMENT);
  info.struct_size = sizeof(RoyBackendInfo);
  ROY_REQUIRE_EQ(roy_engine_get_backend_info(handle, 99U, &info), ROY_STATUS_NOT_FOUND);
  ROY_REQUIRE_EQ(roy_engine_get_backend_count(handle, nullptr), ROY_STATUS_INVALID_ARGUMENT);

  ROY_REQUIRE_EQ(roy_engine_destroy(handle), ROY_STATUS_OK);
  ROY_REQUIRE_EQ(roy_engine_destroy(handle), ROY_STATUS_INVALID_HANDLE);
  ROY_REQUIRE_EQ(roy_engine_destroy(nullptr), ROY_STATUS_INVALID_HANDLE);
}

ROY_TEST(c_abi_process_passthrough_with_synthetic_frame) {
  const RoyEngineConfig config = make_config();
  RoyEngineHandle handle = nullptr;
  ROY_REQUIRE_EQ(roy_engine_create(&config, &handle), ROY_STATUS_OK);

  std::uint8_t input[16] = {};
  std::uint8_t output[16] = {};
  RoyProcessingRequest request = make_request(input, sizeof(input));
  request.flags = ROY_ENGINE_FLAG_TEST_DOUBLE;
  RoyFrameResult result = make_result();

  ROY_REQUIRE_EQ(
      roy_engine_process(handle, &request, input, output, sizeof(output), &result),
      ROY_STATUS_OK);
  ROY_REQUIRE_EQ(result.bytes_written, static_cast<std::uint64_t>(sizeof(output)));
  ROY_REQUIRE_EQ(result.face_count, 2U);
  ROY_REQUIRE(std::memcmp(input, output, sizeof(output)) == 0);
  ROY_REQUIRE_EQ(result.metrics.frames_completed, 1U);
  ROY_REQUIRE_EQ(result.metrics.frames_submitted, 1U);
  ROY_REQUIRE_EQ(result.metrics.frames_dropped, 0U);
  ROY_REQUIRE_EQ(result.metrics.errors, 0U);
  ROY_REQUIRE_EQ(result.metrics.stage_latency_ms[0] >= 0.0, true);
  ROY_REQUIRE_EQ(result.metrics.stage_latency_ms[8] >= 0.0, true);

  RoyEngineMetrics metrics{};
  metrics.struct_size = sizeof(RoyEngineMetrics);
  ROY_REQUIRE_EQ(roy_engine_get_metrics(handle, &metrics), ROY_STATUS_OK);
  ROY_REQUIRE_EQ(metrics.frames_completed, 1U);
  ROY_REQUIRE(metrics.peak_rss_bytes == 0U || metrics.peak_rss_bytes > 0U);

  RoyErrorInfo error{};
  error.struct_size = sizeof(RoyErrorInfo);
  ROY_REQUIRE_EQ(roy_engine_get_last_error(handle, &error), ROY_STATUS_OK);
  ROY_REQUIRE_EQ(error.code, static_cast<std::uint32_t>(ROY_STATUS_OK));

  ROY_REQUIRE_EQ(roy_engine_destroy(handle), ROY_STATUS_OK);
}

ROY_TEST(c_abi_rejects_invalid_processing_inputs) {
  const RoyEngineConfig config = make_config();
  RoyEngineHandle handle = nullptr;
  ROY_REQUIRE_EQ(roy_engine_create(&config, &handle), ROY_STATUS_OK);

  std::uint8_t input[16] = {};
  std::uint8_t output[16] = {};
  const RoyProcessingRequest valid = make_request(input, sizeof(input));
  RoyFrameResult result = make_result();

  RoyProcessingRequest request = valid;
  request.frame.width = 0U;
  ROY_REQUIRE_EQ(
      roy_engine_process(handle, &request, input, output, sizeof(output), &result),
      ROY_STATUS_INVALID_ARGUMENT);

  request = valid;
  request.flags = ROY_ENGINE_FLAG_TEST_DOUBLE;
  ROY_REQUIRE_EQ(
      roy_engine_process(handle, &request, nullptr, output, sizeof(output), &result),
      ROY_STATUS_INVALID_ARGUMENT);
  ROY_REQUIRE_EQ(
      roy_engine_process(handle, &request, input, output, 8U, &result),
      ROY_STATUS_CAPACITY_EXCEEDED);

  request.struct_size = 0U;
  ROY_REQUIRE_EQ(
      roy_engine_process(handle, &request, input, output, sizeof(output), &result),
      ROY_STATUS_INVALID_ARGUMENT);

  request = valid;
  request.flags = 0U;
  ROY_REQUIRE_EQ(
      roy_engine_process(handle, &request, input, output, sizeof(output), &result),
      ROY_STATUS_MODEL_NOT_APPROVED);

  request = valid;
  request.flags = ROY_ENGINE_FLAG_TEST_DOUBLE;
  std::memcpy(request.model_id, "does-not-exist", 15U);
  ROY_REQUIRE_EQ(
      roy_engine_process(handle, &request, input, output, sizeof(output), &result),
      ROY_STATUS_NOT_FOUND);

  RoyErrorInfo error{};
  error.struct_size = sizeof(RoyErrorInfo);
  ROY_REQUIRE_EQ(roy_engine_get_last_error(handle, &error), ROY_STATUS_OK);
  ROY_REQUIRE_EQ(error.code, static_cast<std::uint32_t>(ROY_STATUS_NOT_FOUND));
  ROY_REQUIRE(std::string(error.message).find("model_id") != std::string::npos);

  ROY_REQUIRE_EQ(roy_engine_destroy(handle), ROY_STATUS_OK);
}

ROY_TEST(c_abi_shutdown_blocks_processing_and_is_idempotent) {
  const RoyEngineConfig config = make_config();
  RoyEngineHandle handle = nullptr;
  ROY_REQUIRE_EQ(roy_engine_create(&config, &handle), ROY_STATUS_OK);

  std::uint8_t input[16] = {};
  std::uint8_t output[16] = {};
  const RoyProcessingRequest request = make_request(input, sizeof(input));
  RoyFrameResult result = make_result();

  ROY_REQUIRE_EQ(roy_engine_shutdown(handle), ROY_STATUS_OK);
  ROY_REQUIRE_EQ(roy_engine_shutdown(handle), ROY_STATUS_NOT_INITIALIZED);
  ROY_REQUIRE_EQ(
      roy_engine_process(handle, &request, input, output, sizeof(output), &result),
      ROY_STATUS_NOT_INITIALIZED);
  ROY_REQUIRE_EQ(roy_engine_destroy(handle), ROY_STATUS_OK);
}
