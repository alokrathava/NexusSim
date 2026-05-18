#include <nexussim/power/PowerValidator.hpp>

#include <algorithm>
#include <cmath>
#include <string>

namespace nexussim::power {

namespace {

constexpr double kVoltageEpsilon    = 0.20;   // ±0.2 V tolerance for voltage matching
constexpr double kBrownoutWarnRatio = 0.80;   // warn at 80% of max discharge current
constexpr double kRailWarnRatio     = 0.90;   // warn at 90% of rail capacity
constexpr double kRuntimeWarnMins   = 20.0;   // warn if estimated runtime < 20 minutes

bool voltageMatches(double a, double b) noexcept {
  return std::abs(a - b) <= kVoltageEpsilon;
}

} // namespace

std::vector<PowerDiagnostic> PowerValidator::validate(
    const std::vector<PowerSource>& sources,
    const std::vector<VoltageRail>& rails,
    const std::vector<PowerConsumer>& consumers,
    const std::vector<Regulator>& regulators,
    const std::vector<std::string>& unknownComponents,
    const PowerAnalysisResult& analysis,
    bool hasSchematicNets,
    bool hasGroundNet) const {
  std::vector<PowerDiagnostic> out;

  checkMissingSource(sources, !consumers.empty(), out);
  checkRailOverload(rails, analysis, out);
  checkVoltageMismatch(rails, consumers, out);
  checkBrownoutRisk(sources, analysis, out);
  checkMotorSurgeRisk(consumers, out);
  checkMissingRegulator(sources, consumers, regulators, out);
  checkInsufficientBattery(sources, analysis, out);
  checkMcuPinOverload(consumers, out);
  checkCommonGroundMissing(hasSchematicNets, hasGroundNet, out);
  checkUnknownComponentMetadata(unknownComponents, out);

  return out;
}

// ── Rule implementations ──────────────────────────────────────────────────────

void PowerValidator::checkMissingSource(const std::vector<PowerSource>& sources,
                                         bool hasConsumers,
                                         std::vector<PowerDiagnostic>& out) const {
  if (!hasConsumers || !sources.empty()) return;

  PowerDiagnostic d;
  d.severity     = PowerDiagnosticSeverity::Error;
  d.code         = "POWER_MISSING_SOURCE";
  d.message      = "No power source found in the project.";
  d.reason       = "Components are present but no battery or power supply is defined. "
                   "Without a power source, the system cannot operate.";
  d.suggestedFix = "Add a battery or power supply component to the hardware graph.";
  d.ruleId       = "power.missing_source";
  out.push_back(std::move(d));
}

void PowerValidator::checkRailOverload(const std::vector<VoltageRail>& rails,
                                        const PowerAnalysisResult& analysis,
                                        std::vector<PowerDiagnostic>& out) const {
  for (const auto& rail : rails) {
    if (rail.maxCurrentA <= 0.0) continue;

    if (analysis.peakCurrentA > rail.maxCurrentA) {
      PowerDiagnostic d;
      d.severity     = PowerDiagnosticSeverity::Error;
      d.code         = "POWER_RAIL_OVERLOAD";
      d.message      = "Rail '" + rail.railId + "' (" + std::to_string(rail.voltage) +
                       "V, max " + std::to_string(rail.maxCurrentA) + "A) is overloaded: "
                       "peak draw " + std::to_string(analysis.peakCurrentA) + "A exceeds capacity.";
      d.reason       = "Exceeding a rail's current capacity causes voltage sag, "
                       "component malfunction, or damage to the regulator or power source.";
      d.suggestedFix = "Reduce total load, use a higher-rated regulator, "
                       "or distribute load across multiple rails.";
      d.ruleId       = "power.rail_overload";
      out.push_back(std::move(d));
    } else if (analysis.typicalCurrentA > rail.maxCurrentA * kRailWarnRatio) {
      PowerDiagnostic d;
      d.severity     = PowerDiagnosticSeverity::Warning;
      d.code         = "POWER_RAIL_OVERLOAD";
      d.message      = "Rail '" + rail.railId + "' (" + std::to_string(rail.voltage) +
                       "V) is near capacity: typical draw " +
                       std::to_string(analysis.typicalCurrentA) + "A exceeds 90% of " +
                       std::to_string(rail.maxCurrentA) + "A limit.";
      d.reason       = "Operating above 90% of rated capacity generates heat "
                       "and reduces long-term reliability.";
      d.suggestedFix = "Consider a higher-rated regulator or reducing load.";
      d.ruleId       = "power.rail_overload";
      out.push_back(std::move(d));
    }
  }
}

void PowerValidator::checkVoltageMismatch(const std::vector<VoltageRail>& rails,
                                           const std::vector<PowerConsumer>& consumers,
                                           std::vector<PowerDiagnostic>& out) const {
  if (rails.empty()) return;

  for (const auto& c : consumers) {
    if (c.operatingVoltage <= 0.0) continue;

    const bool railMatches = std::any_of(rails.begin(), rails.end(),
        [&](const VoltageRail& r) {
          return voltageMatches(r.voltage, c.operatingVoltage);
        });

    if (!railMatches) {
      PowerDiagnostic d;
      d.severity     = PowerDiagnosticSeverity::Warning;
      d.code         = "POWER_VOLTAGE_MISMATCH";
      d.message      = "Component '" + c.instanceId + "' requires " +
                       std::to_string(c.operatingVoltage) + "V but no matching rail exists.";
      d.reason       = "Supplying the wrong voltage to a component causes malfunction or damage.";
      d.suggestedFix = "Add a voltage regulator or buck converter to produce " +
                       std::to_string(c.operatingVoltage) + "V for this component.";
      d.affectedNodes = {c.instanceId};
      d.ruleId        = "power.voltage_mismatch";
      out.push_back(std::move(d));
    }
  }
}

void PowerValidator::checkBrownoutRisk(const std::vector<PowerSource>& sources,
                                        const PowerAnalysisResult& analysis,
                                        std::vector<PowerDiagnostic>& out) const {
  for (const auto& src : sources) {
    if (src.type != PowerSourceType::Battery || !src.battery.has_value()) continue;
    const double maxDischarge = src.battery->maxDischargeCurrentA;
    if (maxDischarge <= 0.0) continue;

    if (analysis.peakCurrentA > maxDischarge) {
      PowerDiagnostic d;
      d.severity     = PowerDiagnosticSeverity::Error;
      d.code         = "POWER_BROWNOUT_RISK";
      d.message      = "Battery '" + src.instanceId + "' max discharge " +
                       std::to_string(maxDischarge) + "A is exceeded by peak draw " +
                       std::to_string(analysis.peakCurrentA) +
                       "A. Voltage sag or BMS cutoff will occur.";
      d.reason       = "A battery cannot safely supply more than its rated discharge current. "
                       "Exceeding it causes voltage collapse, BMS cutoff, or battery damage.";
      d.suggestedFix = "Use a battery with a higher C-rating, "
                       "add a supercapacitor for surge absorption, "
                       "or reduce peak current draw.";
      d.affectedNodes = {src.instanceId};
      d.ruleId        = "power.brownout_risk";
      out.push_back(std::move(d));
    } else if (analysis.peakCurrentA > maxDischarge * kBrownoutWarnRatio) {
      PowerDiagnostic d;
      d.severity     = PowerDiagnosticSeverity::Warning;
      d.code         = "POWER_BROWNOUT_RISK";
      d.message      = "Battery '" + src.instanceId + "' peak draw " +
                       std::to_string(analysis.peakCurrentA) + "A is above 80% of the " +
                       std::to_string(maxDischarge) + "A discharge limit.";
      d.reason       = "Operating close to the battery's discharge limit increases "
                       "voltage sag and brownout risk under load spikes.";
      d.suggestedFix = "Use a battery with a higher C-rating or reduce peak load.";
      d.affectedNodes = {src.instanceId};
      d.ruleId        = "power.brownout_risk";
      out.push_back(std::move(d));
    }
  }
}

void PowerValidator::checkMotorSurgeRisk(const std::vector<PowerConsumer>& consumers,
                                          std::vector<PowerDiagnostic>& out) const {
  for (const auto& c : consumers) {
    if (!c.isMotor) continue;

    PowerDiagnostic d;
    d.severity     = PowerDiagnosticSeverity::Warning;
    d.code         = "POWER_MOTOR_SURGE_RISK";
    d.message      = "Motor '" + c.instanceId + "' can draw up to " +
                     std::to_string(c.peakCurrentA) + "A at stall. "
                     "Ensure the power supply, wiring, and driver handle this peak.";
    d.reason       = "DC motors draw 5–10x their rated current at stall. "
                     "This surge can trigger brownout, blow fuses, or damage "
                     "underdimensioned power stages.";
    d.suggestedFix = "Use a motor driver with current limiting, "
                     "add bulk capacitors near the driver, "
                     "and verify the power supply handles stall current.";
    d.affectedNodes = {c.instanceId};
    d.ruleId        = "power.motor_surge_risk";
    out.push_back(std::move(d));
  }
}

void PowerValidator::checkMissingRegulator(const std::vector<PowerSource>& sources,
                                            const std::vector<PowerConsumer>& consumers,
                                            const std::vector<Regulator>& regulators,
                                            std::vector<PowerDiagnostic>& out) const {
  if (sources.empty()) return;  // Missing source is a separate rule.

  for (const auto& c : consumers) {
    if (c.operatingVoltage <= 0.0) continue;

    // If any source directly provides this voltage, no regulator needed.
    const bool sourceProvides = std::any_of(sources.begin(), sources.end(),
        [&](const PowerSource& s) {
          return voltageMatches(s.nominalVoltageV, c.operatingVoltage);
        });
    if (sourceProvides) continue;

    // If any regulator provides this voltage, no warning.
    const bool regProvides = std::any_of(regulators.begin(), regulators.end(),
        [&](const Regulator& r) {
          return voltageMatches(r.outputVoltage, c.operatingVoltage);
        });
    if (regProvides) continue;

    PowerDiagnostic d;
    d.severity     = PowerDiagnosticSeverity::Warning;
    d.code         = "POWER_MISSING_REGULATOR";
    d.message      = "Component '" + c.instanceId + "' requires " +
                     std::to_string(c.operatingVoltage) + "V but no power source or regulator "
                     "provides that voltage.";
    d.reason       = "Connecting a component directly to a mismatched voltage source "
                     "will damage or destroy the component.";
    d.suggestedFix = "Add a buck/boost converter or linear regulator that outputs " +
                     std::to_string(c.operatingVoltage) + "V.";
    d.affectedNodes = {c.instanceId};
    d.ruleId        = "power.missing_regulator";
    out.push_back(std::move(d));
  }
}

void PowerValidator::checkInsufficientBattery(const std::vector<PowerSource>& sources,
                                               const PowerAnalysisResult& analysis,
                                               std::vector<PowerDiagnostic>& out) const {
  for (const auto& src : sources) {
    if (src.type != PowerSourceType::Battery || !src.battery.has_value()) continue;

    const double capacityMah = src.battery->capacityMah;
    if (capacityMah <= 0.0) {
      PowerDiagnostic d;
      d.severity     = PowerDiagnosticSeverity::Warning;
      d.code         = "POWER_INSUFFICIENT_BATTERY";
      d.message      = "Battery '" + src.instanceId + "' has no capacity defined. "
                       "Runtime estimation is unavailable.";
      d.reason       = "Battery capacity metadata (mAh) is missing. "
                       "This prevents runtime estimation and load analysis.";
      d.suggestedFix = "Set the battery capacity in its component definition "
                       "(electrical.powerConsumption field, in mAh).";
      d.affectedNodes = {src.instanceId};
      d.ruleId        = "power.insufficient_battery";
      out.push_back(std::move(d));
      continue;
    }

    if (analysis.estimatedRuntimeMinutes > 0.0 &&
        analysis.estimatedRuntimeMinutes < kRuntimeWarnMins) {
      PowerDiagnostic d;
      d.severity     = PowerDiagnosticSeverity::Warning;
      d.code         = "POWER_INSUFFICIENT_BATTERY";
      d.message      = "Estimated battery runtime is only " +
                       std::to_string(static_cast<int>(analysis.estimatedRuntimeMinutes)) +
                       " minutes with battery '" + src.instanceId + "' (" +
                       std::to_string(static_cast<int>(capacityMah)) + " mAh).";
      d.reason       = "Short runtime may make the device impractical for its intended use.";
      d.suggestedFix = "Use a higher-capacity battery or reduce power consumption.";
      d.affectedNodes = {src.instanceId};
      d.ruleId        = "power.insufficient_battery";
      out.push_back(std::move(d));
    }
  }
}

void PowerValidator::checkMcuPinOverload(const std::vector<PowerConsumer>& consumers,
                                          std::vector<PowerDiagnostic>& out) const {
  const bool hasMotors = std::any_of(consumers.begin(), consumers.end(),
      [](const PowerConsumer& c) { return c.isMotor; });
  if (!hasMotors) return;

  const bool hasMotorDriver = std::any_of(consumers.begin(), consumers.end(),
      [](const PowerConsumer& c) { return c.isMotorDriver; });
  if (hasMotorDriver) return;

  const bool hasMcuOrSbc = std::any_of(consumers.begin(), consumers.end(),
      [](const PowerConsumer& c) { return c.isMcu || c.isSbc; });
  if (!hasMcuOrSbc) return;

  PowerDiagnostic d;
  d.severity     = PowerDiagnosticSeverity::Warning;
  d.code         = "POWER_MCU_PIN_OVERLOAD";
  d.message      = "Motors are present but no motor driver is found. "
                   "Driving a motor directly from an MCU GPIO pin will damage the MCU.";
  d.reason       = "MCU GPIO pins supply 5–40 mA at most. Motors require hundreds "
                   "of milliamps to several amps. Direct connection destroys the pin.";
  d.suggestedFix = "Add a motor driver (L298N, DRV8833, TB6612FNG, or equivalent) "
                   "between the MCU and each motor.";
  d.ruleId       = "power.mcu_pin_overload";
  out.push_back(std::move(d));
}

void PowerValidator::checkCommonGroundMissing(bool hasSchematicNets,
                                               bool hasGroundNet,
                                               std::vector<PowerDiagnostic>& out) const {
  if (!hasSchematicNets || hasGroundNet) return;

  PowerDiagnostic d;
  d.severity     = PowerDiagnosticSeverity::Error;
  d.code         = "POWER_COMMON_GROUND_MISSING";
  d.message      = "The schematic has nets but no ground-type net is defined.";
  d.reason       = "All components sharing a power system require a common ground reference. "
                   "Without it, logic levels are undefined and circuits will not function.";
  d.suggestedFix = "Add a ground-type net connecting all powered components "
                   "to the main ground rail.";
  d.ruleId       = "power.common_ground_missing";
  out.push_back(std::move(d));
}

void PowerValidator::checkUnknownComponentMetadata(
    const std::vector<std::string>& unknownComponents,
    std::vector<PowerDiagnostic>& out) const {
  for (const auto& instanceId : unknownComponents) {
    PowerDiagnostic d;
    d.severity     = PowerDiagnosticSeverity::Warning;
    d.code         = "POWER_UNKNOWN_METADATA";
    d.message      = "Component '" + instanceId + "' is not in the registry. "
                     "Power metadata (voltage, current) is unknown for this instance.";
    d.reason       = "Without registry metadata, this component's current draw and "
                     "operating voltage are excluded from power analysis.";
    d.suggestedFix = "Add the component to the registry or provide a local component "
                     "definition with electrical metadata.";
    d.affectedNodes = {instanceId};
    d.ruleId        = "power.unknown_metadata";
    out.push_back(std::move(d));
  }
}

} // namespace nexussim::power
