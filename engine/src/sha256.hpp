#ifndef ROY_ENGINE_SHA256_HPP
#define ROY_ENGINE_SHA256_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>

namespace roy::engine {

class Sha256 {
 public:
  Sha256() noexcept;

  void update(const std::uint8_t* data, std::size_t size) noexcept;
  void update(std::span<const std::uint8_t> data) noexcept;
  std::array<std::uint8_t, 32> finalize() noexcept;

 private:
  void compress(const std::uint8_t* block) noexcept;

  std::array<std::uint32_t, 8> state_{};
  std::array<std::uint8_t, 64> buffer_{};
  std::size_t buffer_size_{0};
  std::uint64_t total_bits_{0};
};

std::string sha256_hex(std::span<const std::uint8_t> data);
std::string sha256_file(const std::filesystem::path& path,
                        std::uint64_t& bytes_read);

}  // namespace roy::engine

#endif  // ROY_ENGINE_SHA256_HPP
