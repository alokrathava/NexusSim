#include <nexussim/toolchain/ToolchainEngine.hpp>

namespace nexussim::toolchain {

ToolchainEngine::ToolchainEngine() = default;

std::string ToolchainEngine::name() const {
  return "ToolchainEngine";
}

core::EngineStatus ToolchainEngine::status() const {
  return core::EngineStatus{
      .name    = name(),
      .state   = core::EngineState::Ready,
      .version = "0.1.0",
      .message = "Toolchain Engine registered. Native detection delegated to Rust/Tauri."
  };
}

} // namespace nexussim::toolchain
