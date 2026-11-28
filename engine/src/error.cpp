#include "error.hpp"

namespace roy::engine {

const char* status_name(Status status) noexcept {
  switch (status) {
    case Status::Ok: return "OK";
    case Status::InvalidArgument: return "InvalidArgument";
    case Status::InvalidHandle: return "InvalidHandle";
    case Status::NotInitialized: return "NotInitialized";
    case Status::AlreadyInitialized: return "AlreadyInitialized";
    case Status::NotFound: return "NotFound";
    case Status::Unsupported: return "Unsupported";
    case Status::CapacityExceeded: return "CapacityExceeded";
    case Status::IntegrityMismatch: return "IntegrityMismatch";
    case Status::ModelNotApproved: return "ModelNotApproved";
    case Status::RuntimeFailure: return "RuntimeFailure";
    case Status::NotImplemented: return "NotImplemented";
  }
  return "Unknown";
}

const char* public_status_name(RoyStatus status) noexcept {
  switch (status) {
    case ROY_STATUS_OK: return "OK";
    case ROY_STATUS_INVALID_ARGUMENT: return "InvalidArgument";
    case ROY_STATUS_INVALID_HANDLE: return "InvalidHandle";
    case ROY_STATUS_NOT_INITIALIZED: return "NotInitialized";
    case ROY_STATUS_ALREADY_INITIALIZED: return "AlreadyInitialized";
    case ROY_STATUS_NOT_FOUND: return "NotFound";
    case ROY_STATUS_UNSUPPORTED: return "Unsupported";
    case ROY_STATUS_CAPACITY_EXCEEDED: return "CapacityExceeded";
    case ROY_STATUS_INTEGRITY_MISMATCH: return "IntegrityMismatch";
    case ROY_STATUS_MODEL_NOT_APPROVED: return "ModelNotApproved";
    case ROY_STATUS_RUNTIME_FAILURE: return "RuntimeFailure";
    case ROY_STATUS_NOT_IMPLEMENTED: return "NotImplemented";
  }
  return "Unknown";
}

RoyStatus to_public_status(Status status) noexcept {
  switch (status) {
    case Status::Ok: return ROY_STATUS_OK;
    case Status::InvalidArgument: return ROY_STATUS_INVALID_ARGUMENT;
    case Status::InvalidHandle: return ROY_STATUS_INVALID_HANDLE;
    case Status::NotInitialized: return ROY_STATUS_NOT_INITIALIZED;
    case Status::AlreadyInitialized: return ROY_STATUS_ALREADY_INITIALIZED;
    case Status::NotFound: return ROY_STATUS_NOT_FOUND;
    case Status::Unsupported: return ROY_STATUS_UNSUPPORTED;
    case Status::CapacityExceeded: return ROY_STATUS_CAPACITY_EXCEEDED;
    case Status::IntegrityMismatch: return ROY_STATUS_INTEGRITY_MISMATCH;
    case Status::ModelNotApproved: return ROY_STATUS_MODEL_NOT_APPROVED;
    case Status::RuntimeFailure: return ROY_STATUS_RUNTIME_FAILURE;
    case Status::NotImplemented: return ROY_STATUS_NOT_IMPLEMENTED;
  }
  return ROY_STATUS_RUNTIME_FAILURE;
}

std::string status_message(Status status, std::string_view detail) {
  std::string message(status_name(status));
  if (!detail.empty()) {
    message.append(": ");
    message.append(detail);
  }
  return message;
}

}  // namespace roy::engine
