#ifndef ROY_ENGINE_FRAME_HPP
#define ROY_ENGINE_FRAME_HPP

#include "error.hpp"
#include "roy/roy_engine.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace roy::engine {

enum class PixelFormat : std::uint32_t {
  Unknown = ROY_PIXEL_FORMAT_UNKNOWN,
  Rgba8 = ROY_PIXEL_FORMAT_RGBA8,
  Bgra8 = ROY_PIXEL_FORMAT_BGRA8,
  Gray8 = ROY_PIXEL_FORMAT_GRAY8
};

struct FrameView {
  std::uint32_t width{0};
  std::uint32_t height{0};
  std::uint32_t stride_bytes{0};
  PixelFormat format{PixelFormat::Unknown};
  std::uint64_t timestamp_ns{0};
  std::uint64_t frame_id{0};
  std::uint32_t face_count{0};
  // Caller-owned storage. Input views built from const buffers are never
  // written by the engine; output views are written up to data_size.
  std::uint8_t* data{nullptr};
  std::size_t data_size{0};
};

// Structural record only. No real detector or tracker is implemented in this
// foundation; these fields describe where future stage implementations will
// write multi-face results.
struct FaceRecord {
  std::uint32_t id{0};
  std::uint64_t track_id{0};
  float x{0.0F};
  float y{0.0F};
  float width{0.0F};
  float height{0.0F};
  float confidence{0.0F};
  std::array<float, 10> landmarks{};
};

std::uint32_t bytes_per_pixel(PixelFormat format) noexcept;
std::uint64_t required_frame_bytes(std::uint32_t width,
                                   std::uint32_t height,
                                   std::uint32_t stride_bytes,
                                   PixelFormat format) noexcept;

Status validate_frame(const FrameView& frame, std::string& detail);

PixelFormat pixel_format_from_public(std::uint32_t value) noexcept;
std::uint32_t pixel_format_to_public(PixelFormat format) noexcept;

FrameView frame_view_from_public(const RoyFrameDescription& description,
                                 const std::uint8_t* data,
                                 std::size_t data_size) noexcept;

}  // namespace roy::engine

#endif  // ROY_ENGINE_FRAME_HPP
