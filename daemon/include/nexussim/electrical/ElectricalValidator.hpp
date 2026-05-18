#pragma once

#include <nexussim/electrical/ElectricalTypes.hpp>
#include <nexussim/electrical/SchematicStore.hpp>
#include <nexussim/registry/ComponentRegistryEngine.hpp>

#include <vector>

namespace nexussim::electrical {

// Pure validation engine. Inspects SchematicStore and ComponentRegistryEngine
// to produce structured ElectricalDiagnostic objects.
//
// All methods are const; none mutate the schematic or graph.
class ElectricalValidator {
public:
  // Run all MVP validation rules and return diagnostics.
  // If registry is nullptr, rules that require component metadata are skipped.
  std::vector<ElectricalDiagnostic> validate(
      const SchematicStore& schematic,
      const registry::ComponentRegistryEngine* registry) const;

private:
  void checkUniqueInstanceIds(const SchematicStore& s,
                              std::vector<ElectricalDiagnostic>& out) const;

  void checkComponentsExistInRegistry(
      const SchematicStore& s,
      const registry::ComponentRegistryEngine* reg,
      std::vector<ElectricalDiagnostic>& out) const;

  void checkPinsExist(const SchematicStore& s,
                      const registry::ComponentRegistryEngine* reg,
                      std::vector<ElectricalDiagnostic>& out) const;

  void checkVoltageMismatch(const SchematicStore& s,
                            const registry::ComponentRegistryEngine* reg,
                            std::vector<ElectricalDiagnostic>& out) const;

  void checkGroundNetExists(const SchematicStore& s,
                            std::vector<ElectricalDiagnostic>& out) const;

  void checkPowerNetExists(const SchematicStore& s,
                           std::vector<ElectricalDiagnostic>& out) const;

  void checkDanglingComponents(const SchematicStore& s,
                               std::vector<ElectricalDiagnostic>& out) const;

  void checkDuplicateConnections(const SchematicStore& s,
                                 std::vector<ElectricalDiagnostic>& out) const;

  void checkUartTxRxMapping(const SchematicStore& s,
                             const registry::ComponentRegistryEngine* reg,
                             std::vector<ElectricalDiagnostic>& out) const;

  void checkI2cNetStructure(const SchematicStore& s,
                            const registry::ComponentRegistryEngine* reg,
                            std::vector<ElectricalDiagnostic>& out) const;

  void checkSpiNetStructure(const SchematicStore& s,
                             const registry::ComponentRegistryEngine* reg,
                             std::vector<ElectricalDiagnostic>& out) const;
};

} // namespace nexussim::electrical
