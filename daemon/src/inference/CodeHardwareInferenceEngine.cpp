#include <nexussim/inference/CodeHardwareInferenceEngine.hpp>

namespace nexussim::inference {

CodeHardwareInferenceEngine::CodeHardwareInferenceEngine() = default;

std::string CodeHardwareInferenceEngine::name() const {
  return "CodeHardwareInferenceEngine";
}

core::EngineStatus CodeHardwareInferenceEngine::status() const {
  return core::EngineStatus{
      .name    = name(),
      .state   = core::EngineState::Ready,
      .version = "0.1.0",
      .message = "Code-to-Hardware Inference Engine registered. Suggest-only mode (MVP scope)."
  };
}

} // namespace nexussim::inference
