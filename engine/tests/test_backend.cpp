#include "test_support.hpp"

#include "processing_backend.hpp"

#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

class CountingBackend final : public roy::engine::ProcessingBackend {
 public:
  explicit CountingBackend(std::string id) {
    capabilities_.id = std::move(id);
    capabilities_.kind = roy::engine::BackendKind::TestDouble;
    capabilities_.available = true;
    capabilities_.max_faces = 8U;
    capabilities_.requires_consent = true;
    capabilities_.description = "Test double backend; not AI inference.";
  }

  const roy::engine::BackendCapabilities& capabilities() const noexcept override {
    return capabilities_;
  }

  roy::engine::Status prepare(const roy::engine::ModelManifest*,
                              const roy::engine::HardwareCapabilities&,
                              std::string& detail) override {
    detail.clear();
    ++prepare_calls;
    return roy::engine::Status::Ok;
  }

  roy::engine::Status process(roy::engine::ProcessingContext& context,
                              std::string& detail) override {
    detail.clear();
    ++process_calls;
    context.bytes_written = 16U;
    return roy::engine::Status::Ok;
  }

  int prepare_calls{0};
  int process_calls{0};

 private:
  roy::engine::BackendCapabilities capabilities_;
};

}  // namespace

ROY_TEST(backend_registry_registers_selects_and_lists_backends) {
  roy::engine::BackendRegistry registry;
  std::string detail;

  ROY_REQUIRE_EQ(registry.register_backend(
                     std::make_unique<roy::engine::PassthroughCpuBackend>(4U), detail),
                 roy::engine::Status::Ok);
  ROY_REQUIRE_EQ(registry.register_backend(
                     std::make_unique<CountingBackend>("test-custom"), detail),
                 roy::engine::Status::Ok);
  ROY_REQUIRE_EQ(registry.size(), 2U);

  ROY_REQUIRE_EQ(registry.register_backend(
                     std::make_unique<CountingBackend>("test-custom"), detail),
                 roy::engine::Status::InvalidArgument);
  ROY_REQUIRE_EQ(registry.register_backend(nullptr, detail),
                 roy::engine::Status::InvalidArgument);

  ROY_REQUIRE(registry.select("local-cpu") != nullptr);
  ROY_REQUIRE(registry.select("test-custom") != nullptr);
  ROY_REQUIRE(registry.select("missing") == nullptr);

  const auto capabilities = registry.list();
  ROY_REQUIRE_EQ(capabilities.size(), 2U);
  ROY_REQUIRE_EQ(capabilities[0].kind, roy::engine::BackendKind::LocalCpu);
  ROY_REQUIRE_EQ(capabilities[1].kind, roy::engine::BackendKind::TestDouble);
  ROY_REQUIRE_EQ(capabilities[1].requires_consent, true);
  ROY_REQUIRE_EQ(
      roy::engine::backend_kind_to_public(capabilities[1].kind),
      static_cast<std::uint32_t>(ROY_BACKEND_KIND_TEST_DOUBLE));
}

ROY_TEST(cpu_passthrough_backend_copies_synthetic_frame) {
  std::vector<std::uint8_t> input(16U, 0U);
  std::vector<std::uint8_t> output(16U, 0U);
  for (std::size_t index = 0U; index < input.size(); ++index) {
    input[index] = static_cast<std::uint8_t>(index * 3U);
  }

  roy::engine::FrameView frame{};
  frame.width = 2U;
  frame.height = 2U;
  frame.stride_bytes = 8U;
  frame.format = roy::engine::PixelFormat::Rgba8;
  frame.face_count = 2U;
  frame.data = input.data();
  frame.data_size = input.size();

  roy::engine::ProcessingContext context;
  context.input = frame;
  context.normalized = frame;
  context.output = frame;
  context.output.data = output.data();
  context.output.data_size = output.size();

  roy::engine::PassthroughCpuBackend backend(4U);
  const roy::engine::HardwareCapabilities hardware =
      roy::engine::detect_hardware();
  std::string detail;

  ROY_REQUIRE_EQ(backend.prepare(nullptr, hardware, detail),
                 roy::engine::Status::Ok);
  ROY_REQUIRE_EQ(backend.process(context, detail), roy::engine::Status::Ok);
  ROY_REQUIRE_EQ(context.bytes_written, 16U);
  ROY_REQUIRE(context.faces.empty());
  ROY_REQUIRE_EQ(context.output.face_count, 2U);
  ROY_REQUIRE(std::memcmp(input.data(), output.data(), output.size()) == 0);
  ROY_REQUIRE(std::string(backend.capabilities().description).find("not AI inference") !=
              std::string::npos);
}
