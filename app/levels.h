#pragma once

#include <cctype>
#include <optional>
#include <string_view>

#include "logger.h"

namespace app {

inline std::optional<logger::LogLevel> parseLevel(std::string_view str) {
  if (str == "info") {
    return logger::LogLevel::INFO;
  } else if (str == "warning") {
    return logger::LogLevel::WARNING;
  } else if (str == "error") {
    return logger::LogLevel::ERROR;
  }
  return std::nullopt;
}

inline std::string_view errorDescription(logger::ErrorCode code) {
  switch (code) {
    case logger::ErrorCode::SUCCESS:
      return "success";
    case logger::ErrorCode::ERR_ALREADY_INITIALIZED:
      return "logger is already initialized";
    case logger::ErrorCode::ERR_NOT_INITIALIZED:
      return "logger is not initialized";
    case logger::ErrorCode::ERR_OPEN_FILE:
      return "failed to open log file";
    case logger::ErrorCode::ERR_WRITE_FILE:
      return "failed to write to log file";
    case logger::ErrorCode::ERR_INVALID_ARGUMENT:
      return "invalid argument";
  }
  return "unknown error";
}

}  // namespace app
