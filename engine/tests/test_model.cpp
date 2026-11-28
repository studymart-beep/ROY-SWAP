#include "test_support.hpp"

#include "model.hpp"
#include "sha256.hpp"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

namespace {

struct TempDirectory {
  std::filesystem::path path;

  TempDirectory() {
    static std::uint64_t counter = 0U;
    const auto stamp = std::chrono::steady_clock::now()
                           .time_since_epoch()
                           .count();
    path = std::filesystem::temp_directory_path() /
           ("roy_engine_test_" + std::to_string(stamp) + "_" +
            std::to_string(++counter));
    std::filesystem::create_directories(path);
  }

  ~TempDirectory() {
    std::error_code error_code;
    std::filesystem::remove_all(path, error_code);
  }
};

std::string make_manifest(const std::string& sha256,
                          std::uint64_t expected_size,
                          const std::string& approval_status = "test_double") {
  std::ostringstream stream;
  stream << "# Structural test manifest; contains no weights and no AI claim.\n"
         << "model_id = roy.passthrough.test\n"
         << "version = 1.0.0\n"
         << "format = none\n"
         << "approval_status = " << approval_status << "\n"
         << "source_url = internal\n"
         << "license_reference = internal-test-double\n"
         << "license_summary = Synthetic test fixture; not redistributable AI model.\n"
         << "input_name = frame\n"
         << "input_dims = [1, 3, 2, 2]\n"
         << "input_dtype = uint8\n"
         << "output_name = frame\n"
         << "output_dims = [1, 3, 2, 2]\n"
         << "output_dtype = uint8\n"
         << "min_memory_bytes = 1048576\n"
         << "min_logical_cores = 1\n"
         << "providers = [cpu]\n"
         << "hash_algorithm = sha256\n"
         << "sha256 = " << sha256 << "\n"
         << "expected_file_size = " << expected_size << "\n"
         << "notes = Test double only.\n";
  return stream.str();
}

void write_text(const std::filesystem::path& path, const std::string& content) {
  std::ofstream output(path, std::ios::binary);
  output.write(content.data(), static_cast<std::streamsize>(content.size()));
  ROY_REQUIRE(output.good());
}

}  // namespace

ROY_TEST(sha256_matches_known_test_vector) {
  const std::uint8_t abc[] = {'a', 'b', 'c'};
  ROY_REQUIRE_EQ(roy::engine::sha256_hex(std::span<const std::uint8_t>(abc, 3U)),
                 std::string("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
}

ROY_TEST(model_manifest_parsing_and_validation) {
  TempDirectory directory;
  const std::filesystem::path manifest_path = directory.path / "manifest.txt";
  write_text(manifest_path, make_manifest(std::string(64U, '0'), 16U));

  roy::engine::ModelManifest manifest;
  std::string detail;
  ROY_REQUIRE_EQ(roy::engine::parse_manifest_file(manifest_path, manifest, detail),
                 roy::engine::Status::Ok);
  ROY_REQUIRE_EQ(manifest.model_id, std::string("roy.passthrough.test"));
  ROY_REQUIRE_EQ(manifest.approval_status, roy::engine::ApprovalStatus::TestDouble);
  ROY_REQUIRE_EQ(manifest.input_dims[2], 2U);
  ROY_REQUIRE_EQ(manifest.providers.size(), 1U);
  ROY_REQUIRE_EQ(manifest.providers[0], std::string("cpu"));
  ROY_REQUIRE_EQ(roy::engine::validate_manifest(manifest, detail),
                 roy::engine::Status::Ok);

  const std::filesystem::path invalid_path = directory.path / "invalid.txt";
  std::string invalid_contents = make_manifest(std::string(64U, '0'), 16U);
  const std::size_t hash_position = invalid_contents.find("sha256 = ");
  ROY_REQUIRE(hash_position != std::string::npos);
  invalid_contents.erase(hash_position, std::string("sha256 = ").size() + 64U);
  write_text(invalid_path, invalid_contents);
  ROY_REQUIRE_EQ(roy::engine::parse_manifest_file(invalid_path, manifest, detail),
                 roy::engine::Status::InvalidArgument);
}

ROY_TEST(model_registry_and_file_integrity_verification) {
  TempDirectory directory;
  const std::filesystem::path payload_path = directory.path / "payload.bin";
  const std::string payload = "roy-engine-synthetic-integrity-fixture";
  write_text(payload_path, payload);

  std::uint64_t bytes_read = 0U;
  const std::string digest = roy::engine::sha256_file(payload_path, bytes_read);
  ROY_REQUIRE_EQ(bytes_read, static_cast<std::uint64_t>(payload.size()));
  ROY_REQUIRE_EQ(digest.size(), 64U);

  const std::filesystem::path manifest_path = directory.path / "manifest.txt";
  write_text(manifest_path, make_manifest(digest, bytes_read));

  roy::engine::ModelRegistry registry;
  std::string detail;
  ROY_REQUIRE_EQ(registry.register_from_file(manifest_path, detail),
                 roy::engine::Status::Ok);
  const roy::engine::ModelManifest* manifest =
      registry.find("roy.passthrough.test");
  ROY_REQUIRE(manifest != nullptr);
  ROY_REQUIRE_EQ(registry.register_from_file(manifest_path, detail),
                 roy::engine::Status::InvalidArgument);
  ROY_REQUIRE_EQ(roy::engine::verify_model_file(*manifest, payload_path, detail),
                 roy::engine::Status::Ok);

  const std::filesystem::path tampered_path = directory.path / "tampered.bin";
  write_text(tampered_path, payload + "x");
  ROY_REQUIRE_EQ(roy::engine::verify_model_file(*manifest, tampered_path, detail),
                 roy::engine::Status::IntegrityMismatch);

  registry.clear();
  ROY_REQUIRE(registry.find("roy.passthrough.test") == nullptr);
}
