#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "logger.h"

namespace {

int failures = 0;

#define CHECK(cond)                                                       \
  do {                                                                    \
    if (!(cond)) {                                                        \
      std::cerr << "FAIL: " #cond " (line " << __LINE__ << ")"            \
                << std::endl;                                             \
      ++failures;                                                         \
    } else {                                                              \
      std::cout << "PASS: " #cond << std::endl;                           \
    }                                                                     \
  } while (0)

std::string readFile(const std::string& path) {
  std::ifstream in(path);
  std::ostringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

}  // namespace

int main() {
  const std::string logPath = "build/test_logger.log";
  auto& logger = logger::Logger::Instance();

  CHECK(logger.Init(logPath, logger::LogLevel::INFO) ==
        logger::ErrorCode::SUCCESS);
  CHECK(logger.Init(logPath, logger::LogLevel::INFO) ==
        logger::ErrorCode::ERR_ALREADY_INITIALIZED);

  CHECK(logger.Log("hello world") == logger::ErrorCode::SUCCESS);
  CHECK(logger.Log("", logger::LogLevel::ERROR) ==
        logger::ErrorCode::ERR_INVALID_ARGUMENT);

  CHECK(logger.SetLevel(logger::LogLevel::ERROR) == logger::ErrorCode::SUCCESS);
  CHECK(logger.Log("filtered info", logger::LogLevel::INFO) ==
        logger::ErrorCode::SUCCESS);
  CHECK(logger.Log("filtered warning", logger::LogLevel::WARNING) ==
        logger::ErrorCode::SUCCESS);
  CHECK(logger.Log("visible error", logger::LogLevel::ERROR) ==
        logger::ErrorCode::SUCCESS);

  const std::string content = readFile(logPath);
  CHECK(content.find("hello world") != std::string::npos);
  CHECK(content.find("visible error") != std::string::npos);
  CHECK(content.find("filtered info") == std::string::npos);
  CHECK(content.find("filtered warning") == std::string::npos);

  if (failures == 0) {
    std::cout << "All tests passed" << std::endl;
    return 0;
  }
  std::cerr << failures << " test(s) failed" << std::endl;
  return 1;
}
