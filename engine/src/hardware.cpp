#include "hardware.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>

#if defined(_WIN32)
  #include <windows.h>
#elif defined(__APPLE__)
  #include <sys/sysctl.h>
#endif

namespace roy::engine {
namespace {

std::string_view trim(std::string_view value) noexcept {
  std::size_t first = 0U;
  std::size_t last = value.size();
  while (first < last &&
         std::isspace(static_cast<unsigned char>(value[first])) != 0) {
    ++first;
  }
  while (last > first &&
         std::isspace(static_cast<unsigned char>(value[last - 1U])) != 0) {
    --last;
  }
  return value.substr(first, last - first);
}

const char* detect_cpu_architecture() noexcept {
#if defined(_M_X64) || defined(__x86_64__)
  return "x86_64";
#elif defined(_M_IX86) || defined(__i386__)
  return "x86";
#elif defined(__aarch64__) || defined(_M_ARM64)
  return "arm64";
#elif defined(__arm__) || defined(_M_ARM)
  return "arm";
#else
  return "unknown";
#endif
}

std::string detect_cpu_model() {
#if defined(__linux__)
  std::ifstream input("/proc/cpuinfo");
  std::string line;
  while (std::getline(input, line)) {
    const std::size_t separator = line.find(':');
    if (separator == std::string::npos) {
      continue;
    }
    const std::string key =
        std::string(trim(std::string_view(line).substr(0U, separator)));
    const std::string value =
        std::string(trim(std::string_view(line).substr(separator + 1U)));
    if ((key == "model name" || key == "Hardware" || key == "Processor") &&
        !value.empty()) {
      return value;
    }
  }
#elif defined(__APPLE__)
  char buffer[256] = {};
  std::size_t length = sizeof(buffer);
  if (sysctlbyname("machdep.cpu.brand_string", buffer, &length, nullptr, 0U) == 0 &&
      length > 1U) {
    return std::string(buffer, length - 1U);
  }
#endif
  return "unknown";
}

void detect_memory(std::uint64_t& total_bytes,
                   std::uint64_t& available_bytes,
                   std::string& source) {
#if defined(__linux__)
  std::ifstream input("/proc/meminfo");
  std::string line;
  std::uint64_t free_kb = 0U;
  while (std::getline(input, line)) {
    const std::size_t separator = line.find(':');
    if (separator == std::string::npos) {
      continue;
    }
    const std::string key =
        std::string(trim(std::string_view(line).substr(0U, separator)));
    std::istringstream values(std::string(trim(std::string_view(line).substr(separator + 1U))));
    std::uint64_t value_kb = 0U;
    std::string unit;
    if (!(values >> value_kb >> unit) || unit != "kB") {
      continue;
    }

    if (key == "MemTotal") {
      total_bytes = value_kb * 1024U;
    } else if (key == "MemAvailable") {
      available_bytes = value_kb * 1024U;
    } else if (key == "MemFree") {
      free_kb = value_kb;
    }
  }
  if (available_bytes == 0U && free_kb != 0U) {
    available_bytes = free_kb * 1024U;
  }
  if (total_bytes != 0U) {
    source = "/proc/meminfo";
  }
#elif defined(_WIN32)
  MEMORYSTATUSEX status{};
  status.dwLength = sizeof(status);
  if (GlobalMemoryStatusEx(&status) != 0) {
    total_bytes = static_cast<std::uint64_t>(status.ullTotalPhys);
    available_bytes = static_cast<std::uint64_t>(status.ullAvailPhys);
    source = "GlobalMemoryStatusEx";
  }
#elif defined(__APPLE__)
  std::uint64_t value = 0U;
  std::size_t length = sizeof(value);
  if (sysctlbyname("hw.memsize", &value, &length, nullptr, 0U) == 0) {
    total_bytes = value;
    source = "sysctl hw.memsize";
  }
#else
  (void)total_bytes;
  (void)available_bytes;
  (void)source;
#endif
}

}  // namespace

HardwareCapabilities detect_hardware() {
  HardwareCapabilities capabilities;
  capabilities.cpu_architecture = detect_cpu_architecture();
  capabilities.cpu_model = detect_cpu_model();
  capabilities.logical_cores = std::thread::hardware_concurrency();

  std::string memory_source = "unavailable";
  detect_memory(capabilities.total_memory_bytes,
                capabilities.available_memory_bytes,
                memory_source);

#if defined(__AVX2__) || defined(_M_AVX2)
  capabilities.cpu_features.push_back("avx2");
#endif
#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
  capabilities.cpu_features.push_back("sse2");
#endif
#if defined(__ARM_NEON) || defined(__ARM_NEON__) || defined(_M_ARM64)
  capabilities.cpu_features.push_back("neon");
#endif

  capabilities.providers.push_back(ExecutionProvider::Cpu);
  capabilities.notes =
      "CPU feature flags are compile-time capabilities only; runtime dispatch is not implemented. ";
  capabilities.notes += "Memory source: " + memory_source + ". ";
  capabilities.notes +=
      "No GPU capability is asserted: no GPU backend or GPU query is implemented.";
  return capabilities;
}

bool supports_provider(const HardwareCapabilities& capabilities,
                       ExecutionProvider provider) noexcept {
  return std::find(capabilities.providers.begin(),
                   capabilities.providers.end(),
                   provider) != capabilities.providers.end();
}

const char* provider_name(ExecutionProvider provider) noexcept {
  switch (provider) {
    case ExecutionProvider::Cpu: return "cpu";
    case ExecutionProvider::Gpu: return "gpu";
    case ExecutionProvider::Cloud: return "cloud";
  }
  return "unknown";
}

}  // namespace roy::engine
