#ifndef ROY_ENGINE_HARDWARE_HPP
#define ROY_ENGINE_HARDWARE_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace roy::engine {

enum class ExecutionProvider : std::uint32_t {
  Cpu = 1,
  Gpu = 2,
  Cloud = 3
};

struct GpuCapability {
  std::string name;
  std::string vendor;
  std::string driver_version;
  std::string detection_source;
};

struct HardwareCapabilities {
  std::string cpu_architecture{"unknown"};
  std::string cpu_model{"unknown"};
  std::uint32_t logical_cores{0};
  std::uint64_t total_memory_bytes{0};
  std::uint64_t available_memory_bytes{0};
  std::vector<std::string> cpu_features;
  std::vector<ExecutionProvider> providers{ExecutionProvider::Cpu};
  std::vector<GpuCapability> gpus;
  std::string notes;
};

HardwareCapabilities detect_hardware();
bool supports_provider(const HardwareCapabilities& capabilities,
                       ExecutionProvider provider) noexcept;
const char* provider_name(ExecutionProvider provider) noexcept;

}  // namespace roy::engine

#endif  // ROY_ENGINE_HARDWARE_HPP
