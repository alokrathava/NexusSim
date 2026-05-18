#include <iostream>
#include <string>
#include <cstring>
#include <nexussim/version.hpp>

void printHelp() {
  std::cout << "NexusSim Daemon " << nexussim::VERSION << "\n"
            << "Usage: nexussim_daemon [OPTIONS]\n"
            << "Options:\n"
            << "  --health              Show daemon health status (JSON)\n"
            << "  --version             Show version\n"
            << "  --help                Show this help message\n";
}

void printHealth() {
  std::cout << "{\n"
            << "  \"status\": \"ok\",\n"
            << "  \"service\": \"nexussim-daemon\",\n"
            << "  \"version\": \"" << nexussim::VERSION << "\",\n"
            << "  \"timestamp\": \"" << nexussim::BUILD_DATE << " " << nexussim::BUILD_TIME << "\"\n"
            << "}\n";
}

void printVersion() {
  std::cout << "NexusSim Daemon " << nexussim::VERSION << "\n"
            << "Build: " << nexussim::BUILD_DATE << " " << nexussim::BUILD_TIME << "\n";
}

int main(int argc, char* argv[]) {
  if (argc > 1) {
    std::string arg = argv[1];

    if (arg == "--health") {
      printHealth();
      return 0;
    } else if (arg == "--version") {
      printVersion();
      return 0;
    } else if (arg == "--help" || arg == "-h") {
      printHelp();
      return 0;
    } else {
      std::cerr << "Unknown option: " << arg << "\n";
      printHelp();
      return 1;
    }
  } else {
    std::cout << "NexusSim Daemon " << nexussim::VERSION << "\n";
    std::cout << "Use --help for usage information\n";
    return 0;
  }
}
