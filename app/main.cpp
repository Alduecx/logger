#include <iostream>
#include <string>

#include "app.h"
#include "levels.h"

namespace {

void printUsage(const char* prog) {
  std::cerr << "Usage: " << prog << " <log_file> <level>\n"
            << "  Available levels: info, warning, error\n"
            << "Example: " << prog << " app.log info\n";
}

}  // namespace

int main(int argc, char* argv[]) {
  if (argc != 3) {
    printUsage(argv[0]);
    return 1;
  }

  auto level = app::parseLevel(argv[2]);
  if (!level) {
    std::cerr << "Invalid level: " << argv[2] << std::endl;
    printUsage(argv[0]);
    return 1;
  }

  try {
    app::Application app(argv[1], *level);
    return app.Run();
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << std::endl;
    return 1;
  }
}