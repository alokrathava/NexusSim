#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/simulation/SimulationRuntime.hpp>
#include <string>

namespace nexussim::simulation {

// Thin engine-status shell around SimulationRuntime.
//
// Exposes name() and status() for the --engines health report while
// SimulationRuntime owns the full simulation API.
class SimulationRuntimeEngine {
public:
    SimulationRuntimeEngine();

    core::EngineStatus status() const;
    std::string        name()   const;

private:
    SimulationRuntime runtime_;
};

} // namespace nexussim::simulation
