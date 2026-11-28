#include "frame.hpp"

#include <limits>

namespace roy::engine {

std::uint32_t bytes_per_pixel(PixelFormat format) noexcept {
  switch (format) {
    case PixelFormat::Rgba8:
    case PixelFormat::Bgra8:
      return 4U;
    case PixelFormat::Gray8:
      return 1U;
    case PixelFormat::Unknown:
      return 0U;
  }
  return 0U;
}

std::uint64_t required_frame_bytes(std::uint32_t width,
                                   std::uint32_t height,
                                   std::uint32_t stride_bytes,
                                   PixelFormat format) noexcept {
  const std::uint32_t bpp = bytes_per_pixel(format);
  if (bpp == 0U || width == 0U || height == 0U) {
    return 0U;
  }

  const std::uint64_t row_bytes = static_cast<std::uint64_t>(width) * bpp;
  if (stride_bytes < row_bytes) {
    return 0U;
  }

  const std::uint64_t trailing_rows = static_cast<std::uint64_t>(height) - 1U;
  const std::uint64_t max_value = std::numeric_limits<std::uint64_t>::max();
  if (trailing_rows != 0U &&
      static_cast<std::uint64_t>(stride_bytes) > (max_value - row_bytes) / trailing_rows) {
    return 0U;
  }

  return static_cast<std::uint64_t>(stride_bytes) * trailing_rows + row_bytes;
}

Status validate_frame(const FrameView& frame, std::string& detail) {
  detail.clear();

  if (frame.width == 0U || frame.height == 0U) {
    detail = "frame dimensions must be non-zero";
    return Status::InvalidArgument;
  }
  if (frame.format == PixelFormat::Unknown) {
    detail = "frame pixel format is unknown";
    return Status::InvalidArgument;
  }
  if (frame.data == nullptr) {
    detail = "frame data pointer is null";
    return Status::InvalidArgument;
  }

  const std::uint64_t required =
      required_frame_bytes(frame.width, frame.height, frame.stride_bytes, frame.format);
  if (required == 0U) {
    detail = "frame stride or geometry is invalid";
    return Status::InvalidArgument;
  }
  if (frame.data_size < required) {
    detail = "frame buffer is smaller than required by its geometry";
    return Status::CapacityExceeded;
  }

  return Status::Ok;
}

PixelFormat pixel_format_from_public(std::uint32_t value) noexcept {
  switch (value) {
    case ROY_PIXEL_FORMAT_RGBA8: return PixelFormat::Rgba8;
    case ROY_PIXEL_FORMAT_BGRA8: return PixelFormat::Bgra8;
    case ROY_PIXEL_FORMAT_GRAY8: return PixelFormat::Gray8;
    case ROY_PIXEL_FORMAT_UNKNOWN:
    default: return PixelFormat::Unknown;
  }
}

std::uint32_t pixel_format_to_public(PixelFormat format) noexcept {
  switch (format) {
    case PixelFormat::Rgba8: return ROY_PIXEL_FORMAT_RGBA8;
    case PixelFormat::Bgra8: return ROY_PIXEL_FORMAT_BGRA8;
    case PixelFormat::Gray8: return ROY_PIXEL_FORMAT_GRAY8;
    case PixelFormat::Unknown:
      return ROY_PIXEL_FORMAT_UNKNOWN;
  }
  return ROY_PIXEL_FORMAT_UNKNOWN;
}

FrameView frame_view_from_public(const RoyFrameDescription& description,
                                 const std::uint8_t* data,
                                 std::size_t data_size) noexcept {
  FrameView view;
  view.width = description.width;
  view.height = description.height;
  view.stride_bytes = description.stride_bytes;
  view.format = pixel_format_from_public(description.pixel_format);
  view.timestamp_ns = description.timestamp_ns;
  view.frame_id = description.frame_id;
  view.face_count = description.face_count;
  // The engine never writes to an input view; the mutable type exists so the
  // same view type can describe caller-owned output storage.
  view.data = const_cast<std::uint8_t*>(data);
  view.data_size = data_size;
  return view;
}

}  // namespace roy::engine
