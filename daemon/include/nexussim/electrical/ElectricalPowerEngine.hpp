#pragma once

#include <nexussim/core/EngineStatus.hpp>
#include <nexussim/diagnostics/Diagnostic.hpp>
#include <nexussim/graph/HardwareGraphEngine.hpp>

#include <string>
#include <vector>

namespace nexussim::electrical {

// Optional electrical metadata attached to a hardware node by the caller
// (typically populated from the component registry). The engine only consumes
// the fields it needs for MVP rules.
struct NodeElectrical {
  std::string nodeId;
  // Logic-level output for the node's signal pins, in volts. 0.0 means
  // "not specified".
  double signalOutputVolts{0.0};
  // Logic-level tolerance for the node's signal-input GPIOs, in volts.
  // 0.0 means "not specified".
  double signalInputToleranceVolts{0.0};
};

// Authoritative Electrical / Power Engine.
//
// MVP uses rule-based validation against the hardware graph, not SPICE.
// Validation produces structured Diagnostic objects that the Diagnostics
// Engine aggregates for the Problems Panel.
class ElectricalPowerEngine {
public:
  ElectricalPowerEngine();

  core::EngineStatus status() const;
  std::string name() const;

  // Approximate formulas exposed for use by callers and tests.
  static double power(double volts, double amps) noexcept;
  static double linearRegulatorLoss(double inputVolts, double outputVolts,
                                    double amps) noexcept;

  // Provide / replace electrical metadata for a node. Returns true on insert,
  // false on update.
  bool setNodeElectrical(NodeElectrical electrical);
  void clearNodeElectrical() noexcept;

  // Run all MVP electrical validation rules against the supplied graph and
  // return the resulting diagnostics. Pure: does not mutate the graph or
  // engine state.
  std::vector<diagnostics::Diagnostic> validate(
      const graph::HardwareGraphEngine& graph) const;

private:
  // Rule: electrical.logic_voltage_mismatch
  // Flags wire-type connections where the source's signal output voltage
  // exceeds the destination's signal input tolerance (e.g. HC-SR04 5V ECHO
  // into ESP32 3.3V GPIO).
  void checkLogicVoltageMismatch(
      const graph::HardwareGraphEngine& graph,
      std::vector<diagnostics::Diagnostic>& out) const;

  // Rule: electrical.common_ground_missing
  // Flags graphs that have at least one wire-type connection but no
  // ground-type connection at all.
  void checkCommonGround(
      const graph::HardwareGraphEngine& graph,
      std::vector<diagnostics::Diagnostic>& out) const;

  std::vector<NodeElectrical> nodeElectrical_;
};

} // namespace nexussim::electrical
