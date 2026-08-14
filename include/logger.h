#pragma once

#include <fstream>
#include <string_view>

namespace logger {
enum class LogLevel { INFO = 1, WARNING = 2, ERROR = 3 };

enum class ErrorCode {
  SUCCESS = 0,
  ERR_ALREADY_INITIALIZED = -1,
  ERR_NOT_INITIALIZED = -2,
  ERR_OPEN_FILE = -3,
  ERR_WRITE_FILE = -4,
  ERR_INVALID_ARGUMENT = -5
};

class Logger {
 public:
  static Logger& Instance();

  // It's important to call Init first
  //
  // NOTE: The logger is NOT thread-safe and assumes a single writer thread
  ErrorCode Init(std::string_view filename, LogLevel defaultLevel);

  ErrorCode SetLevel(LogLevel newLevel);
  ErrorCode Log(std::string_view message);
  ErrorCode Log(std::string_view message, LogLevel level);

  Logger(const Logger&) = delete;
  Logger& operator=(const Logger&) = delete;
  Logger(Logger&&) = delete;
  Logger& operator=(Logger&&) = delete;

 private:

  ErrorCode LogHelper(std::string_view message, LogLevel level);
  Logger() = default;
  ~Logger() = default;

  struct LoggerState {
    std::ofstream file;
    logger::LogLevel defaultLevel;
    bool wasInitialized = false;
  };

  LoggerState state_;
};

}  // namespace logger
