#include <nexussim/simulation/SimulationRuntimeEngine.hpp>

namespace nexussim::simulation {

SimulationRuntimeEngine::SimulationRuntimeEngine() = default;

std::string SimulationRuntimeEngine::name() const {
  return "SimulationRuntimeEngine";
}

core::EngineStatus SimulationRuntimeEngine::status() const {
  return core::EngineStatus{
      .name    = name(),
      .state   = core::EngineState::Ready,
      .version = "0.1.0",
      .message = "Simulation Runtime Engine registered. Clock/GPIO/PWM state pending (MVP scope)."
  };
}

} // namespace nexussim::simulation
