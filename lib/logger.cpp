#include <chrono>
#include <ctime>
#include <fstream>
#include <mutex>
#include <ostream>
#include <string_view>

#include "logger.h"

namespace {

constexpr std::string_view toString(logger::LogLevel level) {
  using logger::LogLevel;
  switch (level) {
    case LogLevel::INFO:
      return "INFO";
    case LogLevel::WARNING:
      return "WARNING";
    case LogLevel::ERROR:
      return "ERROR";
  }

  return "UNKNOWN";
}

std::ostream& operator<<(std::ostream& os, logger::LogLevel level) {
  return os << toString(level);
}

std::string GetCurrTimeString() {
  auto now = std::chrono::system_clock::now();
  auto time = std::chrono::system_clock::to_time_t(now);

  char buffer[32];
  std::tm tmInfo;
  localtime_r(&time, &tmInfo);

  std::strftime(buffer, sizeof(buffer), "%d-%m-%Y %H:%M:%S", &tmInfo);
  return buffer;
}

}  // namespace

namespace logger {
Logger& Logger::Instance() {
  static Logger instance;
  return instance;
}

ErrorCode Logger::Init(std::string_view filename, LogLevel defaultLevel) {
  std::lock_guard lock(state_.mtx);

  if (state_.wasInitialized) {
    return ErrorCode::ERR_ALREADY_INITIALIZED;
  }

  if (state_.file.is_open()) {
    state_.file.close();
  }

  state_.file.open(std::string(filename), std::ios::app);
  if (!state_.file.is_open()) {
    return ErrorCode::ERR_OPEN_FILE;
  }

  state_.defaultLevel = defaultLevel;
  state_.wasInitialized = true;

  return ErrorCode::SUCCESS;
}

ErrorCode Logger::SetLevel(LogLevel newLevel) {
  std::lock_guard lock(state_.mtx);
  if (!state_.wasInitialized) {
    return ErrorCode::ERR_NOT_INITIALIZED;
  }

  state_.defaultLevel = newLevel;

  return ErrorCode::SUCCESS;
}

// Call only with a locked mutex
ErrorCode Logger::LogHelper(std::string_view message, LogLevel level) {
  if (message.empty()) {
    return ErrorCode::ERR_INVALID_ARGUMENT;
  }

  if (level < state_.defaultLevel) {
    return ErrorCode::SUCCESS;
  }

  state_.file << "[" << GetCurrTimeString() << "] "
              << "[" << level << "] " << message << std::endl;

  if (state_.file.fail()) {
    // clear ostream (not file)
    state_.file.clear();
    // Can create new file or something else...

    return ErrorCode::ERR_WRITE_FILE;
  }

  return ErrorCode::SUCCESS;
}

ErrorCode Logger::Log(std::string_view message) {
  std::lock_guard lock(state_.mtx);
  if (!state_.wasInitialized) {
    return ErrorCode::ERR_NOT_INITIALIZED;
  }

  return LogHelper(message, state_.defaultLevel);
}

ErrorCode Logger::Log(std::string_view message, LogLevel level) {
  std::lock_guard lock(state_.mtx);
  if (!state_.wasInitialized) {
    return ErrorCode::ERR_NOT_INITIALIZED;
  }

  return LogHelper(message, level);
}

}  // namespace logger