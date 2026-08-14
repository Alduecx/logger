#pragma once

#include <future>
#include <optional>
#include <sstream>
#include <string>
#include <thread>

#include "logger.h"
#include "task_queue.h"

namespace app {

struct LogTask {
  enum class Kind { LOG, SET_LEVEL };

  Kind kind = Kind::LOG;
  std::string message;
  std::optional<logger::LogLevel> level;     // level from the message
  std::optional<logger::LogLevel> newLevel;  // level for SET_LEVEL
  std::promise<logger::ErrorCode> result;    // result of SET_LEVEL
};

class Application {
 public:
  Application(std::string filename, logger::LogLevel defaultLevel);
  ~Application();

  Application(const Application&) = delete;
  Application& operator=(const Application&) = delete;

  int Run();

 private:
  void RunWorker();
  void ProcessLine(const std::string& line);
  void ProcessSetLevel(const std::string& levelStr);
  void ProcessMessage(const std::string& first, std::istringstream& iss);
  void PrintHelp() const;

  // For pretty print
  std::string filename_;

  TaskQueue<LogTask> queue_;
  std::thread worker_;
  bool is_running_ = true;
};

}  // namespace app