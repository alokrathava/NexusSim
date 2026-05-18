#include <nexussim/thermal/ThermalCoolingEngine.hpp>

namespace nexussim::thermal {

ThermalCoolingEngine::ThermalCoolingEngine() = default;

std::string ThermalCoolingEngine::name() const {
  return "ThermalCoolingEngine";
}

core::EngineStatus ThermalCoolingEngine::status() const {
  return core::EngineStatus{
      .name    = name(),
      .state   = core::EngineState::Ready,
      .version = "0.1.0",
      .message = "Thermal Cooling Engine registered. Validation rules pending (MVP scope)."
  };
}

} // namespace nexussim::thermal
