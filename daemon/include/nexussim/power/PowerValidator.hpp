#pragma once

#include <nexussim/power/PowerTypes.hpp>

#include <string>
#include <vector>

namespace nexussim::power {

// Pure validation engine for the power graph.
// Produces structured PowerDiagnostic objects for each rule violation.
// All methods are const — no state mutation.
class PowerValidator {
public:
  std::vector<PowerDiagnostic> validate(
      const std::vector<PowerSource>& sources,
      const std::vector<VoltageRail>& rails,
      const std::vector<PowerConsumer>& consumers,
      const std::vector<Regulator>& regulators,
      const std::vector<std::string>& unknownComponents,
      const PowerAnalysisResult& analysis,
      bool hasSchematicNets,
      bool hasGroundNet) const;

private:
  // POWER_MISSING_SOURCE: components exist but no power source is defined.
  void checkMissingSource(const std::vector<PowerSource>& sources,
                           bool hasConsumers,
                           std::vector<PowerDiagnostic>& out) const;

  // POWER_RAIL_OVERLOAD: total load (typical or peak) exceeds a rail's capacity.
  void checkRailOverload(const std::vector<VoltageRail>& rails,
                          const PowerAnalysisResult& analysis,
                          std::vector<PowerDiagnostic>& out) const;

  // POWER_VOLTAGE_MISMATCH: consumer operating voltage has no matching rail.
  void checkVoltageMismatch(const std::vector<VoltageRail>& rails,
                             const std::vector<PowerConsumer>& consumers,
                             std::vector<PowerDiagnostic>& out) const;

  // POWER_BROWNOUT_RISK: peak draw approaches or exceeds battery discharge limit.
  void checkBrownoutRisk(const std::vector<PowerSource>& sources,
                          const PowerAnalysisResult& analysis,
                          std::vector<PowerDiagnostic>& out) const;

  // POWER_MOTOR_SURGE_RISK: motor components can spike current on stall.
  void checkMotorSurgeRisk(const std::vector<PowerConsumer>& consumers,
                            std::vector<PowerDiagnostic>& out) const;

  // POWER_MISSING_REGULATOR: source voltage differs from consumer voltage with no regulator.
  void checkMissingRegulator(const std::vector<PowerSource>& sources,
                              const std::vector<PowerConsumer>& consumers,
                              const std::vector<Regulator>& regulators,
                              std::vector<PowerDiagnostic>& out) const;

  // POWER_INSUFFICIENT_BATTERY: no capacity metadata, or runtime is dangerously short.
  void checkInsufficientBattery(const std::vector<PowerSource>& sources,
                                 const PowerAnalysisResult& analysis,
                                 std::vector<PowerDiagnostic>& out) const;

  // POWER_MCU_PIN_OVERLOAD: motors present with MCU/SBC but no motor driver.
  void checkMcuPinOverload(const std::vector<PowerConsumer>& consumers,
                            std::vector<PowerDiagnostic>& out) const;

  // POWER_COMMON_GROUND_MISSING: schematic has nets but no ground-type net.
  void checkCommonGroundMissing(bool hasSchematicNets,
                                 bool hasGroundNet,
                                 std::vector<PowerDiagnostic>& out) const;

  // POWER_UNKNOWN_METADATA: component instance has no registry entry.
  void checkUnknownComponentMetadata(const std::vector<std::string>& unknownComponents,
                                      std::vector<PowerDiagnostic>& out) const;
};

} // namespace nexussim::power
