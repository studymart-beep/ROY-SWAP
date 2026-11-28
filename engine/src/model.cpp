#include "model.hpp"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <exception>
#include <fstream>
#include <system_error>
#include <utility>

namespace roy::engine {
namespace {

std::string_view trim_view(std::string_view value) noexcept {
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

std::string lowercase(std::string_view value) {
  std::string result;
  result.reserve(value.size());
  for (const char character : value) {
    result.push_back(static_cast<char>(
        std::tolower(static_cast<unsigned char>(character))));
  }
  return result;
}

std::string clean_value(std::string_view value) {
  std::string_view result = trim_view(value);
  if (result.size() >= 2U &&
      ((result.front() == '"' && result.back() == '"') ||
       (result.front() == '\'' && result.back() == '\''))) {
    result = result.substr(1U, result.size() - 2U);
  } else {
    while (!result.empty() &&
           (result.back() == ';' || result.back() == ',')) {
      result.remove_suffix(1U);
    }
  }
  return std::string(trim_view(result));
}

bool parse_uint64(std::string_view text, std::uint64_t& output) noexcept {
  if (text.empty()) {
    return false;
  }
  const char* begin = text.data();
  const char* end = begin + text.size();
  const auto parsed = std::from_chars(begin, end, output);
  return parsed.ec == std::errc{} && parsed.ptr == end;
}

bool parse_uint32(std::string_view text, std::uint32_t& output) noexcept {
  if (text.empty()) {
    return false;
  }
  const char* begin = text.data();
  const char* end = begin + text.size();
  const auto parsed = std::from_chars(begin, end, output);
  return parsed.ec == std::errc{} && parsed.ptr == end;
}

std::vector<std::string> parse_list(std::string_view text) {
  std::string_view body = trim_view(text);
  if (body.size() >= 2U && body.front() == '[' && body.back() == ']') {
    body = body.substr(1U, body.size() - 2U);
  }

  std::vector<std::string> values;
  std::size_t start = 0U;
  while (start <= body.size()) {
    const std::size_t comma = body.find(',', start);
    const std::size_t end =
        comma == std::string_view::npos ? body.size() : comma;
    const std::string_view item = trim_view(body.substr(start, end - start));
    if (!item.empty()) {
      values.push_back(lowercase(item));
    }
    if (comma == std::string_view::npos) {
      break;
    }
    start = comma + 1U;
  }
  return values;
}

bool parse_dimensions(std::string_view text,
                      std::array<std::uint32_t, 4>& output) {
  const std::vector<std::string> values = parse_list(text);
  if (values.empty() || values.size() > output.size()) {
    return false;
  }

  output = {};
  for (std::size_t index = 0U; index < values.size(); ++index) {
    std::uint32_t value = 0U;
    if (!parse_uint32(values[index], value) || value == 0U) {
      return false;
    }
    output[index] = value;
  }
  return true;
}

ApprovalStatus parse_approval_status(std::string_view value) {
  const std::string normalized = lowercase(trim_view(value));
  if (normalized == "approved") {
    return ApprovalStatus::Approved;
  }
  if (normalized == "test_double" || normalized == "test-double") {
    return ApprovalStatus::TestDouble;
  }
  if (normalized == "candidate") {
    return ApprovalStatus::Candidate;
  }
  return ApprovalStatus::Unknown;
}

bool has_nonzero_dimensions(const std::array<std::uint32_t, 4>& dims) noexcept {
  return std::any_of(dims.begin(), dims.end(),
                     [](std::uint32_t value) { return value != 0U; });
}

}  // namespace

const char* approval_status_name(ApprovalStatus status) noexcept {
  switch (status) {
    case ApprovalStatus::Unknown: return "unknown";
    case ApprovalStatus::Candidate: return "candidate";
    case ApprovalStatus::TestDouble: return "test_double";
    case ApprovalStatus::Approved: return "approved";
  }
  return "unknown";
}

Status validate_manifest(const ModelManifest& manifest, std::string& detail) {
  detail.clear();

  auto require = [&detail](bool condition, const char* message) {
    if (condition) {
      return true;
    }
    detail = message;
    return false;
  };

  if (!require(!manifest.model_id.empty(), "model_id is required")) {
    return Status::InvalidArgument;
  }
  if (!require(!manifest.version.empty(), "version is required")) {
    return Status::InvalidArgument;
  }
  if (!require(!manifest.format.empty(), "format is required")) {
    return Status::InvalidArgument;
  }
  if (!require(manifest.approval_status != ApprovalStatus::Unknown,
               "approval_status is missing or unrecognized")) {
    return Status::InvalidArgument;
  }
  if (!require(!manifest.input_name.empty(), "input_name is required")) {
    return Status::InvalidArgument;
  }
  if (!require(has_nonzero_dimensions(manifest.input_dims),
               "input_dims must contain at least one non-zero dimension")) {
    return Status::InvalidArgument;
  }
  if (!require(!manifest.input_dtype.empty(), "input_dtype is required")) {
    return Status::InvalidArgument;
  }
  if (!require(!manifest.output_name.empty(), "output_name is required")) {
    return Status::InvalidArgument;
  }
  if (!require(has_nonzero_dimensions(manifest.output_dims),
               "output_dims must contain at least one non-zero dimension")) {
    return Status::InvalidArgument;
  }
  if (!require(!manifest.output_dtype.empty(), "output_dtype is required")) {
    return Status::InvalidArgument;
  }
  if (!require(!manifest.providers.empty(),
               "providers must contain at least one execution provider")) {
    return Status::InvalidArgument;
  }
  if (!require(manifest.min_memory_bytes > 0U,
               "min_memory_bytes must be greater than zero")) {
    return Status::InvalidArgument;
  }
  if (!require(manifest.min_logical_cores > 0U,
               "min_logical_cores must be greater than zero")) {
    return Status::InvalidArgument;
  }
  if (!require(lowercase(manifest.hash_algorithm) == "sha256",
               "hash_algorithm must be sha256")) {
    return Status::InvalidArgument;
  }
  if (!require(manifest.sha256.size() == 64U,
               "sha256 must be a 64-character hexadecimal digest")) {
    return Status::InvalidArgument;
  }

  const bool valid_hex = std::all_of(
      manifest.sha256.begin(), manifest.sha256.end(), [](char character) {
        return std::isxdigit(static_cast<unsigned char>(character)) != 0;
      });
  if (!require(valid_hex, "sha256 contains a non-hexadecimal character")) {
    return Status::InvalidArgument;
  }
  if (!require(manifest.expected_file_size > 0U,
               "expected_file_size must be greater than zero")) {
    return Status::InvalidArgument;
  }

  if (manifest.approval_status == ApprovalStatus::Approved) {
    if (!require(!manifest.source_url.empty(),
                 "source_url is required for an approved model")) {
      return Status::InvalidArgument;
    }
    if (!require(!manifest.license_reference.empty(),
                 "license_reference is required for an approved model")) {
      return Status::InvalidArgument;
    }
    if (!require(!manifest.license_summary.empty(),
                 "license_summary is required for an approved model")) {
      return Status::InvalidArgument;
    }
  }

  return Status::Ok;
}

Status parse_manifest_file(const std::filesystem::path& path,
                           ModelManifest& manifest,
                           std::string& detail) {
  detail.clear();
  std::ifstream input(path);
  if (!input) {
    detail = "manifest file could not be opened";
    return Status::NotFound;
  }

  ModelManifest parsed;
  std::string line;
  std::size_t line_number = 0U;

  auto malformed = [&detail, &line_number](const char* message) {
    detail = std::string(message) + " at line " + std::to_string(line_number);
    return Status::InvalidArgument;
  };

  while (std::getline(input, line)) {
    ++line_number;
    const std::string_view trimmed = trim_view(line);
    if (trimmed.empty() || trimmed.front() == '#') {
      continue;
    }

    const std::size_t separator = trimmed.find_first_of("=:");
    if (separator == std::string_view::npos) {
      return malformed("expected key = value");
    }

    const std::string key =
        lowercase(trim_view(trimmed.substr(0U, separator)));
    const std::string value = clean_value(trimmed.substr(separator + 1U));

    if (key == "model_id") {
      parsed.model_id = value;
    } else if (key == "version") {
      parsed.version = value;
    } else if (key == "format") {
      parsed.format = value;
    } else if (key == "approval_status") {
      parsed.approval_status = parse_approval_status(value);
    } else if (key == "source_url") {
      parsed.source_url = value;
    } else if (key == "license_reference") {
      parsed.license_reference = value;
    } else if (key == "license_summary") {
      parsed.license_summary = value;
    } else if (key == "input_name") {
      parsed.input_name = value;
    } else if (key == "input_dims") {
      if (!parse_dimensions(value, parsed.input_dims)) {
        return malformed("invalid input_dims");
      }
    } else if (key == "input_dtype") {
      parsed.input_dtype = value;
    } else if (key == "output_name") {
      parsed.output_name = value;
    } else if (key == "output_dims") {
      if (!parse_dimensions(value, parsed.output_dims)) {
        return malformed("invalid output_dims");
      }
    } else if (key == "output_dtype") {
      parsed.output_dtype = value;
    } else if (key == "min_memory_bytes") {
      if (!parse_uint64(value, parsed.min_memory_bytes)) {
        return malformed("invalid min_memory_bytes");
      }
    } else if (key == "min_logical_cores") {
      std::uint64_t cores = 0U;
      if (!parse_uint64(value, cores) || cores > 0xFFFFFFFFULL) {
        return malformed("invalid min_logical_cores");
      }
      parsed.min_logical_cores = static_cast<std::uint32_t>(cores);
    } else if (key == "providers") {
      parsed.providers = parse_list(value);
    } else if (key == "hash_algorithm") {
      parsed.hash_algorithm = value;
    } else if (key == "sha256") {
      parsed.sha256 = lowercase(value);
    } else if (key == "expected_file_size") {
      if (!parse_uint64(value, parsed.expected_file_size)) {
        return malformed("invalid expected_file_size");
      }
    } else if (key == "notes") {
      parsed.notes = value;
    } else {
      // Unknown keys are ignored so future metadata can be added without
      // breaking older readers. Required fields are checked below.
    }
  }

  const Status status = validate_manifest(parsed, detail);
  if (status != Status::Ok) {
    return status;
  }
  manifest = std::move(parsed);
  return Status::Ok;
}

Status verify_model_file(const ModelManifest& manifest,
                         const std::filesystem::path& path,
                         std::string& detail) {
  detail.clear();

  if (lowercase(manifest.hash_algorithm) != "sha256") {
    detail = "only sha256 integrity verification is implemented";
    return Status::Unsupported;
  }

  std::error_code error_code;
  if (!std::filesystem::is_regular_file(path, error_code) || error_code) {
    detail = "model file does not exist or is not a regular file";
    return Status::NotFound;
  }

  std::uint64_t bytes_read = 0U;
  const std::string actual_hash = sha256_file(path, bytes_read);
  if (actual_hash.empty()) {
    detail = "model file could not be read";
    return Status::RuntimeFailure;
  }
  if (bytes_read != manifest.expected_file_size) {
    detail = "model file size does not match the manifest";
    return Status::IntegrityMismatch;
  }
  if (actual_hash != lowercase(manifest.sha256)) {
    detail = "model file SHA-256 digest does not match the manifest";
    return Status::IntegrityMismatch;
  }

  return Status::Ok;
}

Status ModelRegistry::register_from_file(const std::filesystem::path& path,
                                         std::string& detail) {
  detail.clear();
  try {
    ModelManifest manifest;
    const Status parsed = parse_manifest_file(path, manifest, detail);
    if (parsed != Status::Ok) {
      return parsed;
    }
    if (find(manifest.model_id) != nullptr) {
      detail = "a manifest with this model_id is already registered";
      return Status::InvalidArgument;
    }
    manifests_.push_back(std::move(manifest));
    return Status::Ok;
  } catch (const std::exception& exception) {
    detail = exception.what();
    return Status::RuntimeFailure;
  }
}

const ModelManifest* ModelRegistry::find(std::string_view model_id) const noexcept {
  for (const ModelManifest& manifest : manifests_) {
    if (manifest.model_id == model_id) {
      return &manifest;
    }
  }
  return nullptr;
}

std::vector<ModelManifest> ModelRegistry::list() const {
  return manifests_;
}

void ModelRegistry::clear() noexcept {
  manifests_.clear();
}

}  // namespace roy::engine
