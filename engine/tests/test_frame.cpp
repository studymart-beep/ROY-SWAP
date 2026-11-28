#include "test_support.hpp"

#include "frame.hpp"

#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace {

roy::engine::FrameView make_view(std::vector<std::uint8_t>& storage,
                                 std::uint32_t width,
                                 std::uint32_t height,
                                 std::uint32_t stride,
                                 roy::engine::PixelFormat format) {
  roy::engine::FrameView view{};
  view.width = width;
  view.height = height;
  view.stride_bytes = stride;
  view.format = format;
  view.frame_id = 1U;
  view.face_count = 1U;
  view.data = storage.data();
  view.data_size = storage.size();
  return view;
}

}  // namespace

ROY_TEST(frame_validation_accepts_padded_rgba_and_gray_frames) {
  std::vector<std::uint8_t> rgba(20U, 0U);
  auto view = make_view(rgba, 2U, 2U, 10U, roy::engine::PixelFormat::Rgba8);
  std::string detail;
  ROY_REQUIRE_EQ(roy::engine::bytes_per_pixel(view.format), 4U);
  ROY_REQUIRE_EQ(roy::engine::required_frame_bytes(2U, 2U, 10U, view.format), 18U);
  ROY_REQUIRE_EQ(roy::engine::validate_frame(view, detail), roy::engine::Status::Ok);

  std::vector<std::uint8_t> gray(6U, 0U);
  auto gray_view = make_view(gray, 2U, 3U, 2U, roy::engine::PixelFormat::Gray8);
  ROY_REQUIRE_EQ(roy::engine::bytes_per_pixel(gray_view.format), 1U);
  ROY_REQUIRE_EQ(roy::engine::required_frame_bytes(2U, 3U, 2U, gray_view.format), 6U);
  ROY_REQUIRE_EQ(roy::engine::validate_frame(gray_view, detail), roy::engine::Status::Ok);
}

ROY_TEST(frame_validation_rejects_invalid_geometry_and_buffers) {
  std::vector<std::uint8_t> storage(16U, 0U);
  std::string detail;

  auto view = make_view(storage, 2U, 2U, 8U, roy::engine::PixelFormat::Rgba8);
  view.width = 0U;
  ROY_REQUIRE_EQ(roy::engine::validate_frame(view, detail),
                 roy::engine::Status::InvalidArgument);

  view = make_view(storage, 2U, 2U, 8U, roy::engine::PixelFormat::Rgba8);
  view.format = roy::engine::PixelFormat::Unknown;
  ROY_REQUIRE_EQ(roy::engine::validate_frame(view, detail),
                 roy::engine::Status::InvalidArgument);

  view = make_view(storage, 2U, 2U, 8U, roy::engine::PixelFormat::Rgba8);
  view.data = nullptr;
  ROY_REQUIRE_EQ(roy::engine::validate_frame(view, detail),
                 roy::engine::Status::InvalidArgument);

  view = make_view(storage, 2U, 2U, 7U, roy::engine::PixelFormat::Rgba8);
  ROY_REQUIRE_EQ(roy::engine::validate_frame(view, detail),
                 roy::engine::Status::InvalidArgument);

  view = make_view(storage, 4U, 4U, 16U, roy::engine::PixelFormat::Rgba8);
  ROY_REQUIRE_EQ(roy::engine::validate_frame(view, detail),
                 roy::engine::Status::CapacityExceeded);

  ROY_REQUIRE_EQ(
      roy::engine::required_frame_bytes(std::numeric_limits<std::uint32_t>::max(),
                                        std::numeric_limits<std::uint32_t>::max(),
                                        std::numeric_limits<std::uint32_t>::max(),
                                        roy::engine::PixelFormat::Rgba8),
      0U);
}

ROY_TEST(frame_public_conversion_maps_pixel_formats) {
  ROY_REQUIRE_EQ(roy::engine::pixel_format_from_public(ROY_PIXEL_FORMAT_RGBA8),
                 roy::engine::PixelFormat::Rgba8);
  ROY_REQUIRE_EQ(roy::engine::pixel_format_from_public(ROY_PIXEL_FORMAT_BGRA8),
                 roy::engine::PixelFormat::Bgra8);
  ROY_REQUIRE_EQ(roy::engine::pixel_format_from_public(ROY_PIXEL_FORMAT_GRAY8),
                 roy::engine::PixelFormat::Gray8);
  ROY_REQUIRE_EQ(roy::engine::pixel_format_from_public(999U),
                 roy::engine::PixelFormat::Unknown);
  ROY_REQUIRE_EQ(roy::engine::pixel_format_to_public(roy::engine::PixelFormat::Gray8),
                 static_cast<std::uint32_t>(ROY_PIXEL_FORMAT_GRAY8));

  std::vector<std::uint8_t> storage(16U, 7U);
  RoyFrameDescription description{};
  description.width = 2U;
  description.height = 2U;
  description.stride_bytes = 8U;
  description.pixel_format = ROY_PIXEL_FORMAT_RGBA8;
  description.frame_id = 9U;
  const auto view = roy::engine::frame_view_from_public(
      description, storage.data(), storage.size());
  ROY_REQUIRE_EQ(view.width, 2U);
  ROY_REQUIRE_EQ(view.frame_id, 9U);
  ROY_REQUIRE(view.data == storage.data());
  ROY_REQUIRE_EQ(view.data_size, storage.size());
}
