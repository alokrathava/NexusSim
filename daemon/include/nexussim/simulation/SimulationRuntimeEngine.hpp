#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <string>

namespace nexussim::simulation {

// Authoritative Simulation Runtime Engine.
//
// Owns the simulation clock, GPIO/PWM/UART/I2C/SPI/CAN state, sensor values,
// motor/servo state, battery drain, fault injection, runtime telemetry.
// Must remain independent of UI rendering loops.
class SimulationRuntimeEngine {
public:
  SimulationRuntimeEngine();

  core::EngineStatus status() const;
  std::string name() const;
};

} // namespace nexussim::simulation
