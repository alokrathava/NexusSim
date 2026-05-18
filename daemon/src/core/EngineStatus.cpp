#include <nexussim/core/EngineStatus.hpp>

namespace nexussim::core {

const char* engineStateToString(EngineState state) noexcept {
  switch (state) {
    case EngineState::NotInitialized: return "not_initialized";
    case EngineState::Ready:          return "ready";
    case EngineState::Running:        return "running";
    case EngineState::Failed:         return "failed";
  }
  return "unknown";
}

} // namespace nexussim::core
