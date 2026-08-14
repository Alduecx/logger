#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "app.h"
#include "levels.h"

namespace app {

Application::Application(std::string filename, logger::LogLevel defaultLevel)
    : filename_(std::move(filename)) {
  auto err = logger::Logger::Instance().Init(filename_, defaultLevel);
  if (err != logger::ErrorCode::SUCCESS) {
    throw std::runtime_error("Failed to init logger: " +
                             std::string(errorDescription(err)));
  }

  worker_ = std::thread(&Application::RunWorker, this);
}

Application::~Application() {
  is_running_ = false;
  queue_.Stop();
  if (worker_.joinable()) {
    worker_.join();
  }
}

void Application::RunWorker() {
  LogTask task;
  while (queue_.Pop(task)) {
    if (task.kind == LogTask::Kind::SET_LEVEL) {
      task.result.set_value(
          logger::Logger::Instance().SetLevel(*task.newLevel));
      continue;
    }

    logger::ErrorCode err;
    if (task.level) {
      err = logger::Logger::Instance().Log(task.message, *task.level);
    } else {
      err = logger::Logger::Instance().Log(task.message);
    }

    if (err != logger::ErrorCode::SUCCESS) {
      /*
      For simplicity, I left it like this. But in case of a breakdown, you can:
        1. Create a new file with the name + id
        2. Inform the main thread and send a message to the user (the most
      preferred one)
        3. Urgently complete the entire program (bad, but can)
      */
      std::cerr << "\n[Write error] " << errorDescription(err)
                << " (code: " << static_cast<int>(err) << ")" << std::endl;
    }
  }
}

void Application::PrintHelp() const {
  std::cout
      << "\nCommands:\n"
      << "  <message>                      — write with the default level\n"
      << "  <message> /<level>             — write with the specified level\n"
      << "  /level <info|warning|error>    — change the default level\n"
      << "  /help                          — show this help\n"
      << "  /quit or /exit                 — quit\n\n";
}

void Application::ProcessLine(const std::string& line) {
  if (line.empty()) return;

  if (line == "/quit" || line == "/exit") {
    is_running_ = false;
    return;
  }

  if (line == "/help") {
    PrintHelp();
    return;
  }

  std::istringstream iss(line);
  std::string first;
  iss >> first;

  if (first == "/level") {
    std::string levelStr;
    iss >> levelStr;
    ProcessSetLevel(levelStr);
    return;
  }

  ProcessMessage(first, iss);
}

void Application::ProcessSetLevel(const std::string& levelStr) {
  if (levelStr.empty()) {
    std::cerr << "Usage: level <info|warning|error>\n";
    return;
  }

  auto newLevel = parseLevel(levelStr);
  if (!newLevel) {
    std::cerr << "Invalid level. Available: info, warning, error\n";
    return;
  }

  // The worker thread is the only one that touches the logger, so level
  // changes go through the queue; the result is awaited via a future.
  // Another option: logger with mtx and change level here without the future
  LogTask task;
  task.kind = LogTask::Kind::SET_LEVEL;
  task.newLevel = newLevel;
  auto future = task.result.get_future();
  queue_.Push(std::move(task));

  auto err = future.get();
  if (err == logger::ErrorCode::SUCCESS) {
    std::cout << "Level changed to " << levelStr << std::endl;
  } else {
    std::cerr << "Failed to change level: " << errorDescription(err)
              << std::endl;
  }
}

void Application::ProcessMessage(const std::string& first,
                                 std::istringstream& iss) {
  std::string message = first;
  std::string word;
  std::vector<std::string> words;

  while (iss >> word) {
    words.push_back(word);
  }

  std::optional<logger::LogLevel> level;

  if (!words.empty() && words.back()[0] == '/') {
    // Check whether the last word is a level
    level = parseLevel(words.back().substr(1));
    if (level) {
      words.pop_back();
    }
  }

  for (const auto& w : words) {
    message += ' ' + w;
  }

  LogTask task;
  task.level = level;
  task.message = std::move(message);

  // Don't check result of logger.
  queue_.Push(std::move(task));
}

int Application::Run() {
  std::cout << "Logger started. File: " << filename_ << std::endl;
  PrintHelp();

  std::string line;
  while (is_running_ && std::cout << "> " && std::getline(std::cin, line)) {
    ProcessLine(line);
  }

  return 0;
}

}  // namespace app