#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <string>

namespace nexussim::toolchain {

// Authoritative Toolchain / Build Engine core.
//
// Owns normalized representation of compiler / build / venv state and feeds
// daemon diagnostics. Native detection and secure process execution may be
// performed by Rust/Tauri; the daemon owns the project-truth view.
class ToolchainEngine {
public:
  ToolchainEngine();

  core::EngineStatus status() const;
  std::string name() const;
};

} // namespace nexussim::toolchain
