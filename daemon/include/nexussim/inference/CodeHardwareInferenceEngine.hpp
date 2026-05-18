#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <string>

namespace nexussim::inference {

// Authoritative Code-to-Hardware Inference Engine core.
//
// Reads C/C++/Python source and predicts hardware usage (GPIO, PWM, UART,
// I2C, SPI, CAN, servo/motor/sensor libraries). Default mode is suggest-only;
// never silently mutates the hardware graph.
class CodeHardwareInferenceEngine {
public:
  CodeHardwareInferenceEngine();

  core::EngineStatus status() const;
  std::string name() const;
};

} // namespace nexussim::inference
