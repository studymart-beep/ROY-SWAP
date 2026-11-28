#include "metrics.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>

#if defined(_WIN32)
  #include <windows.h>
  #include <psapi.h>
#elif defined(__APPLE__)
  #include <mach/mach.h>
#endif

namespace roy::engine {
namespace {

std::uint64_t parse_kilobyte_line(const std::string& line,
                                  const char* expected_key) noexcept {
  const std::size_t separator = line.find(':');
  if (separator == std::string::npos) {
    return 0U;
  }
  if (line.compare(0U, separator, expected_key) != 0) {
    return 0U;
  }

  std::istringstream values(line.substr(separator + 1U));
  std::uint64_t kilobytes = 0U;
  std::string unit;
  if (!(values >> kilobytes >> unit) || unit != "kB") {
    return 0U;
  }
  return kilobytes * 1024U;
}

}  // namespace

const char* stage_name(StageId stage) noexcept {
  switch (stage) {
    case StageId::InputValidation: return "input_validation";
    case StageId::FrameNormalization: return "frame_normalization";
    case StageId::FaceDetection: return "face_detection";
    case StageId::FaceTracking: return "face_tracking";
    case StageId::FaceAlignment: return "face_alignment";
    case StageId::ModelInference: return "model_inference";
    case StageId::FaceCompositing: return "face_compositing";
    case StageId::TemporalStabilization: return "temporal_stabilization";
    case StageId::OutputGeneration: return "output_generation";
  }
  return "unknown";
}

void PerformanceMonitor::note_frame_submitted() noexcept {
  std::lock_guard<std::mutex> lock(mutex_);
  ++snapshot_.frames_submitted;
}

void PerformanceMonitor::note_frame_completed(double latency_ms) noexcept {
  std::lock_guard<std::mutex> lock(mutex_);
  const auto now = std::chrono::steady_clock::now();
  if (snapshot_.frames_completed == 0U) {
    first_completion_ = now;
  }
  last_completion_ = now;
  ++snapshot_.frames_completed;
  snapshot_.total_latency_ms += latency_ms > 0.0 ? latency_ms : 0.0;
}

void PerformanceMonitor::note_frame_dropped() noexcept {
  std::lock_guard<std::mutex> lock(mutex_);
  ++snapshot_.frames_dropped;
}

void PerformanceMonitor::note_error() noexcept {
  std::lock_guard<std::mutex> lock(mutex_);
  ++snapshot_.errors;
}

void PerformanceMonitor::note_stage(StageId stage, double duration_ms) noexcept {
  const std::size_t index = static_cast<std::size_t>(stage);
  if (index >= kStageCount) {
    return;
  }

  std::lock_guard<std::mutex> lock(mutex_);
  StageStats& stats = snapshot_.stages[index];
  ++stats.samples;
  const double value = duration_ms > 0.0 ? duration_ms : 0.0;
  stats.total_ms += value;
  stats.last_ms = value;
  stats.max_ms = std::max(stats.max_ms, value);
}

MetricsSnapshot PerformanceMonitor::snapshot() const {
  std::lock_guard<std::mutex> lock(mutex_);
  MetricsSnapshot result = snapshot_;

  if (result.frames_completed > 0U) {
    result.average_latency_ms =
        result.total_latency_ms / static_cast<double>(result.frames_completed);
  }

  if (result.frames_completed > 1U &&
      first_completion_ != std::chrono::steady_clock::time_point{} &&
      last_completion_ > first_completion_) {
    const double seconds = std::chrono::duration<double>(
                               last_completion_ - first_completion_)
                               .count();
    if (seconds > 0.0) {
      result.average_fps =
          static_cast<double>(result.frames_completed - 1U) / seconds;
    }
  }

  result.peak_rss_bytes =
      std::max(result.peak_rss_bytes, current_process_peak_rss_bytes());
  return result;
}

void PerformanceMonitor::reset() noexcept {
  std::lock_guard<std::mutex> lock(mutex_);
  snapshot_ = MetricsSnapshot{};
  first_completion_ = std::chrono::steady_clock::time_point{};
  last_completion_ = std::chrono::steady_clock::time_point{};
}

std::uint64_t current_process_rss_bytes() noexcept {
#if defined(__linux__)
  std::ifstream status("/proc/self/status");
  std::string line;
  while (std::getline(status, line)) {
    const std::uint64_t value = parse_kilobyte_line(line, "VmRSS");
    if (value != 0U) {
      return value;
    }
  }
  return 0U;
#elif defined(_WIN32)
  PROCESS_MEMORY_COUNTERS counters{};
  counters.cb = sizeof(counters);
  if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, counters.cb) != 0) {
    return static_cast<std::uint64_t>(counters.WorkingSetSize);
  }
  return 0U;
#elif defined(__APPLE__)
  task_basic_info_data_t info{};
  mach_msg_type_number_t count = TASK_BASIC_INFO_COUNT;
  const kern_return_t result = task_info(
      mach_task_self(), TASK_BASIC_INFO, reinterpret_cast<task_info_t>(&info), &count);
  if (result == KERN_SUCCESS) {
    return static_cast<std::uint64_t>(info.resident_size);
  }
  return 0U;
#else
  return 0U;
#endif
}

std::uint64_t current_process_peak_rss_bytes() noexcept {
#if defined(__linux__)
  std::ifstream status("/proc/self/status");
  std::string line;
  while (std::getline(status, line)) {
    const std::uint64_t value = parse_kilobyte_line(line, "VmHWM");
    if (value != 0U) {
      return value;
    }
  }
  return current_process_rss_bytes();
#elif defined(_WIN32)
  PROCESS_MEMORY_COUNTERS counters{};
  counters.cb = sizeof(counters);
  if (GetProcessMemoryInfo(GetCurrentProcess(), &counters, counters.cb) != 0) {
    return static_cast<std::uint64_t>(counters.PeakWorkingSetSize);
  }
  return 0U;
#elif defined(__APPLE__)
  // macOS exposes resident size but not a process high-water mark here.
  return current_process_rss_bytes();
#else
  return 0U;
#endif
}

}  // namespace roy::engine
