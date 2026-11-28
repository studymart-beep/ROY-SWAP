#ifndef ROY_ENGINE_ERROR_HPP
#define ROY_ENGINE_ERROR_HPP

#include "roy/roy_engine.h"

#include <string>
#include <string_view>

namespace roy::engine {

enum class Status : int {
  Ok = 0,
  InvalidArgument = 1,
  InvalidHandle = 2,
  NotInitialized = 3,
  AlreadyInitialized = 4,
  NotFound = 5,
  Unsupported = 6,
  CapacityExceeded = 7,
  IntegrityMismatch = 8,
  ModelNotApproved = 9,
  RuntimeFailure = 10,
  NotImplemented = 11
};

constexpr bool is_ok(Status status) noexcept {
  return status == Status::Ok;
}

const char* status_name(Status status) noexcept;
const char* public_status_name(RoyStatus status) noexcept;
RoyStatus to_public_status(Status status) noexcept;
std::string status_message(Status status, std::string_view detail = {});

struct Error {
  Status code{Status::Ok};
  std::string message;
};

}  // namespace roy::engine

#endif  // ROY_ENGINE_ERROR_HPP
