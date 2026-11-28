#include "sha256.hpp"

#include <algorithm>
#include <fstream>

namespace roy::engine {
namespace {

constexpr std::array<std::uint32_t, 64> kRoundConstants{{
    0x428a2f98U, 0x71374491U, 0xb5c0fbcfU, 0xe9b5dba5U,
    0x3956c25bU, 0x59f111f1U, 0x923f82a4U, 0xab1c5ed5U,
    0xd807aa98U, 0x12835b01U, 0x243185beU, 0x550c7dc3U,
    0x72be5d74U, 0x80deb1feU, 0x9bdc06a7U, 0xc19bf174U,
    0xe49b69c1U, 0xefbe4786U, 0x0fc19dc6U, 0x240ca1ccU,
    0x2de92c6fU, 0x4a7484aaU, 0x5cb0a9dcU, 0x76f988daU,
    0x983e5152U, 0xa831c66dU, 0xb00327c8U, 0xbf597fc7U,
    0xc6e00bf3U, 0xd5a79147U, 0x06ca6351U, 0x14292967U,
    0x27b70a85U, 0x2e1b2138U, 0x4d2c6dfcU, 0x53380d13U,
    0x650a7354U, 0x766a0abbU, 0x81c2c92eU, 0x92722c85U,
    0xa2bfe8a1U, 0xa81a664bU, 0xc24b8b70U, 0xc76c51a3U,
    0xd192e819U, 0xd6990624U, 0xf40e3585U, 0x106aa070U,
    0x19a4c116U, 0x1e376c08U, 0x2748774cU, 0x34b0bcb5U,
    0x391c0cb3U, 0x4ed8aa4aU, 0x5b9cca4fU, 0x682e6ff3U,
    0x748f82eeU, 0x78a5636fU, 0x84c87814U, 0x8cc70208U,
    0x90befffaU, 0xa4506cebU, 0xbef9a3f7U, 0xc67178f2U}};

constexpr std::uint32_t rotate_right(std::uint32_t value,
                                     unsigned int count) noexcept {
  return (value >> count) | (value << (32U - count));
}

void write_big_endian(std::uint8_t* destination,
                      std::uint32_t value) noexcept {
  destination[0] = static_cast<std::uint8_t>(value >> 24U);
  destination[1] = static_cast<std::uint8_t>(value >> 16U);
  destination[2] = static_cast<std::uint8_t>(value >> 8U);
  destination[3] = static_cast<std::uint8_t>(value);
}

}  // namespace

Sha256::Sha256() noexcept {
  state_ = {{
      0x6a09e667U, 0xbb67ae85U, 0x3c6ef372U, 0xa54ff53aU,
      0x510e527fU, 0x9b05688cU, 0x1f83d9abU, 0x5be0cd19U}};
}

void Sha256::update(const std::uint8_t* data, std::size_t size) noexcept {
  if (data == nullptr || size == 0U) {
    return;
  }

  total_bits_ += static_cast<std::uint64_t>(size) * 8U;

  std::size_t offset = 0U;
  if (buffer_size_ != 0U) {
    const std::size_t needed = 64U - buffer_size_;
    const std::size_t copied = std::min(needed, size);
    std::copy_n(data, copied, buffer_.begin() + static_cast<std::ptrdiff_t>(buffer_size_));
    buffer_size_ += copied;
    offset += copied;
    if (buffer_size_ == 64U) {
      compress(buffer_.data());
      buffer_size_ = 0U;
    }
  }

  while (size - offset >= 64U) {
    compress(data + offset);
    offset += 64U;
  }

  if (offset < size) {
    const std::size_t remaining = size - offset;
    std::copy_n(data + offset, remaining, buffer_.begin());
    buffer_size_ = remaining;
  }
}

void Sha256::update(std::span<const std::uint8_t> data) noexcept {
  update(data.data(), data.size());
}

std::array<std::uint8_t, 32> Sha256::finalize() noexcept {
  const std::uint64_t bit_length = total_bits_;

  buffer_[buffer_size_] = 0x80U;
  ++buffer_size_;

  if (buffer_size_ > 56U) {
    std::fill(buffer_.begin() + static_cast<std::ptrdiff_t>(buffer_size_),
              buffer_.end(), 0U);
    compress(buffer_.data());
    buffer_size_ = 0U;
  }

  std::fill(buffer_.begin() + static_cast<std::ptrdiff_t>(buffer_size_),
            buffer_.begin() + 56, 0U);
  for (std::size_t index = 0U; index < 8U; ++index) {
    buffer_[56U + index] =
        static_cast<std::uint8_t>(bit_length >> (56U - (index * 8U)));
  }
  compress(buffer_.data());

  std::array<std::uint8_t, 32> digest{};
  for (std::size_t index = 0U; index < 8U; ++index) {
    write_big_endian(digest.data() + (index * 4U), state_[index]);
  }
  return digest;
}

void Sha256::compress(const std::uint8_t* block) noexcept {
  std::array<std::uint32_t, 64> schedule{};

  for (std::size_t index = 0U; index < 16U; ++index) {
    const std::size_t byte_index = index * 4U;
    schedule[index] =
        (static_cast<std::uint32_t>(block[byte_index]) << 24U) |
        (static_cast<std::uint32_t>(block[byte_index + 1U]) << 16U) |
        (static_cast<std::uint32_t>(block[byte_index + 2U]) << 8U) |
        static_cast<std::uint32_t>(block[byte_index + 3U]);
  }

  for (std::size_t index = 16U; index < 64U; ++index) {
    const std::uint32_t s0 = rotate_right(schedule[index - 15U], 7U) ^
                             rotate_right(schedule[index - 15U], 18U) ^
                             (schedule[index - 15U] >> 3U);
    const std::uint32_t s1 = rotate_right(schedule[index - 2U], 17U) ^
                             rotate_right(schedule[index - 2U], 19U) ^
                             (schedule[index - 2U] >> 10U);
    schedule[index] = schedule[index - 16U] + s0 + schedule[index - 7U] + s1;
  }

  std::uint32_t a = state_[0];
  std::uint32_t b = state_[1];
  std::uint32_t c = state_[2];
  std::uint32_t d = state_[3];
  std::uint32_t e = state_[4];
  std::uint32_t f = state_[5];
  std::uint32_t g = state_[6];
  std::uint32_t h = state_[7];

  for (std::size_t index = 0U; index < 64U; ++index) {
    const std::uint32_t sum1 = rotate_right(e, 6U) ^ rotate_right(e, 11U) ^
                               rotate_right(e, 25U);
    const std::uint32_t choose = (e & f) ^ (~e & g);
    const std::uint32_t temp1 =
        h + sum1 + choose + kRoundConstants[index] + schedule[index];
    const std::uint32_t sum0 = rotate_right(a, 2U) ^ rotate_right(a, 13U) ^
                               rotate_right(a, 22U);
    const std::uint32_t majority = (a & b) ^ (a & c) ^ (b & c);
    const std::uint32_t temp2 = sum0 + majority;

    h = g;
    g = f;
    f = e;
    e = d + temp1;
    d = c;
    c = b;
    b = a;
    a = temp1 + temp2;
  }

  state_[0] += a;
  state_[1] += b;
  state_[2] += c;
  state_[3] += d;
  state_[4] += e;
  state_[5] += f;
  state_[6] += g;
  state_[7] += h;
}

std::string sha256_hex(std::span<const std::uint8_t> data) {
  Sha256 hash;
  hash.update(data);
  const auto digest = hash.finalize();

  static constexpr char kHex[] = "0123456789abcdef";
  std::string result;
  result.reserve(64U);
  for (const std::uint8_t byte : digest) {
    result.push_back(kHex[byte >> 4U]);
    result.push_back(kHex[byte & 0x0FU]);
  }
  return result;
}

std::string sha256_file(const std::filesystem::path& path,
                        std::uint64_t& bytes_read) {
  bytes_read = 0U;

  std::error_code error_code;
  if (!std::filesystem::is_regular_file(path, error_code) || error_code) {
    return {};
  }

  std::ifstream stream(path, std::ios::binary);
  if (!stream) {
    return {};
  }

  Sha256 hash;
  std::array<std::uint8_t, 8192> chunk{};
  while (stream) {
    stream.read(reinterpret_cast<char*>(chunk.data()),
                static_cast<std::streamsize>(chunk.size()));
    const std::streamsize count = stream.gcount();
    if (count > 0) {
      hash.update(chunk.data(), static_cast<std::size_t>(count));
      bytes_read += static_cast<std::uint64_t>(count);
    }
    if (stream.bad()) {
      bytes_read = 0U;
      return {};
    }
  }

  const auto digest = hash.finalize();
  static constexpr char kHex[] = "0123456789abcdef";
  std::string result;
  result.reserve(64U);
  for (const std::uint8_t byte : digest) {
    result.push_back(kHex[byte >> 4U]);
    result.push_back(kHex[byte & 0x0FU]);
  }
  return result;
}

}  // namespace roy::engine
