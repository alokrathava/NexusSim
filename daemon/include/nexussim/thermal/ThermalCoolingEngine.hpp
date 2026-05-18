#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <string>

namespace nexussim::thermal {

// Authoritative Thermal / Cooling Engine.
//
// Regulator / motor driver / SBC / battery heating estimation, fan/heatsink
// requirements, enclosure airflow checks.
class ThermalCoolingEngine {
public:
  ThermalCoolingEngine();

  core::EngineStatus status() const;
  std::string name() const;
};

} // namespace nexussim::thermal
