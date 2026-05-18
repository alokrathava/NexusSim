cmake_minimum_required(VERSION 3.20)
project(nexussim_daemon
  VERSION 0.1.0
  DESCRIPTION "NexusSim C++ simulation daemon"
  LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Main executable
add_executable(nexussim_daemon
  src/main.cpp
)

target_include_directories(nexussim_daemon
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Enable testing
enable_testing()

# Smoke test
add_executable(daemon_smoke_test tests/daemon_smoke_test.cpp)
target_include_directories(daemon_smoke_test
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
add_test(NAME DaemonSmokeTest COMMAND daemon_smoke_test)

# Build summary
message(STATUS "NexusSim Daemon")
message(STATUS "  Version: ${PROJECT_VERSION}")
message(STATUS "  C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  Build type: ${CMAKE_BUILD_TYPE}")
