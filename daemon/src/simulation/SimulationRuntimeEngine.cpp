#include <nexussim/simulation/SimulationRuntimeEngine.hpp>

namespace nexussim::simulation {

SimulationRuntimeEngine::SimulationRuntimeEngine() = default;

std::string SimulationRuntimeEngine::name() const {
    return runtime_.name();
}

core::EngineStatus SimulationRuntimeEngine::status() const {
    return runtime_.status();
}

} // namespace nexussim::simulation
