#pragma once

#include <string>

namespace nexussim::core {

enum class EngineState {
  NotInitialized,
  Ready,
  Running,
  Failed
};

struct EngineStatus {
  std::string name;
  EngineState state{EngineState::NotInitialized};
  std::string version;
  std::string message;
};

const char* engineStateToString(EngineState state) noexcept;

} // namespace nexussim::core
