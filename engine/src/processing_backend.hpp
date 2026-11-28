#ifndef ROY_ENGINE_PROCESSING_BACKEND_HPP
#define ROY_ENGINE_PROCESSING_BACKEND_HPP

#include "error.hpp"
#include "frame.hpp"
#include "hardware.hpp"
#include "model.hpp"
#include "roy/roy_engine.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace roy::engine {

class ProcessingBackend;

enum class BackendKind : std::uint32_t {
  LocalCpu = ROY_BACKEND_KIND_LOCAL_CPU,
  LocalGpu = ROY_BACKEND_KIND_LOCAL_GPU,
  Cloud = ROY_BACKEND_KIND_CLOUD,
  TestDouble = ROY_BACKEND_KIND_TEST_DOUBLE
};

struct BackendCapabilities {
  std::string id;
  BackendKind kind{BackendKind::LocalCpu};
  bool available{true};
  std::uint32_t max_faces{1};
  bool requires_consent{false};
  std::string description;
};

struct ProcessingContext {
  FrameView input;
  FrameView normalized;
  FrameView output;
  std::vector<std::uint8_t> scratch;
  std::vector<FaceRecord> faces;
  const ModelManifest* model{nullptr};
  const HardwareCapabilities* hardware{nullptr};
  ProcessingBackend* backend{nullptr};
  std::string backend_id;
  std::uint32_t target_width{0};
  std::uint32_t target_height{0};
  std::uint32_t flags{0};
  std::uint64_t bytes_written{0};
};

class ProcessingBackend {
 public:
  ProcessingBackend() = default;
  virtual ~ProcessingBackend() = default;
  ProcessingBackend(const ProcessingBackend&) = delete;
  ProcessingBackend& operator=(const ProcessingBackend&) = delete;

  virtual const BackendCapabilities& capabilities() const noexcept = 0;
  virtual Status prepare(const ModelManifest* model,
                         const HardwareCapabilities& hardware,
                         std::string& detail) = 0;
  virtual Status process(ProcessingContext& context, std::string& detail) = 0;
};

class BackendRegistry {
 public:
  Status register_backend(std::unique_ptr<ProcessingBackend> backend,
                          std::string& detail);
  ProcessingBackend* select(std::string_view id) noexcept;
  const ProcessingBackend* select(std::string_view id) const noexcept;
  std::vector<BackendCapabilities> list() const;
  std::size_t size() const noexcept;

 private:
  std::vector<std::unique_ptr<ProcessingBackend>> backends_;
};

// Structural CPU backend: copies frames so the pipeline and C ABI can be
// tested end to end. It is explicitly not an AI face-swap implementation.
class PassthroughCpuBackend final : public ProcessingBackend {
 public:
  explicit PassthroughCpuBackend(std::uint32_t max_faces);

  const BackendCapabilities& capabilities() const noexcept override;
  Status prepare(const ModelManifest* model,
                 const HardwareCapabilities& hardware,
                 std::string& detail) override;
  Status process(ProcessingContext& context, std::string& detail) override;

 private:
  BackendCapabilities capabilities_;
};

BackendKind backend_kind_from_public(std::uint32_t value) noexcept;
std::uint32_t backend_kind_to_public(BackendKind kind) noexcept;
const char* backend_kind_name(BackendKind kind) noexcept;

}  // namespace roy::engine

#endif  // ROY_ENGINE_PROCESSING_BACKEND_HPP
