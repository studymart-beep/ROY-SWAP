#include "test_support.hpp"

#include "hardware.hpp"

#include <algorithm>
#include <string>

ROY_TEST(hardware_detection_reports_only_reliable_facts) {
  const roy::engine::HardwareCapabilities capabilities =
      roy::engine::detect_hardware();

  ROY_REQUIRE(!capabilities.cpu_architecture.empty());
  ROY_REQUIRE(!capabilities.cpu_model.empty());
  ROY_REQUIRE(roy::engine::supports_provider(capabilities,
                                             roy::engine::ExecutionProvider::Cpu));
  ROY_REQUIRE(!roy::engine::supports_provider(capabilities,
                                              roy::engine::ExecutionProvider::Gpu));
  ROY_REQUIRE(capabilities.gpus.empty());
  ROY_REQUIRE(capabilities.notes.find("No GPU capability is asserted") !=
              std::string::npos);
  ROY_REQUIRE(std::string(roy::engine::provider_name(
                  roy::engine::ExecutionProvider::Cpu)) == "cpu");
  ROY_REQUIRE(std::find(capabilities.providers.begin(),
                        capabilities.providers.end(),
                        roy::engine::ExecutionProvider::Cpu) !=
              capabilities.providers.end());
}
