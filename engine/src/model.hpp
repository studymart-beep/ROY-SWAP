#ifndef ROY_ENGINE_MODEL_HPP
#define ROY_ENGINE_MODEL_HPP

#include "error.hpp"
#include "sha256.hpp"

#include <array>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace roy::engine {

enum class ApprovalStatus : std::uint32_t {
  Unknown = 0,
  Candidate = 1,
  TestDouble = 2,
  Approved = 3
};

struct ModelManifest {
  std::string model_id;
  std::string version;
  std::string format;
  ApprovalStatus approval_status{ApprovalStatus::Unknown};
  std::string source_url;
  std::string license_reference;
  std::string license_summary;
  std::string input_name;
  std::array<std::uint32_t, 4> input_dims{};
  std::string input_dtype;
  std::string output_name;
  std::array<std::uint32_t, 4> output_dims{};
  std::string output_dtype;
  std::uint64_t min_memory_bytes{0};
  std::uint32_t min_logical_cores{0};
  std::vector<std::string> providers;
  std::string hash_algorithm;
  std::string sha256;
  std::uint64_t expected_file_size{0};
  std::string notes;
};

Status parse_manifest_file(const std::filesystem::path& path,
                           ModelManifest& manifest,
                           std::string& detail);
Status validate_manifest(const ModelManifest& manifest,
                         std::string& detail);
Status verify_model_file(const ModelManifest& manifest,
                         const std::filesystem::path& path,
                         std::string& detail);

class ModelRegistry {
 public:
  Status register_from_file(const std::filesystem::path& path, std::string& detail);
  const ModelManifest* find(std::string_view model_id) const noexcept;
  std::vector<ModelManifest> list() const;
  void clear() noexcept;

 private:
  std::vector<ModelManifest> manifests_;
};

const char* approval_status_name(ApprovalStatus status) noexcept;

}  // namespace roy::engine

#endif  // ROY_ENGINE_MODEL_HPP
